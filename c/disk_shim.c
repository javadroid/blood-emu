#include "disk_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

uint64_t disk_open_ro(const char* path, uint64_t* out_size) {
    if (!path || !out_size) return 0;
    *out_size = 0;
    HANDLE h = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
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

int32_t disk_read(uint64_t handle, uint64_t offset, uint8_t* dst, uint64_t len) {
    if (handle == 0 || dst == NULL) return -1;
    if (len == 0) return 0;
    HANDLE h = (HANDLE)(uintptr_t)handle;
    LARGE_INTEGER pos;
    pos.QuadPart = (LONGLONG)offset;
    if (!SetFilePointerEx(h, pos, NULL, FILE_BEGIN)) {
        return -2;
    }
    uint64_t total = 0;
    while (total < len) {
        uint64_t rem = len - total;
        DWORD chunk = (rem > 0x40000000ull) ? 0x40000000u : (DWORD)rem;
        DWORD got = 0;
        if (!ReadFile(h, dst + total, chunk, &got, NULL)) {
            return -3;
        }
        if (got == 0) {
            // Zero-fill past EOF cleanly
            memset(dst + total, 0, (size_t)(len - total));
            break;
        }
        total += (uint64_t)got;
    }
    return 0;
}

void disk_close(uint64_t handle) {
    if (handle != 0) {
        CloseHandle((HANDLE)(uintptr_t)handle);
    }
}
