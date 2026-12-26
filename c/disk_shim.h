#ifndef DISK_SHIM_H
#define DISK_SHIM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint64_t disk_open_ro(const char* path, uint64_t* out_size);
int32_t disk_read(uint64_t handle, uint64_t offset, uint8_t* dst, uint64_t len);
void disk_close(uint64_t handle);

#ifdef __cplusplus
}
#endif

#endif
