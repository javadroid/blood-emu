#ifndef WHPX_SHIM_H
#define WHPX_SHIM_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Normalized VM exit reasons
#define WHPX_EXIT_NONE          0u
#define WHPX_EXIT_IO_IN         1u
#define WHPX_EXIT_IO_OUT        2u
#define WHPX_EXIT_MMIO_READ     3u
#define WHPX_EXIT_MMIO_WRITE    4u
#define WHPX_EXIT_HALT          5u
#define WHPX_EXIT_CPUID         6u
#define WHPX_EXIT_MSR_READ      7u
#define WHPX_EXIT_MSR_WRITE     8u
#define WHPX_EXIT_EXCEPTION     9u
#define WHPX_EXIT_CANCELED      10u
#define WHPX_EXIT_UNRECOVERABLE 11u
#define WHPX_EXIT_UNKNOWN       12u

// GPA map flags
#define WHPX_MAP_READ    1u
#define WHPX_MAP_WRITE   2u
#define WHPX_MAP_EXECUTE 4u

typedef struct WhpxSegReg {
    uint64_t base;
    uint32_t limit;
    uint16_t selector;
    uint16_t attributes;
} WhpxSegReg;

typedef struct WhpxTableReg {
    uint64_t base;
    uint16_t limit;
    uint16_t pad0;
    uint32_t pad1;
} WhpxTableReg;

typedef struct WhpxRegs {
    uint64_t rax;
    uint64_t rbx;
    uint64_t rcx;
    uint64_t rdx;
    uint64_t rsi;
    uint64_t rdi;
    uint64_t rsp;
    uint64_t rbp;
    uint64_t r8;
    uint64_t r9;
    uint64_t r10;
    uint64_t r11;
    uint64_t r12;
    uint64_t r13;
    uint64_t r14;
    uint64_t r15;
    uint64_t rip;
    uint64_t rflags;
    uint64_t cr0;
    uint64_t cr2;
    uint64_t cr3;
    uint64_t cr4;
    uint64_t efer;
    WhpxSegReg cs;
    WhpxSegReg ds;
    WhpxSegReg es;
    WhpxSegReg fs;
    WhpxSegReg gs;
    WhpxSegReg ss;
    WhpxSegReg tr;
    WhpxSegReg ldtr;
    WhpxTableReg gdtr;
    WhpxTableReg idtr;
} WhpxRegs;

typedef struct WhpxExit {
    uint32_t reason;
    uint32_t inst_len;
    uint64_t rip;
    uint64_t gpa;
    uint64_t value;
    uint32_t port;
    uint32_t access_size;
    uint32_t is_write;
    uint32_t cpuid_leaf;
    uint32_t cpuid_subleaf;
    uint32_t msr_number;
    uint64_t msr_value;
    uint32_t mmio_reg;
    uint32_t flags;
} WhpxExit;

int32_t whpx_is_present(void);
uint64_t whpx_get_features(void);
uint64_t whpx_get_ext_exits(void);
uint64_t whpx_monotonic_ms(void);
int32_t whpx_last_hresult(void);

uint64_t whpx_alloc_ram(uint64_t size);
uint64_t whpx_ram_mmap_cow(const char* path, uint64_t expected_size);
void whpx_free_ram(uint64_t host_ptr);
int32_t whpx_ram_write(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, const uint8_t* src, uint64_t len);
int32_t whpx_ram_read(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, uint8_t* dst, uint64_t len);
int32_t whpx_ram_zero(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, uint64_t len);

uint64_t whpx_partition_create(uint32_t vcpu_count, uint32_t enable_apic);
void whpx_partition_destroy(uint64_t part);
int32_t whpx_map_gpa(uint64_t part, uint64_t host_ptr, uint64_t gpa, uint64_t size, uint32_t flags);
int32_t whpx_vcpu_create(uint64_t part, uint32_t vp);
int32_t whpx_vcpu_set_wait_for_sipi(uint64_t part, uint32_t vp);
int32_t whpx_vcpu_cancel(uint64_t part, uint32_t vp);
int32_t whpx_vcpu_save_state(uint64_t part, uint32_t vp, uint8_t* dst, uint32_t dst_cap);
int32_t whpx_vcpu_load_state(uint64_t part, uint32_t vp, const uint8_t* src, uint32_t src_len);
int32_t whpx_ram_save_sparse(uint64_t ram_ptr, uint64_t ram_size, uint64_t as_ptr, uint64_t as_size, const char* path);
int32_t whpx_ram_load_sparse(uint64_t ram_ptr, uint64_t ram_size, uint64_t as_ptr, uint64_t as_size, const char* path);
int32_t whpx_ram_save_raw_sparse(uint64_t ptr, uint64_t size, const char* path);
int32_t whpx_ram_load_raw_sparse(uint64_t ptr, uint64_t size, const char* path);
int32_t whpx_vcpu_set_regs(uint64_t part, uint32_t vp, const WhpxRegs* regs);
int32_t whpx_vcpu_get_regs(uint64_t part, uint32_t vp, WhpxRegs* regs);
int32_t whpx_vcpu_run(uint64_t part, uint32_t vp, WhpxExit* out_exit);
int32_t whpx_vcpu_complete_io_in(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t access_size, uint64_t val);
int32_t whpx_vcpu_complete_io_string(uint64_t part, uint32_t vp, uint64_t rip_next, uint64_t new_addr_reg, uint64_t new_rcx);
int32_t whpx_vcpu_advance_rip(uint64_t part, uint32_t vp, uint64_t rip_next);
int32_t whpx_vcpu_complete_mmio_read(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t reg_idx, uint32_t access_size, uint64_t val);
int32_t whpx_vcpu_complete_cpuid(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx);
int32_t whpx_vcpu_complete_msr_read(uint64_t part, uint32_t vp, uint64_t rip_next, uint64_t val);
int32_t whpx_request_irq(uint64_t part, uint32_t vector, uint32_t dest_apic);
int32_t whpx_request_irq_ex(uint64_t part, uint32_t vector, uint32_t dest, uint32_t is_logical, uint32_t is_level);
uint64_t whpx_watchdog_start(uint64_t part, uint32_t vp, uint64_t timeout_ms, uint32_t irq_vector, uint32_t irq_period_ms);
void whpx_watchdog_stop(uint64_t wd);

#ifdef __cplusplus
}
#endif

#endif
