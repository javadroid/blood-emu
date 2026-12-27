#include "disk_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <stdlib.h>
#include <string.h>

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
