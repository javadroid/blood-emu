#include "disk_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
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
