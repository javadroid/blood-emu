#ifndef DISK_SHIM_H
#define DISK_SHIM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint64_t disk_open_ro(const char* path, uint64_t* out_size);
uint64_t disk_open_rw(const char* path, uint64_t* out_size);
uint64_t disk_create_sparse(const char* path, uint64_t size);
int32_t disk_read(uint64_t handle, uint64_t offset, uint8_t* dst, uint64_t len);
int32_t disk_write(uint64_t handle, uint64_t offset, const uint8_t* src, uint64_t len);
int32_t disk_flush(uint64_t handle);
int32_t disk_copy_sparse(const char* src_path, const char* dst_path);
void disk_close(uint64_t handle);

#ifdef __cplusplus
}
#endif

#endif
