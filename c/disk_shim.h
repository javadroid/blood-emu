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
int32_t disk_read_raw(uint64_t handle, uint64_t offset, uint64_t dst_ptr, uint64_t len);
int32_t disk_write_raw(uint64_t handle, uint64_t offset, uint64_t src_ptr, uint64_t len);
int32_t disk_flush(uint64_t handle);
int32_t disk_copy_sparse(const char* src_path, const char* dst_path);
void disk_close(uint64_t handle);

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
);
int32_t disk_async_take_isr(int32_t slot);
void disk_async_drain(int32_t slot);
void disk_async_drain_all(void);

#ifdef __cplusplus
}
#endif

#endif
