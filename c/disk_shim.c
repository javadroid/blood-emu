#include "disk_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <stdlib.h>
#include <string.h>

extern int32_t whpx_request_irq_ex(uint64_t part, uint32_t vector, uint32_t dest, uint32_t is_logical, uint32_t is_level);

static uint64_t open_common(const char* path, DWORD access, DWORD disposition, uint64_t* out_size) {
    if (!path || !out_size) return 0;
    *out_size = 0;
    HANDLE h = CreateFileA(
        path,
        access,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        disposition,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        return 0;
    }
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz)) {
        CloseHandle(h);
        return 0;
    }
    *out_size = (uint64_t)sz.QuadPart;
    return (uint64_t)(uintptr_t)h;
}

uint64_t disk_open_ro(const char* path, uint64_t* out_size) {
    return open_common(path, GENERIC_READ, OPEN_EXISTING, out_size);
}

uint64_t disk_open_rw(const char* path, uint64_t* out_size) {
    return open_common(path, GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING, out_size);
}

/* Create (or truncate) an NTFS sparse file of `size` bytes: unwritten ranges
 * occupy no host disk space and read back as zeros. */
uint64_t disk_create_sparse(const char* path, uint64_t size) {
    if (!path) return 0;
    HANDLE h = CreateFileA(
        path,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) return 0;
    DWORD ret = 0;
    DeviceIoControl(h, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &ret, NULL);
    LARGE_INTEGER pos;
    pos.QuadPart = (LONGLONG)size;
    if (!SetFilePointerEx(h, pos, NULL, FILE_BEGIN) || !SetEndOfFile(h)) {
        CloseHandle(h);
        return 0;
    }
    return (uint64_t)(uintptr_t)h;
}

/* Positioned I/O via OVERLAPPED offsets: one syscall per request, no seek. */
int32_t disk_read(uint64_t handle, uint64_t offset, uint8_t* dst, uint64_t len) {
    if (handle == 0 || dst == NULL) return -1;
    if (len == 0) return 0;
    HANDLE h = (HANDLE)(uintptr_t)handle;
    uint64_t total = 0;
    while (total < len) {
        uint64_t rem = len - total;
        DWORD chunk = (rem > 0x40000000ull) ? 0x40000000u : (DWORD)rem;
        DWORD got = 0;
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        uint64_t at = offset + total;
        ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
        ov.OffsetHigh = (DWORD)(at >> 32);
        if (!ReadFile(h, dst + total, chunk, &got, &ov)) {
            if (GetLastError() == ERROR_HANDLE_EOF) got = 0;
            else return -3;
        }
        if (got == 0) {
            memset(dst + total, 0, (size_t)(len - total));
            break;
        }
        total += (uint64_t)got;
    }
    return 0;
}

int32_t disk_write(uint64_t handle, uint64_t offset, const uint8_t* src, uint64_t len) {
    if (handle == 0 || src == NULL) return -1;
    if (len == 0) return 0;
    HANDLE h = (HANDLE)(uintptr_t)handle;
    uint64_t total = 0;
    while (total < len) {
        uint64_t rem = len - total;
        DWORD chunk = (rem > 0x40000000ull) ? 0x40000000u : (DWORD)rem;
        DWORD put = 0;
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        uint64_t at = offset + total;
        ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
        ov.OffsetHigh = (DWORD)(at >> 32);
        if (!WriteFile(h, src + total, chunk, &put, &ov) || put == 0) {
            return -3;
        }
        total += (uint64_t)put;
    }
    return 0;
}

int32_t disk_flush(uint64_t handle) {
    if (handle == 0) return -1;
    return FlushFileBuffers((HANDLE)(uintptr_t)handle) ? 0 : -2;
}

void disk_close(uint64_t handle) {
    if (handle != 0) {
        CloseHandle((HANDLE)(uintptr_t)handle);
    }
}

int32_t disk_read_raw(uint64_t handle, uint64_t offset, uint64_t dst_ptr, uint64_t len) {
    if (dst_ptr == 0) return -1;
    return disk_read(handle, offset, (uint8_t*)(uintptr_t)dst_ptr, len);
}

int32_t disk_write_raw(uint64_t handle, uint64_t offset, uint64_t src_ptr, uint64_t len) {
    if (src_ptr == 0) return -1;
    return disk_write(handle, offset, (const uint8_t*)(uintptr_t)src_ptr, len);
}

/* ---- 4-slot per-disk async VirtIO-blk worker pool (zero-copy direct-to-RAM) ---- */
#define MAX_ASYNC_BLK_SLOTS 4
#define ASYNC_RING_CAP      256
#define ASYNC_MAX_DESCS     128

typedef struct AsyncBlkJob {
    uint64_t handle;
    uint64_t ram_ptr;
    uint64_t ram_size;
    uint64_t part;
    uint64_t used_addr;
    uint32_t q_num;
    uint32_t head;
    uint32_t is_write;
    uint64_t disk_offset;
    uint32_t desc_count;
    uint64_t desc_addrs[ASYNC_MAX_DESCS];
    uint32_t desc_lens[ASYNC_MAX_DESCS];
    uint64_t status_addr;
    uint64_t irq_info; /* vec[15:0] | dest[47:16] | logical[48] | level[49] */
} AsyncBlkJob;

typedef struct AsyncBlkSlot {
    INIT_ONCE once;
    CRITICAL_SECTION cs;
    HANDLE thread;
    HANDLE ev_work;
    HANDLE ev_idle;
    volatile LONG in_flight;
    volatile LONG isr;
    uint32_t head;
    uint32_t tail;
    AsyncBlkJob ring[ASYNC_RING_CAP];
} AsyncBlkSlot;

static AsyncBlkSlot g_blk_slots[MAX_ASYNC_BLK_SLOTS];

static DWORD WINAPI blk_worker_proc(LPVOID arg) {
    AsyncBlkSlot* s = (AsyncBlkSlot*)arg;
    for (;;) {
        AsyncBlkJob job;
        int have = 0;
        EnterCriticalSection(&s->cs);
        if (s->head != s->tail) {
            job = s->ring[s->head % ASYNC_RING_CAP];
            s->head++;
            have = 1;
        }
        LeaveCriticalSection(&s->cs);
        if (!have) {
            WaitForSingleObject(s->ev_work, 100);
            continue;
        }

        uint8_t* ram = (uint8_t*)(uintptr_t)job.ram_ptr;
        uint8_t status = 0; /* VIRTIO_BLK_S_OK */
        uint32_t written = 0;
        uint64_t off = job.disk_offset;

        for (uint32_t i = 0; i < job.desc_count; ++i) {
            uint64_t addr = job.desc_addrs[i];
            uint32_t len = job.desc_lens[i];
            if (addr > job.ram_size || (uint64_t)len > job.ram_size - addr) {
                status = 1; /* VIRTIO_BLK_S_IOERR */
                break;
            }
            if (len > 0) {
                int32_t rc = job.is_write
                    ? disk_write(job.handle, off, ram + addr, (uint64_t)len)
                    : disk_read(job.handle, off, ram + addr, (uint64_t)len);
                if (rc != 0) status = 1;
                if (!job.is_write) written += len;
                off += (uint64_t)len;
            }
        }
        if (job.status_addr < job.ram_size) {
            ram[job.status_addr] = status;
        }
        written += 1u;

        if (job.q_num > 0 && job.used_addr <= job.ram_size &&
            4ull + (uint64_t)job.q_num * 8ull <= job.ram_size - job.used_addr) {
            uint16_t* used_idx_p = (uint16_t*)(ram + job.used_addr + 2);
            uint16_t used_idx = *used_idx_p;
            uint32_t rslot = (uint32_t)used_idx % job.q_num;
            uint32_t* elem = (uint32_t*)(ram + job.used_addr + 4 + (uint64_t)rslot * 8ull);
            elem[0] = job.head;
            elem[1] = written;
            MemoryBarrier();
            *used_idx_p = (uint16_t)(used_idx + 1u);
            MemoryBarrier();
        }

        InterlockedOr(&s->isr, 1);
        if (job.part != 0) {
            uint32_t vec = (uint32_t)(job.irq_info & 0xFFFFull);
            uint32_t dest = (uint32_t)((job.irq_info >> 16) & 0xFFFFFFFFull);
            uint32_t is_logical = (uint32_t)((job.irq_info >> 48) & 1ull);
            uint32_t is_level = (uint32_t)((job.irq_info >> 49) & 1ull);
            (void)whpx_request_irq_ex(job.part, vec, dest, is_logical, is_level);
        }

        if (InterlockedDecrement(&s->in_flight) == 0) {
            SetEvent(s->ev_idle);
        }
    }
    return 0;
}

static BOOL CALLBACK init_blk_slot_once(PINIT_ONCE once, PVOID param, PVOID* ctx) {
    (void)once; (void)ctx;
    AsyncBlkSlot* s = (AsyncBlkSlot*)param;
    InitializeCriticalSection(&s->cs);
    s->ev_work = CreateEventA(NULL, FALSE, FALSE, NULL);
    s->ev_idle = CreateEventA(NULL, TRUE, TRUE, NULL);
    s->in_flight = 0;
    s->isr = 0;
    s->head = 0;
    s->tail = 0;
    s->thread = CreateThread(NULL, 0, blk_worker_proc, s, 0, NULL);
    return TRUE;
}

static AsyncBlkSlot* get_blk_slot(int32_t slot) {
    if (slot < 0 || slot >= MAX_ASYNC_BLK_SLOTS) return NULL;
    AsyncBlkSlot* s = &g_blk_slots[slot];
    InitOnceExecuteOnce(&s->once, init_blk_slot_once, s, NULL);
    return s;
}

int32_t disk_async_submit(
    int32_t slot,
    uint64_t handle,
    uint64_t ram_ptr,
    uint64_t ram_size,
    uint64_t part,
    uint64_t used_addr,
    uint32_t q_num,
    uint32_t head,
    uint32_t is_write,
    uint64_t disk_offset,
    const uint64_t* desc_addrs,
    const uint32_t* desc_lens,
    uint32_t desc_count,
    uint64_t status_addr,
    uint64_t irq_info
) {
    AsyncBlkSlot* s = get_blk_slot(slot);
    if (!s || !s->thread || handle == 0 || ram_ptr == 0 || desc_count > ASYNC_MAX_DESCS) return -1;
    if (desc_count > 0 && (!desc_addrs || !desc_lens)) return -1;

    EnterCriticalSection(&s->cs);
    if ((s->tail - s->head) >= ASYNC_RING_CAP) {
        LeaveCriticalSection(&s->cs);
        return -2; /* ring full: caller should drain & fall back to sync */
    }
    AsyncBlkJob* j = &s->ring[s->tail % ASYNC_RING_CAP];
    j->handle = handle;
    j->ram_ptr = ram_ptr;
    j->ram_size = ram_size;
    j->part = part;
    j->used_addr = used_addr;
    j->q_num = q_num;
    j->head = head;
    j->is_write = is_write;
    j->disk_offset = disk_offset;
    j->desc_count = desc_count;
    for (uint32_t i = 0; i < desc_count; ++i) {
        j->desc_addrs[i] = desc_addrs[i];
        j->desc_lens[i] = desc_lens[i];
    }
    j->status_addr = status_addr;
    j->irq_info = irq_info;
    s->tail++;
    if (InterlockedIncrement(&s->in_flight) == 1) {
        ResetEvent(s->ev_idle);
    }
    LeaveCriticalSection(&s->cs);
    SetEvent(s->ev_work);
    return 0;
}

int32_t disk_async_take_isr(int32_t slot) {
    if (slot < 0 || slot >= MAX_ASYNC_BLK_SLOTS) return 0;
    AsyncBlkSlot* s = &g_blk_slots[slot];
    return (int32_t)InterlockedExchange(&s->isr, 0);
}

void disk_async_drain(int32_t slot) {
    if (slot < 0 || slot >= MAX_ASYNC_BLK_SLOTS) return;
    AsyncBlkSlot* s = &g_blk_slots[slot];
    if (!s->thread) return;
    while (InterlockedCompareExchange(&s->in_flight, 0, 0) > 0) {
        WaitForSingleObject(s->ev_idle, 1);
    }
}

void disk_async_drain_all(void) {
    for (int32_t i = 0; i < MAX_ASYNC_BLK_SLOTS; ++i) {
        disk_async_drain(i);
    }
}

static int32_t copy_range(HANDLE hsrc, HANDLE hdst, uint64_t offset, uint64_t len, uint8_t* buf, uint32_t buf_cap) {
    uint64_t done = 0;
    while (done < len) {
        uint64_t rem = len - done;
        DWORD chunk = (rem > (uint64_t)buf_cap) ? buf_cap : (DWORD)rem;
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        uint64_t at = offset + done;
        ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
        ov.OffsetHigh = (DWORD)(at >> 32);
        DWORD got = 0;
        if (!ReadFile(hsrc, buf, chunk, &got, &ov)) {
            if (GetLastError() == ERROR_HANDLE_EOF) break;
            return -1;
        }
        if (got == 0) break;
        memset(&ov, 0, sizeof(ov));
        ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
        ov.OffsetHigh = (DWORD)(at >> 32);
        DWORD put = 0;
        if (!WriteFile(hdst, buf, got, &put, &ov) || put != got) return -2;
        done += (uint64_t)got;
    }
    return 0;
}

int32_t disk_copy_sparse(const char* src_path, const char* dst_path) {
    if (!src_path || !dst_path) return -1;
    uint64_t sz = 0;
    uint64_t src_h = disk_open_ro(src_path, &sz);
    if (src_h == 0) return -2;
    uint64_t dst_h = disk_create_sparse(dst_path, sz);
    if (dst_h == 0) { disk_close(src_h); return -3; }

    HANDLE hsrc = (HANDLE)(uintptr_t)src_h;
    HANDLE hdst = (HANDLE)(uintptr_t)dst_h;
    const uint32_t buf_cap = 1024u * 1024u;
    uint8_t* buf = (uint8_t*)malloc(buf_cap);
    if (!buf) { disk_close(dst_h); disk_close(src_h); return -4; }

    int32_t rc = 0;
    FILE_ALLOCATED_RANGE_BUFFER query;
    FILE_ALLOCATED_RANGE_BUFFER ranges[256];
    uint64_t cur = 0;
    int use_fallback = 0;

    while (cur < sz) {
        query.FileOffset.QuadPart = (LONGLONG)cur;
        query.Length.QuadPart = (LONGLONG)(sz - cur);
        DWORD bytes_ret = 0;
        BOOL ok = DeviceIoControl(
            hsrc,
            FSCTL_QUERY_ALLOCATED_RANGES,
            &query, sizeof(query),
            ranges, sizeof(ranges),
            &bytes_ret,
            NULL
        );
        DWORD err = ok ? ERROR_SUCCESS : GetLastError();
        if (!ok && err != ERROR_MORE_DATA) {
            use_fallback = 1;
            break;
        }
        uint32_t count = bytes_ret / (uint32_t)sizeof(FILE_ALLOCATED_RANGE_BUFFER);
        if (count == 0) break;
        for (uint32_t i = 0; i < count; ++i) {
            uint64_t off = (uint64_t)ranges[i].FileOffset.QuadPart;
            uint64_t len = (uint64_t)ranges[i].Length.QuadPart;
            if (copy_range(hsrc, hdst, off, len, buf, buf_cap) != 0) { rc = -5; break; }
            cur = off + len;
        }
        if (rc != 0 || err != ERROR_MORE_DATA) break;
    }

    if (use_fallback && rc == 0) {
        cur = 0;
        while (cur < sz) {
            uint64_t rem = sz - cur;
            DWORD chunk = (rem > (uint64_t)buf_cap) ? buf_cap : (DWORD)rem;
            OVERLAPPED ov;
            memset(&ov, 0, sizeof(ov));
            ov.Offset = (DWORD)(cur & 0xFFFFFFFFull);
            ov.OffsetHigh = (DWORD)(cur >> 32);
            DWORD got = 0;
            if (!ReadFile(hsrc, buf, chunk, &got, &ov)) break;
            if (got == 0) break;
            int nonzero = 0;
            const uint64_t* p64 = (const uint64_t*)buf;
            uint32_t n64 = got / 8u;
            for (uint32_t k = 0; k < n64; ++k) { if (p64[k] != 0) { nonzero = 1; break; } }
            if (!nonzero) {
                for (uint32_t k = n64 * 8u; k < got; ++k) { if (buf[k] != 0) { nonzero = 1; break; } }
            }
            if (nonzero) {
                memset(&ov, 0, sizeof(ov));
                ov.Offset = (DWORD)(cur & 0xFFFFFFFFull);
                ov.OffsetHigh = (DWORD)(cur >> 32);
                DWORD put = 0;
                if (!WriteFile(hdst, buf, got, &put, &ov) || put != got) { rc = -6; break; }
            }
            cur += (uint64_t)got;
        }
    }

    if (rc == 0) FlushFileBuffers(hdst);
    free(buf);
    disk_close(dst_h);
    disk_close(src_h);
    return rc;
}
