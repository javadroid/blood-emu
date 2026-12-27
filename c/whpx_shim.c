#include "whpx_shim.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <WinHvPlatform.h>
#include <stdlib.h>
#include <string.h>

static __declspec(thread) int32_t g_last_hr = 0;

int32_t whpx_last_hresult(void) {
    return g_last_hr;
}

int32_t whpx_is_present(void) {
    WHV_CAPABILITY cap;
    UINT32 written = 0;
    memset(&cap, 0, sizeof(cap));
    HRESULT hr = WHvGetCapability(WHvCapabilityCodeHypervisorPresent, &cap, sizeof(cap), &written);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) {
        return 0;
    }
    return cap.HypervisorPresent ? 1 : 0;
}

uint64_t whpx_get_features(void) {
    WHV_CAPABILITY cap;
    UINT32 written = 0;
    memset(&cap, 0, sizeof(cap));
    HRESULT hr = WHvGetCapability(WHvCapabilityCodeFeatures, &cap, sizeof(cap), &written);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) {
        return 0;
    }
    return cap.Features.AsUINT64;
}

uint64_t whpx_get_ext_exits(void) {
    WHV_CAPABILITY cap;
    UINT32 written = 0;
    memset(&cap, 0, sizeof(cap));
    HRESULT hr = WHvGetCapability(WHvCapabilityCodeExtendedVmExits, &cap, sizeof(cap), &written);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) {
        return 0;
    }
    return cap.ExtendedVmExits.AsUINT64;
}

uint64_t whpx_monotonic_ms(void) {
    return (uint64_t)GetTickCount64();
}

#include <winioctl.h>

#define MAX_MMAP_SLOTS 8
typedef struct WhpxMmapSlot {
    void*  view;
    HANDLE hmap;
    HANDLE hfile;
} WhpxMmapSlot;

static WhpxMmapSlot g_mmap_slots[MAX_MMAP_SLOTS];
static INIT_ONCE g_mmap_once = INIT_ONCE_STATIC_INIT;
static CRITICAL_SECTION g_mmap_cs;

static BOOL CALLBACK init_mmap_cs(PINIT_ONCE once, PVOID param, PVOID* ctx) {
    (void)once; (void)param; (void)ctx;
    InitializeCriticalSection(&g_mmap_cs);
    return TRUE;
}

uint64_t whpx_alloc_ram(uint64_t size) {
    if (size == 0) return 0;
    void* p = VirtualAlloc(NULL, (SIZE_T)size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    return (uint64_t)(uintptr_t)p;
}

uint64_t whpx_ram_mmap_cow(const char* path, uint64_t expected_size) {
    if (!path || expected_size == 0) return 0;
    InitOnceExecuteOnce(&g_mmap_once, init_mmap_cs, NULL, NULL);
    HANDLE hfile = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS,
        NULL
    );
    if (hfile == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hfile, &sz) || (uint64_t)sz.QuadPart != expected_size) {
        CloseHandle(hfile);
        return 0;
    }
    DWORD hi = (DWORD)(expected_size >> 32);
    DWORD lo = (DWORD)(expected_size & 0xFFFFFFFFull);
    HANDLE hmap = CreateFileMappingA(hfile, NULL, PAGE_WRITECOPY, hi, lo, NULL);
    if (!hmap) {
        CloseHandle(hfile);
        return 0;
    }
    void* view = MapViewOfFile(hmap, FILE_MAP_COPY, 0, 0, (SIZE_T)expected_size);
    if (!view) {
        CloseHandle(hmap);
        CloseHandle(hfile);
        return 0;
    }
    EnterCriticalSection(&g_mmap_cs);
    int placed = 0;
    for (int i = 0; i < MAX_MMAP_SLOTS; ++i) {
        if (g_mmap_slots[i].view == NULL) {
            g_mmap_slots[i].view = view;
            g_mmap_slots[i].hmap = hmap;
            g_mmap_slots[i].hfile = hfile;
            placed = 1;
            break;
        }
    }
    LeaveCriticalSection(&g_mmap_cs);
    if (!placed) {
        UnmapViewOfFile(view);
        CloseHandle(hmap);
        CloseHandle(hfile);
        return 0;
    }
    return (uint64_t)(uintptr_t)view;
}

void whpx_free_ram(uint64_t host_ptr) {
    if (host_ptr == 0) return;
    InitOnceExecuteOnce(&g_mmap_once, init_mmap_cs, NULL, NULL);
    void* target = (void*)(uintptr_t)host_ptr;
    EnterCriticalSection(&g_mmap_cs);
    for (int i = 0; i < MAX_MMAP_SLOTS; ++i) {
        if (g_mmap_slots[i].view == target) {
            HANDLE hmap = g_mmap_slots[i].hmap;
            HANDLE hfile = g_mmap_slots[i].hfile;
            g_mmap_slots[i].view = NULL;
            g_mmap_slots[i].hmap = NULL;
            g_mmap_slots[i].hfile = NULL;
            LeaveCriticalSection(&g_mmap_cs);
            UnmapViewOfFile(target);
            if (hmap) CloseHandle(hmap);
            if (hfile) CloseHandle(hfile);
            return;
        }
    }
    LeaveCriticalSection(&g_mmap_cs);
    VirtualFree(target, 0, MEM_RELEASE);
}

int32_t whpx_ram_write(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, const uint8_t* src, uint64_t len) {
    if (host_ptr == 0 || src == NULL) return -1;
    if (offset > ram_size || len > (ram_size - offset)) return -2;
    if (len == 0) return 0;
    memcpy(((uint8_t*)(uintptr_t)host_ptr) + offset, src, (size_t)len);
    return 0;
}

int32_t whpx_ram_read(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, uint8_t* dst, uint64_t len) {
    if (host_ptr == 0 || dst == NULL) return -1;
    if (offset > ram_size || len > (ram_size - offset)) return -2;
    if (len == 0) return 0;
    memcpy(dst, ((const uint8_t*)(uintptr_t)host_ptr) + offset, (size_t)len);
    return 0;
}

int32_t whpx_ram_zero(uint64_t host_ptr, uint64_t ram_size, uint64_t offset, uint64_t len) {
    if (host_ptr == 0) return -1;
    if (offset > ram_size || len > (ram_size - offset)) return -2;
    if (len == 0) return 0;
    memset(((uint8_t*)(uintptr_t)host_ptr) + offset, 0, (size_t)len);
    return 0;
}

static void fill_seg_value(WHV_X64_SEGMENT_REGISTER* dst, const WhpxSegReg* src) {
    dst->Base = src->base;
    dst->Limit = src->limit;
    dst->Selector = src->selector;
    dst->Attributes = src->attributes;
}

static void read_seg_value(WhpxSegReg* dst, const WHV_X64_SEGMENT_REGISTER* src) {
    dst->base = src->Base;
    dst->limit = src->Limit;
    dst->selector = src->Selector;
    dst->attributes = src->Attributes;
}

uint64_t whpx_partition_create(uint32_t vcpu_count, uint32_t enable_apic) {
    WHV_PARTITION_HANDLE part = NULL;
    HRESULT hr = WHvCreatePartition(&part);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr) || part == NULL) {
        return 0;
    }

    WHV_PARTITION_PROPERTY prop;
    memset(&prop, 0, sizeof(prop));
    prop.ProcessorCount = vcpu_count;
    hr = WHvSetPartitionProperty(part, WHvPartitionPropertyCodeProcessorCount, &prop, sizeof(prop));
    if (FAILED(hr)) {
        g_last_hr = (int32_t)hr;
        WHvDeletePartition(part);
        return 0;
    }

    memset(&prop, 0, sizeof(prop));
    prop.ExtendedVmExits.X64CpuidExit = 1;
    prop.ExtendedVmExits.X64MsrExit = 1;
    prop.ExtendedVmExits.ExceptionExit = 0;
    hr = WHvSetPartitionProperty(part, WHvPartitionPropertyCodeExtendedVmExits, &prop, sizeof(prop));
    if (FAILED(hr)) {
        g_last_hr = (int32_t)hr;
        WHvDeletePartition(part);
        return 0;
    }

    // Intercept hypervisor CPUID leaf 0x40000000, leaf 0x1, leaf 0xB, leaf 0x15
    UINT32 cpuid_exits[5] = { 0x00000001u, 0x0000000Bu, 0x00000015u, 0x40000000u, 0x40000001u };
    hr = WHvSetPartitionProperty(part, WHvPartitionPropertyCodeCpuidExitList, cpuid_exits, sizeof(cpuid_exits));
    if (FAILED(hr)) {
        // Non-fatal on older builds, continue
        g_last_hr = (int32_t)hr;
    }

    if (enable_apic != 0) {
        memset(&prop, 0, sizeof(prop));
        prop.LocalApicEmulationMode = WHvX64LocalApicEmulationModeXApic;
        hr = WHvSetPartitionProperty(part, WHvPartitionPropertyCodeLocalApicEmulationMode, &prop, sizeof(prop));
        if (FAILED(hr)) {
            g_last_hr = (int32_t)hr;
            WHvDeletePartition(part);
            return 0;
        }
    }

    hr = WHvSetupPartition(part);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) {
        WHvDeletePartition(part);
        return 0;
    }
    return (uint64_t)(uintptr_t)part;
}

void whpx_partition_destroy(uint64_t part) {
    if (part != 0) {
        WHvDeletePartition((WHV_PARTITION_HANDLE)(uintptr_t)part);
    }
}

int32_t whpx_map_gpa(uint64_t part, uint64_t host_ptr, uint64_t gpa, uint64_t size, uint32_t flags) {
    if (part == 0 || host_ptr == 0 || size == 0) return -1;
    WHV_MAP_GPA_RANGE_FLAGS wf = WHvMapGpaRangeFlagNone;
    if (flags & WHPX_MAP_READ) wf |= WHvMapGpaRangeFlagRead;
    if (flags & WHPX_MAP_WRITE) wf |= WHvMapGpaRangeFlagWrite;
    if (flags & WHPX_MAP_EXECUTE) wf |= WHvMapGpaRangeFlagExecute;
    HRESULT hr = WHvMapGpaRange(
        (WHV_PARTITION_HANDLE)(uintptr_t)part,
        (void*)(uintptr_t)host_ptr,
        (WHV_GUEST_PHYSICAL_ADDRESS)gpa,
        (UINT64)size,
        wf
    );
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_create(uint64_t part, uint32_t vp) {
    if (part == 0) return -1;
    HRESULT hr = WHvCreateVirtualProcessor((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, 0);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_set_wait_for_sipi(uint64_t part, uint32_t vp) {
    if (part == 0) return -1;
    WHV_PARTITION_HANDLE ph = (WHV_PARTITION_HANDLE)(uintptr_t)part;
    // Best-effort: mark APIC enabled with BSP=0 on APs
    WHV_REGISTER_NAME apic_name = WHvX64RegisterApicBase;
    WHV_REGISTER_VALUE apic_val;
    memset(&apic_val, 0, sizeof(apic_val));
    apic_val.Reg64 = 0xFEE00800ull;
    WHvSetVirtualProcessorRegisters(ph, vp, &apic_name, 1, &apic_val);

    WHV_REGISTER_NAME act_name = WHvRegisterInternalActivityState;
    WHV_REGISTER_VALUE act_val;
    memset(&act_val, 0, sizeof(act_val));
    act_val.InternalActivity.StartupSuspend = 1;
    HRESULT hr = WHvSetVirtualProcessorRegisters(ph, vp, &act_name, 1, &act_val);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_cancel(uint64_t part, uint32_t vp) {
    if (part == 0) return -1;
    HRESULT hr = WHvCancelRunVirtualProcessor((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, 0);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

static const WHV_REGISTER_NAME g_reg_names[33] = {
    WHvX64RegisterRax, WHvX64RegisterRbx, WHvX64RegisterRcx, WHvX64RegisterRdx,
    WHvX64RegisterRsi, WHvX64RegisterRdi, WHvX64RegisterRsp, WHvX64RegisterRbp,
    WHvX64RegisterR8,  WHvX64RegisterR9,  WHvX64RegisterR10, WHvX64RegisterR11,
    WHvX64RegisterR12, WHvX64RegisterR13, WHvX64RegisterR14, WHvX64RegisterR15,
    WHvX64RegisterRip, WHvX64RegisterRflags,
    WHvX64RegisterCr0, WHvX64RegisterCr2, WHvX64RegisterCr3, WHvX64RegisterCr4,
    WHvX64RegisterEfer,
    WHvX64RegisterCs, WHvX64RegisterDs, WHvX64RegisterEs, WHvX64RegisterFs,
    WHvX64RegisterGs, WHvX64RegisterSs, WHvX64RegisterTr, WHvX64RegisterLdtr,
    WHvX64RegisterGdtr, WHvX64RegisterIdtr
};

static const WHV_REGISTER_NAME g_gpr_names[16] = {
    WHvX64RegisterRax, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRbx,
    WHvX64RegisterRsp, WHvX64RegisterRbp, WHvX64RegisterRsi, WHvX64RegisterRdi,
    WHvX64RegisterR8,  WHvX64RegisterR9,  WHvX64RegisterR10, WHvX64RegisterR11,
    WHvX64RegisterR12, WHvX64RegisterR13, WHvX64RegisterR14, WHvX64RegisterR15
};

int32_t whpx_vcpu_set_regs(uint64_t part, uint32_t vp, const WhpxRegs* regs) {
    if (part == 0 || regs == NULL) return -1;
    WHV_REGISTER_VALUE vals[33];
    memset(vals, 0, sizeof(vals));
    vals[0].Reg64 = regs->rax;
    vals[1].Reg64 = regs->rbx;
    vals[2].Reg64 = regs->rcx;
    vals[3].Reg64 = regs->rdx;
    vals[4].Reg64 = regs->rsi;
    vals[5].Reg64 = regs->rdi;
    vals[6].Reg64 = regs->rsp;
    vals[7].Reg64 = regs->rbp;
    vals[8].Reg64 = regs->r8;
    vals[9].Reg64 = regs->r9;
    vals[10].Reg64 = regs->r10;
    vals[11].Reg64 = regs->r11;
    vals[12].Reg64 = regs->r12;
    vals[13].Reg64 = regs->r13;
    vals[14].Reg64 = regs->r14;
    vals[15].Reg64 = regs->r15;
    vals[16].Reg64 = regs->rip;
    vals[17].Reg64 = regs->rflags;
    vals[18].Reg64 = regs->cr0;
    vals[19].Reg64 = regs->cr2;
    vals[20].Reg64 = regs->cr3;
    vals[21].Reg64 = regs->cr4;
    vals[22].Reg64 = regs->efer;
    fill_seg_value(&vals[23].Segment, &regs->cs);
    fill_seg_value(&vals[24].Segment, &regs->ds);
    fill_seg_value(&vals[25].Segment, &regs->es);
    fill_seg_value(&vals[26].Segment, &regs->fs);
    fill_seg_value(&vals[27].Segment, &regs->gs);
    fill_seg_value(&vals[28].Segment, &regs->ss);
    fill_seg_value(&vals[29].Segment, &regs->tr);
    fill_seg_value(&vals[30].Segment, &regs->ldtr);
    vals[31].Table.Base = regs->gdtr.base;
    vals[31].Table.Limit = regs->gdtr.limit;
    vals[32].Table.Base = regs->idtr.base;
    vals[32].Table.Limit = regs->idtr.limit;

    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, g_reg_names, 33, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_get_regs(uint64_t part, uint32_t vp, WhpxRegs* regs) {
    if (part == 0 || regs == NULL) return -1;
    WHV_REGISTER_VALUE vals[33];
    memset(vals, 0, sizeof(vals));
    HRESULT hr = WHvGetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, g_reg_names, 33, vals);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) return (int32_t)hr;

    regs->rax = vals[0].Reg64;
    regs->rbx = vals[1].Reg64;
    regs->rcx = vals[2].Reg64;
    regs->rdx = vals[3].Reg64;
    regs->rsi = vals[4].Reg64;
    regs->rdi = vals[5].Reg64;
    regs->rsp = vals[6].Reg64;
    regs->rbp = vals[7].Reg64;
    regs->r8  = vals[8].Reg64;
    regs->r9  = vals[9].Reg64;
    regs->r10 = vals[10].Reg64;
    regs->r11 = vals[11].Reg64;
    regs->r12 = vals[12].Reg64;
    regs->r13 = vals[13].Reg64;
    regs->r14 = vals[14].Reg64;
    regs->r15 = vals[15].Reg64;
    regs->rip = vals[16].Reg64;
    regs->rflags = vals[17].Reg64;
    regs->cr0 = vals[18].Reg64;
    regs->cr2 = vals[19].Reg64;
    regs->cr3 = vals[20].Reg64;
    regs->cr4 = vals[21].Reg64;
    regs->efer = vals[22].Reg64;
    read_seg_value(&regs->cs, &vals[23].Segment);
    read_seg_value(&regs->ds, &vals[24].Segment);
    read_seg_value(&regs->es, &vals[25].Segment);
    read_seg_value(&regs->fs, &vals[26].Segment);
    read_seg_value(&regs->gs, &vals[27].Segment);
    read_seg_value(&regs->ss, &vals[28].Segment);
    read_seg_value(&regs->tr, &vals[29].Segment);
    read_seg_value(&regs->ldtr, &vals[30].Segment);
    regs->gdtr.base = vals[31].Table.Base;
    regs->gdtr.limit = vals[31].Table.Limit;
    regs->gdtr.pad0 = 0;
    regs->gdtr.pad1 = 0;
    regs->idtr.base = vals[32].Table.Base;
    regs->idtr.limit = vals[32].Table.Limit;
    regs->idtr.pad0 = 0;
    regs->idtr.pad1 = 0;
    return 0;
}

static uint64_t read_gpr(WHV_PARTITION_HANDLE part, uint32_t vp, uint32_t idx) {
    if (idx >= 16) return 0;
    WHV_REGISTER_VALUE v;
    memset(&v, 0, sizeof(v));
    if (SUCCEEDED(WHvGetVirtualProcessorRegisters(part, vp, &g_gpr_names[idx], 1, &v))) {
        return v.Reg64;
    }
    return 0;
}

// Compute instruction length and decode common x86-64 MOV/MOVZX/MOVSX MMIO instructions.
static void decode_mmio_inst(
    WHV_PARTITION_HANDLE part,
    uint32_t vp,
    const uint8_t* bytes,
    uint8_t nbytes,
    uint32_t is_write,
    WhpxExit* out
) {
    uint32_t i = 0;
    uint32_t has_66 = 0;
    uint32_t rex = 0;
    uint32_t rex_w = 0;
    uint32_t rex_r = 0;
    uint32_t rex_x = 0;
    uint32_t rex_b = 0;

    while (i < nbytes) {
        uint8_t b = bytes[i];
        if (b == 0x66) { has_66 = 1; i++; continue; }
        if (b == 0x67 || b == 0xF0 || b == 0xF2 || b == 0xF3 ||
            b == 0x2E || b == 0x36 || b == 0x3E || b == 0x26 ||
            b == 0x64 || b == 0x65) {
            i++;
            continue;
        }
        if (b >= 0x40 && b <= 0x4F) {
            rex = b;
            rex_w = (b >> 3) & 1u;
            rex_r = (b >> 2) & 1u;
            rex_x = (b >> 1) & 1u;
            rex_b = b & 1u;
            (void)rex;
            (void)rex_x;
            i++;
            continue;
        }
        break;
    }
    if (i >= nbytes) return;

    uint8_t op = bytes[i++];
    uint32_t size = rex_w ? 8u : (has_66 ? 2u : 4u);
    uint32_t is_0f = 0;
    if (op == 0x0F && i < nbytes) {
        is_0f = 1;
        op = bytes[i++];
    }

    uint32_t imm_size = 0;
    uint32_t reg_idx = 0;
    uint32_t has_modrm = 1;
    uint32_t is_imm_write = 0;

    if (!is_0f) {
        switch (op) {
            case 0x88: size = 1; break; // MOV r/m8, r8
            case 0x89: break;           // MOV r/m, r
            case 0x8A: size = 1; break; // MOV r8, r/m8
            case 0x8B: break;           // MOV r, r/m
            case 0xC6: size = 1; imm_size = 1; is_imm_write = 1; break; // MOV r/m8, imm8
            case 0xC7: imm_size = (size == 2) ? 2u : 4u; is_imm_write = 1; break; // MOV r/m, imm
            case 0xA0: size = 1; imm_size = 8; has_modrm = 0; reg_idx = 0; break;
            case 0xA1: imm_size = 8; has_modrm = 0; reg_idx = 0; break;
            case 0xA2: size = 1; imm_size = 8; has_modrm = 0; reg_idx = 0; break;
            case 0xA3: imm_size = 8; has_modrm = 0; reg_idx = 0; break;
            case 0x84: size = 1; break; // TEST r/m8, r8 (treated as read)
            case 0x85: break;           // TEST r/m, r
            case 0x38: size = 1; break; // CMP r/m8, r8
            case 0x39: break;           // CMP r/m, r
            case 0x3A: size = 1; break; // CMP r8, r/m8
            case 0x3B: break;           // CMP r, r/m
            case 0x80: size = 1; imm_size = 1; break;
            case 0x81: imm_size = (size == 2) ? 2u : 4u; break;
            case 0x83: imm_size = 1; break;
            default: break;
        }
    } else {
        switch (op) {
            case 0xB6: size = 1; break; // MOVZX r, r/m8
            case 0xB7: size = 2; break; // MOVZX r, r/m16
            case 0xBE: size = 1; break; // MOVSX r, r/m8
            case 0xBF: size = 2; break; // MOVSX r, r/m16
            default: break;
        }
    }

    if (has_modrm && i < nbytes) {
        uint8_t modrm = bytes[i++];
        uint8_t mod = (modrm >> 6) & 3u;
        uint8_t reg = (modrm >> 3) & 7u;
        uint8_t rm  = modrm & 7u;
        reg_idx = reg | (rex_r << 3);

        if (mod != 3 && rm == 4 && i < nbytes) {
            uint8_t sib = bytes[i++];
            uint8_t base = sib & 7u;
            if (mod == 0 && base == 5) {
                i += 4;
            }
        } else if (mod == 0 && rm == 5) {
            i += 4;
        }
        (void)rex_b;

        if (mod == 1) i += 1;
        else if (mod == 2) i += 4;
    }

    uint64_t imm_val = 0;
    if (imm_size > 0 && i + imm_size <= nbytes) {
        for (uint32_t k = 0; k < imm_size; k++) {
            imm_val |= ((uint64_t)bytes[i + k]) << (k * 8);
        }
        i += imm_size;
    }

    out->access_size = size;
    out->mmio_reg = reg_idx;
    if (out->inst_len == 0 && i > 0) {
        out->inst_len = i;
    }
    if (is_write) {
        if (is_imm_write) {
            out->value = imm_val;
        } else {
            uint64_t rval = read_gpr(part, vp, reg_idx);
            if (size == 1) rval &= 0xFFull;
            else if (size == 2) rval &= 0xFFFFull;
            else if (size == 4) rval &= 0xFFFFFFFFull;
            out->value = rval;
        }
    }
}

int32_t whpx_vcpu_run(uint64_t part, uint32_t vp, WhpxExit* out_exit) {
    if (part == 0 || out_exit == NULL) return -1;
    memset(out_exit, 0, sizeof(*out_exit));

    WHV_RUN_VP_EXIT_CONTEXT ctx;
    memset(&ctx, 0, sizeof(ctx));
    HRESULT hr = WHvRunVirtualProcessor((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, &ctx, sizeof(ctx));
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) {
        out_exit->reason = WHPX_EXIT_UNRECOVERABLE;
        out_exit->value = (uint64_t)(uint32_t)hr;
        return (int32_t)hr;
    }

    out_exit->rip = ctx.VpContext.Rip;
    out_exit->inst_len = ctx.VpContext.InstructionLength;

    switch (ctx.ExitReason) {
        case WHvRunVpExitReasonX64IoPortAccess: {
            out_exit->port = ctx.IoPortAccess.PortNumber;
            out_exit->access_size = ctx.IoPortAccess.AccessInfo.AccessSize;
            out_exit->is_write = ctx.IoPortAccess.AccessInfo.IsWrite ? 1u : 0u;
            out_exit->flags =
                (ctx.IoPortAccess.AccessInfo.StringOp ? 1u : 0u) |
                (ctx.IoPortAccess.AccessInfo.RepPrefix ? 2u : 0u);
            out_exit->value = ctx.IoPortAccess.Rax;
            out_exit->gpa = ctx.IoPortAccess.AccessInfo.IsWrite ? ctx.IoPortAccess.Rsi : ctx.IoPortAccess.Rdi;
            out_exit->cpuid_leaf = (uint32_t)ctx.IoPortAccess.Rcx;
            out_exit->reason = ctx.IoPortAccess.AccessInfo.IsWrite ? WHPX_EXIT_IO_OUT : WHPX_EXIT_IO_IN;
            break;
        }
        case WHvRunVpExitReasonMemoryAccess: {
            out_exit->gpa = ctx.MemoryAccess.Gpa;
            uint32_t is_write = (ctx.MemoryAccess.AccessInfo.AccessType == WHvMemoryAccessWrite) ? 1u : 0u;
            out_exit->is_write = is_write;
            out_exit->reason = is_write ? WHPX_EXIT_MMIO_WRITE : WHPX_EXIT_MMIO_READ;
            out_exit->access_size = 4;
            decode_mmio_inst(
                (WHV_PARTITION_HANDLE)(uintptr_t)part,
                vp,
                ctx.MemoryAccess.InstructionBytes,
                ctx.MemoryAccess.InstructionByteCount,
                is_write,
                out_exit
            );
            break;
        }
        case WHvRunVpExitReasonX64Halt:
            out_exit->reason = WHPX_EXIT_HALT;
            break;
        case WHvRunVpExitReasonX64Cpuid:
            out_exit->reason = WHPX_EXIT_CPUID;
            out_exit->cpuid_leaf = (uint32_t)ctx.CpuidAccess.Rax;
            out_exit->cpuid_subleaf = (uint32_t)ctx.CpuidAccess.Rcx;
            out_exit->value = ((uint64_t)(uint32_t)ctx.CpuidAccess.DefaultResultRdx << 32) |
                              (uint32_t)ctx.CpuidAccess.DefaultResultRax;
            out_exit->gpa = ((uint64_t)(uint32_t)ctx.CpuidAccess.DefaultResultRcx << 32) |
                            (uint32_t)ctx.CpuidAccess.DefaultResultRbx;
            break;
        case WHvRunVpExitReasonX64MsrAccess:
            out_exit->msr_number = ctx.MsrAccess.MsrNumber;
            out_exit->is_write = ctx.MsrAccess.AccessInfo.IsWrite ? 1u : 0u;
            out_exit->msr_value = (ctx.MsrAccess.Rdx << 32) | (ctx.MsrAccess.Rax & 0xFFFFFFFFull);
            out_exit->reason = out_exit->is_write ? WHPX_EXIT_MSR_WRITE : WHPX_EXIT_MSR_READ;
            break;
        case WHvRunVpExitReasonException:
            out_exit->reason = WHPX_EXIT_EXCEPTION;
            out_exit->port = ctx.VpException.ExceptionType;
            out_exit->value = ctx.VpException.ErrorCode;
            out_exit->gpa = ctx.VpException.ExceptionParameter;
            break;
        case WHvRunVpExitReasonCanceled:
            out_exit->reason = WHPX_EXIT_CANCELED;
            break;
        case WHvRunVpExitReasonUnrecoverableException:
            out_exit->reason = WHPX_EXIT_UNRECOVERABLE;
            break;
        default:
            out_exit->reason = WHPX_EXIT_UNKNOWN;
            out_exit->value = (uint64_t)ctx.ExitReason;
            break;
    }
    return 0;
}

int32_t whpx_vcpu_advance_rip(uint64_t part, uint32_t vp, uint64_t rip_next) {
    WHV_REGISTER_NAME name = WHvX64RegisterRip;
    WHV_REGISTER_VALUE val;
    memset(&val, 0, sizeof(val));
    val.Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, &name, 1, &val);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_complete_io_in(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t access_size, uint64_t val) {
    WHV_REGISTER_NAME names[2] = { WHvX64RegisterRax, WHvX64RegisterRip };
    WHV_REGISTER_VALUE vals[2];
    memset(vals, 0, sizeof(vals));
    WHvGetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, &names[0], 1, &vals[0]);
    if (access_size == 1) vals[0].Reg64 = (vals[0].Reg64 & ~0xFFull) | (val & 0xFFull);
    else if (access_size == 2) vals[0].Reg64 = (vals[0].Reg64 & ~0xFFFFull) | (val & 0xFFFFull);
    else vals[0].Reg64 = val & 0xFFFFFFFFull;
    vals[1].Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, names, 2, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_complete_io_string(uint64_t part, uint32_t vp, uint64_t rip_next, uint64_t new_rsi_or_rdi, uint64_t new_rcx) {
    WHV_REGISTER_NAME names[3] = { WHvX64RegisterRsi, WHvX64RegisterRcx, WHvX64RegisterRip };
    WHV_REGISTER_VALUE vals[3];
    memset(vals, 0, sizeof(vals));
    vals[0].Reg64 = new_rsi_or_rdi;
    vals[1].Reg64 = new_rcx;
    vals[2].Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, names, 3, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_complete_mmio_read(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t reg_idx, uint32_t access_size, uint64_t val) {
    if (reg_idx >= 16) return whpx_vcpu_advance_rip(part, vp, rip_next);
    WHV_REGISTER_NAME names[2] = { g_gpr_names[reg_idx], WHvX64RegisterRip };
    WHV_REGISTER_VALUE vals[2];
    memset(vals, 0, sizeof(vals));
    WHvGetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, &names[0], 1, &vals[0]);
    if (access_size == 1) vals[0].Reg64 = (vals[0].Reg64 & ~0xFFull) | (val & 0xFFull);
    else if (access_size == 2) vals[0].Reg64 = (vals[0].Reg64 & ~0xFFFFull) | (val & 0xFFFFull);
    else if (access_size == 4) vals[0].Reg64 = val & 0xFFFFFFFFull;
    else vals[0].Reg64 = val;
    vals[1].Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, names, 2, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_complete_cpuid(uint64_t part, uint32_t vp, uint64_t rip_next, uint32_t eax, uint32_t ebx, uint32_t ecx, uint32_t edx) {
    WHV_REGISTER_NAME names[5] = {
        WHvX64RegisterRax, WHvX64RegisterRbx, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRip
    };
    WHV_REGISTER_VALUE vals[5];
    memset(vals, 0, sizeof(vals));
    vals[0].Reg64 = (uint64_t)eax;
    vals[1].Reg64 = (uint64_t)ebx;
    vals[2].Reg64 = (uint64_t)ecx;
    vals[3].Reg64 = (uint64_t)edx;
    vals[4].Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, names, 5, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_vcpu_complete_msr_read(uint64_t part, uint32_t vp, uint64_t rip_next, uint64_t val) {
    WHV_REGISTER_NAME names[3] = { WHvX64RegisterRax, WHvX64RegisterRdx, WHvX64RegisterRip };
    WHV_REGISTER_VALUE vals[3];
    memset(vals, 0, sizeof(vals));
    vals[0].Reg64 = val & 0xFFFFFFFFull;
    vals[1].Reg64 = (val >> 32) & 0xFFFFFFFFull;
    vals[2].Reg64 = rip_next;
    HRESULT hr = WHvSetVirtualProcessorRegisters((WHV_PARTITION_HANDLE)(uintptr_t)part, vp, names, 3, vals);
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_request_irq_ex(uint64_t part, uint32_t vector, uint32_t dest, uint32_t is_logical, uint32_t is_level) {
    if (part == 0) return -1;
    WHV_INTERRUPT_CONTROL ctrl;
    memset(&ctrl, 0, sizeof(ctrl));
    ctrl.Type = WHvX64InterruptTypeFixed;
    ctrl.DestinationMode = is_logical ? WHvX64InterruptDestinationModeLogical : WHvX64InterruptDestinationModePhysical;
    ctrl.TriggerMode = is_level ? WHvX64InterruptTriggerModeLevel : WHvX64InterruptTriggerModeEdge;
    ctrl.Destination = dest;
    ctrl.Vector = vector;
    HRESULT hr = WHvRequestInterrupt((WHV_PARTITION_HANDLE)(uintptr_t)part, &ctrl, sizeof(ctrl));
    g_last_hr = (int32_t)hr;
    return FAILED(hr) ? (int32_t)hr : 0;
}

int32_t whpx_request_irq(uint64_t part, uint32_t vector, uint32_t dest_apic) {
    return whpx_request_irq_ex(part, vector, dest_apic, 0, 0);
}

typedef struct WhpxWatchdog {
    WHV_PARTITION_HANDLE part;
    uint32_t vcpu_count;
    uint64_t timeout_ms;
    uint32_t irq_vector;
    uint32_t irq_period_ms;
    volatile LONG stop_flag;
    HANDLE thread;
} WhpxWatchdog;

static DWORD WINAPI whpx_watchdog_proc(LPVOID param) {
    WhpxWatchdog* wd = (WhpxWatchdog*)param;
    uint64_t start_ms = GetTickCount64();
    uint64_t last_irq_ms = start_ms;
    uint64_t last_cancel_ms = 0;

    while (InterlockedCompareExchange(&wd->stop_flag, 0, 0) == 0) {
        Sleep(10);
        if (InterlockedCompareExchange(&wd->stop_flag, 0, 0) != 0) break;

        uint64_t now = GetTickCount64();
        if (wd->irq_vector != 0 && wd->irq_period_ms > 0 && (now - last_irq_ms) >= wd->irq_period_ms) {
            WHV_INTERRUPT_CONTROL ctrl;
            memset(&ctrl, 0, sizeof(ctrl));
            ctrl.Type = WHvX64InterruptTypeFixed;
            ctrl.DestinationMode = WHvX64InterruptDestinationModePhysical;
            ctrl.TriggerMode = WHvX64InterruptTriggerModeEdge;
            ctrl.Destination = 0;
            ctrl.Vector = wd->irq_vector;
            WHvRequestInterrupt(wd->part, &ctrl, sizeof(ctrl));
            last_irq_ms = now;
        }
        if (wd->timeout_ms > 0 && (now - start_ms) >= wd->timeout_ms) {
            if (last_cancel_ms == 0 || (now - last_cancel_ms) >= 50) {
                for (uint32_t i = 0; i < wd->vcpu_count; ++i) {
                    WHvCancelRunVirtualProcessor(wd->part, i, 0);
                }
                last_cancel_ms = now;
            }
        }
    }
    return 0;
}

uint64_t whpx_watchdog_start(uint64_t part, uint32_t vp, uint64_t timeout_ms, uint32_t irq_vector, uint32_t irq_period_ms) {
    if (part == 0) return 0;
    WhpxWatchdog* wd = (WhpxWatchdog*)calloc(1, sizeof(WhpxWatchdog));
    if (!wd) return 0;
    wd->part = (WHV_PARTITION_HANDLE)(uintptr_t)part;
    wd->vcpu_count = (vp == 0) ? 1u : vp;
    wd->timeout_ms = timeout_ms;
    wd->irq_vector = irq_vector;
    wd->irq_period_ms = irq_period_ms;
    wd->stop_flag = 0;
    wd->thread = CreateThread(NULL, 0, whpx_watchdog_proc, wd, 0, NULL);
    if (!wd->thread) {
        free(wd);
        return 0;
    }
    return (uint64_t)(uintptr_t)wd;
}

void whpx_watchdog_stop(uint64_t handle) {
    WhpxWatchdog* wd = (WhpxWatchdog*)(uintptr_t)handle;
    if (!wd) return;
    InterlockedExchange(&wd->stop_flag, 1);
    for (uint32_t i = 0; i < wd->vcpu_count; ++i) {
        WHvCancelRunVirtualProcessor(wd->part, i, 0);
    }
    if (wd->thread) {
        WaitForSingleObject(wd->thread, 2000);
        CloseHandle(wd->thread);
    }
    free(wd);
}

/* ---- VM Snapshot Save / Restore (vCPU full state + sparse guest RAM) ---- */

static const WHV_REGISTER_NAME g_snap_regs[52] = {
    WHvX64RegisterRax, WHvX64RegisterRbx, WHvX64RegisterRcx, WHvX64RegisterRdx,
    WHvX64RegisterRsi, WHvX64RegisterRdi, WHvX64RegisterRsp, WHvX64RegisterRbp,
    WHvX64RegisterR8,  WHvX64RegisterR9,  WHvX64RegisterR10, WHvX64RegisterR11,
    WHvX64RegisterR12, WHvX64RegisterR13, WHvX64RegisterR14, WHvX64RegisterR15,
    WHvX64RegisterRip, WHvX64RegisterRflags,
    WHvX64RegisterCr0, WHvX64RegisterCr2, WHvX64RegisterCr3, WHvX64RegisterCr4, WHvX64RegisterCr8,
    WHvX64RegisterDr0, WHvX64RegisterDr1, WHvX64RegisterDr2, WHvX64RegisterDr3,
    WHvX64RegisterDr6, WHvX64RegisterDr7,
    WHvX64RegisterXCr0,
    WHvX64RegisterCs, WHvX64RegisterDs, WHvX64RegisterEs, WHvX64RegisterFs,
    WHvX64RegisterGs, WHvX64RegisterSs, WHvX64RegisterTr, WHvX64RegisterLdtr,
    WHvX64RegisterGdtr, WHvX64RegisterIdtr,
    WHvX64RegisterTsc, WHvX64RegisterEfer, WHvX64RegisterKernelGsBase, WHvX64RegisterApicBase,
    WHvX64RegisterPat, WHvX64RegisterSysenterCs, WHvX64RegisterSysenterEip, WHvX64RegisterSysenterEsp,
    WHvX64RegisterStar, WHvX64RegisterLstar, WHvX64RegisterCstar, WHvX64RegisterSfmask
};

static const WHV_REGISTER_NAME g_snap_opt_regs[5] = {
    WHvX64RegisterTscAux,
    WHvX64RegisterMsrIa32MiscEnable,
    WHvRegisterInternalActivityState,
    WHvRegisterInterruptState,
    WHvRegisterPendingInterruption
};

#define SNAP_VP_MAGIC 0x50565342u /* "BSVP" */

int32_t whpx_vcpu_save_state(uint64_t part, uint32_t vp, uint8_t* dst, uint32_t dst_cap) {
    if (part == 0 || !dst) return -1;
    WHV_PARTITION_HANDLE ph = (WHV_PARTITION_HANDLE)(uintptr_t)part;

    WHV_REGISTER_VALUE vals[52];
    memset(vals, 0, sizeof(vals));
    HRESULT hr = WHvGetVirtualProcessorRegisters(ph, vp, g_snap_regs, 52, vals);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) return (int32_t)hr;

    WHV_REGISTER_VALUE opt_vals[5];
    memset(opt_vals, 0, sizeof(opt_vals));
    uint32_t opt_mask = 0;
    for (uint32_t i = 0; i < 5; ++i) {
        if (SUCCEEDED(WHvGetVirtualProcessorRegisters(ph, vp, &g_snap_opt_regs[i], 1, &opt_vals[i]))) {
            opt_mask |= (1u << i);
        }
    }

    uint8_t* xsave_buf = (uint8_t*)calloc(1, 16384);
    uint8_t* lapic_buf = (uint8_t*)calloc(1, 16384);
    if (!xsave_buf || !lapic_buf) {
        free(xsave_buf);
        free(lapic_buf);
        return -2;
    }
    UINT32 xsave_len = 0;
    if (FAILED(WHvGetVirtualProcessorState(ph, vp, WHvVirtualProcessorStateTypeXsaveState, xsave_buf, 16384, &xsave_len))) {
        xsave_len = 0;
        WHvGetVirtualProcessorXsaveState(ph, vp, xsave_buf, 16384, &xsave_len);
    }
    UINT32 lapic_len = 0;
    if (FAILED(WHvGetVirtualProcessorState(ph, vp, WHvVirtualProcessorStateTypeInterruptControllerState2, lapic_buf, 16384, &lapic_len))) {
        lapic_len = 0;
        WHvGetVirtualProcessorInterruptControllerState2(ph, vp, lapic_buf, 16384, &lapic_len);
    }

    uint64_t need = 4u + 4u + sizeof(vals) + 4u + sizeof(opt_vals) + 4u + xsave_len + 4u + lapic_len;
    if (need > (uint64_t)dst_cap) {
        free(xsave_buf);
        free(lapic_buf);
        return -3;
    }

    uint32_t off = 0;
    uint32_t magic = SNAP_VP_MAGIC;
    uint32_t reg_count = 52;
    memcpy(dst + off, &magic, 4); off += 4;
    memcpy(dst + off, &reg_count, 4); off += 4;
    memcpy(dst + off, vals, sizeof(vals)); off += (uint32_t)sizeof(vals);
    memcpy(dst + off, &opt_mask, 4); off += 4;
    memcpy(dst + off, opt_vals, sizeof(opt_vals)); off += (uint32_t)sizeof(opt_vals);
    memcpy(dst + off, &xsave_len, 4); off += 4;
    if (xsave_len > 0) { memcpy(dst + off, xsave_buf, xsave_len); off += xsave_len; }
    memcpy(dst + off, &lapic_len, 4); off += 4;
    if (lapic_len > 0) { memcpy(dst + off, lapic_buf, lapic_len); off += lapic_len; }

    free(xsave_buf);
    free(lapic_buf);
    return (int32_t)off;
}

int32_t whpx_vcpu_load_state(uint64_t part, uint32_t vp, const uint8_t* src, uint32_t src_len) {
    if (part == 0 || !src || src_len < 16) return -1;
    WHV_PARTITION_HANDLE ph = (WHV_PARTITION_HANDLE)(uintptr_t)part;

    uint32_t off = 0;
    uint32_t magic = 0, reg_count = 0;
    memcpy(&magic, src + off, 4); off += 4;
    memcpy(&reg_count, src + off, 4); off += 4;
    if (magic != SNAP_VP_MAGIC || reg_count != 52) return -2;

    WHV_REGISTER_VALUE vals[52];
    if (off + sizeof(vals) + 4u + 5u * sizeof(WHV_REGISTER_VALUE) + 8u > src_len) return -3;
    memcpy(vals, src + off, sizeof(vals)); off += (uint32_t)sizeof(vals);

    uint32_t opt_mask = 0;
    WHV_REGISTER_VALUE opt_vals[5];
    memcpy(&opt_mask, src + off, 4); off += 4;
    memcpy(opt_vals, src + off, sizeof(opt_vals)); off += (uint32_t)sizeof(opt_vals);

    uint32_t xsave_len = 0;
    memcpy(&xsave_len, src + off, 4); off += 4;
    if (off + xsave_len + 4u > src_len) return -4;
    const uint8_t* xsave_ptr = src + off; off += xsave_len;

    uint32_t lapic_len = 0;
    memcpy(&lapic_len, src + off, 4); off += 4;
    if (off + lapic_len > src_len) return -5;
    const uint8_t* lapic_ptr = src + off; off += lapic_len;

    // 1) Pre-restore mode & paging & XCR0 registers so segments and XSAVE accept valid state.
    WHV_REGISTER_NAME pre_names[5] = {
        WHvX64RegisterCr0, WHvX64RegisterCr4, WHvX64RegisterEfer, WHvX64RegisterCr3, WHvX64RegisterXCr0
    };
    WHV_REGISTER_VALUE pre_vals[5] = { vals[18], vals[21], vals[41], vals[20], vals[29] };
    WHvSetVirtualProcessorRegisters(ph, vp, pre_names, 5, pre_vals);

    // 2) Restore full architectural register batch.
    HRESULT hr = WHvSetVirtualProcessorRegisters(ph, vp, g_snap_regs, 52, vals);
    g_last_hr = (int32_t)hr;
    if (FAILED(hr)) return (int32_t)hr;

    // 3) Optional MSRs (TscAux, MsrIa32MiscEnable) best-effort.
    for (uint32_t i = 0; i < 2; ++i) {
        if (opt_mask & (1u << i)) {
            WHvSetVirtualProcessorRegisters(ph, vp, &g_snap_opt_regs[i], 1, &opt_vals[i]);
        }
    }

    // 4) XSAVE state.
    if (xsave_len > 0) {
        if (FAILED(WHvSetVirtualProcessorState(ph, vp, WHvVirtualProcessorStateTypeXsaveState, xsave_ptr, xsave_len))) {
            WHvSetVirtualProcessorXsaveState(ph, vp, xsave_ptr, xsave_len);
        }
    }

    // 5) Local APIC state.
    if (lapic_len > 0) {
        if (FAILED(WHvSetVirtualProcessorState(ph, vp, WHvVirtualProcessorStateTypeInterruptControllerState2, lapic_ptr, lapic_len))) {
            WHvSetVirtualProcessorInterruptControllerState2(ph, vp, lapic_ptr, lapic_len);
        }
    }

    // 6) Activity / interrupt shadow / pending interruption LAST.
    for (uint32_t i = 2; i < 5; ++i) {
        if (opt_mask & (1u << i)) {
            WHvSetVirtualProcessorRegisters(ph, vp, &g_snap_opt_regs[i], 1, &opt_vals[i]);
        }
    }
    return 0;
}

#define SNAP_RAM_BUF_CAP (4u * 1024u * 1024u)

static int32_t ram_write_all(HANDLE h, const uint8_t* data, uint32_t len) {
    uint32_t done = 0;
    while (done < len) {
        DWORD put = 0;
        if (!WriteFile(h, data + done, len - done, &put, NULL) || put == 0) return -1;
        done += (uint32_t)put;
    }
    return 0;
}

static int32_t ram_read_all(HANDLE h, uint8_t* data, uint32_t len) {
    uint32_t done = 0;
    while (done < len) {
        DWORD got = 0;
        if (!ReadFile(h, data + done, len - done, &got, NULL) || got == 0) return -1;
        done += (uint32_t)got;
    }
    return 0;
}

static int page_is_nonzero(const uint8_t* p) {
    const uint64_t* p64 = (const uint64_t*)p;
    for (int k = 0; k < 512; ++k) {
        if (p64[k] != 0) return 1;
    }
    return 0;
}

static int32_t save_ram_stream(HANDLE h, const uint8_t* base, uint64_t size, uint8_t* io_buf) {
    LARGE_INTEGER count_pos, cur_pos;
    LARGE_INTEGER zero; zero.QuadPart = 0;
    if (!SetFilePointerEx(h, zero, &count_pos, FILE_CURRENT)) return -1;
    uint64_t count = 0;
    if (ram_write_all(h, (const uint8_t*)&count, 8) != 0) return -2;

    uint32_t pages = (uint32_t)(size / 4096ull);
    uint32_t used = 0;
    for (uint32_t pg = 0; pg < pages; ++pg) {
        const uint8_t* p = base + (uint64_t)pg * 4096ull;
        if (!page_is_nonzero(p)) continue;
        if (used + 4100u > SNAP_RAM_BUF_CAP) {
            if (ram_write_all(h, io_buf, used) != 0) return -3;
            used = 0;
        }
        memcpy(io_buf + used, &pg, 4);
        memcpy(io_buf + used + 4, p, 4096);
        used += 4100u;
        count++;
    }
    if (used > 0 && ram_write_all(h, io_buf, used) != 0) return -4;

    if (!SetFilePointerEx(h, zero, &cur_pos, FILE_CURRENT)) return -5;
    if (!SetFilePointerEx(h, count_pos, NULL, FILE_BEGIN)) return -6;
    if (ram_write_all(h, (const uint8_t*)&count, 8) != 0) return -7;
    if (!SetFilePointerEx(h, cur_pos, NULL, FILE_BEGIN)) return -8;
    return 0;
}

static int32_t load_ram_stream(HANDLE h, uint8_t* base, uint64_t size, uint8_t* io_buf) {
    memset(base, 0, (size_t)size);
    uint64_t count = 0;
    if (ram_read_all(h, (uint8_t*)&count, 8) != 0) return -1;
    uint32_t pages = (uint32_t)(size / 4096ull);
    uint32_t batch_cap = SNAP_RAM_BUF_CAP / 4100u;
    uint64_t rem = count;
    while (rem > 0) {
        uint32_t take = (rem > (uint64_t)batch_cap) ? batch_cap : (uint32_t)rem;
        uint32_t bytes = take * 4100u;
        if (ram_read_all(h, io_buf, bytes) != 0) return -2;
        for (uint32_t i = 0; i < take; ++i) {
            const uint8_t* rec = io_buf + i * 4100u;
            uint32_t pg = 0;
            memcpy(&pg, rec, 4);
            if (pg >= pages) return -3;
            memcpy(base + (uint64_t)pg * 4096ull, rec + 4, 4096);
        }
        rem -= take;
    }
    return 0;
}

int32_t whpx_ram_save_sparse(uint64_t ram_ptr, uint64_t ram_size, uint64_t as_ptr, uint64_t as_size, const char* path) {
    if (!ram_ptr || !path) return -1;
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -2;
    uint8_t* io_buf = (uint8_t*)malloc(SNAP_RAM_BUF_CAP);
    if (!io_buf) { CloseHandle(h); return -3; }

    int32_t rc = 0;
    const char magic[8] = "BLDRAM01";
    if (ram_write_all(h, (const uint8_t*)magic, 8) != 0 ||
        ram_write_all(h, (const uint8_t*)&ram_size, 8) != 0 ||
        ram_write_all(h, (const uint8_t*)&as_size, 8) != 0) {
        rc = -4;
    } else if (save_ram_stream(h, (const uint8_t*)(uintptr_t)ram_ptr, ram_size, io_buf) != 0) {
        rc = -5;
    } else if (as_ptr && as_size > 0 && save_ram_stream(h, (const uint8_t*)(uintptr_t)as_ptr, as_size, io_buf) != 0) {
        rc = -6;
    }
    if (rc == 0) FlushFileBuffers(h);
    free(io_buf);
    CloseHandle(h);
    return rc;
}

int32_t whpx_ram_load_sparse(uint64_t ram_ptr, uint64_t ram_size, uint64_t as_ptr, uint64_t as_size, const char* path) {
    if (!ram_ptr || !path) return -1;
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return -2;
    uint8_t* io_buf = (uint8_t*)malloc(SNAP_RAM_BUF_CAP);
    if (!io_buf) { CloseHandle(h); return -3; }

    int32_t rc = 0;
    char magic[8];
    uint64_t file_ram_sz = 0, file_as_sz = 0;
    if (ram_read_all(h, (uint8_t*)magic, 8) != 0 || memcmp(magic, "BLDRAM01", 8) != 0 ||
        ram_read_all(h, (uint8_t*)&file_ram_sz, 8) != 0 ||
        ram_read_all(h, (uint8_t*)&file_as_sz, 8) != 0 ||
        file_ram_sz != ram_size || file_as_sz != as_size) {
        rc = -4;
    } else if (load_ram_stream(h, (uint8_t*)(uintptr_t)ram_ptr, ram_size, io_buf) != 0) {
        rc = -5;
    } else if (as_ptr && as_size > 0 && load_ram_stream(h, (uint8_t*)(uintptr_t)as_ptr, as_size, io_buf) != 0) {
        rc = -6;
    }
    free(io_buf);
    CloseHandle(h);
    return rc;
}

static int32_t ram_write_at(HANDLE h, uint64_t offset, const uint8_t* src, uint64_t len) {
    uint64_t done = 0;
    while (done < len) {
        uint64_t rem = len - done;
        DWORD chunk = (rem > 0x10000000ull) ? 0x10000000u : (DWORD)rem;
        OVERLAPPED ov;
        memset(&ov, 0, sizeof(ov));
        uint64_t at = offset + done;
        ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
        ov.OffsetHigh = (DWORD)(at >> 32);
        DWORD put = 0;
        if (!WriteFile(h, src + done, chunk, &put, &ov) || put == 0) return -1;
        done += (uint64_t)put;
    }
    return 0;
}

static int page_is_zero(const uint8_t* p) {
    const uint64_t* q = (const uint64_t*)p;
    for (int i = 0; i < 512; ++i) {
        if (q[i] != 0) return 0;
    }
    return 1;
}

/* Save guest RAM as an NTFS-sparse raw image of exact logical size `size`.
 * Contiguous non-zero 4 KiB pages are coalesced up to 4 MiB per WriteFile. */
int32_t whpx_ram_save_raw_sparse(uint64_t ptr, uint64_t size, const char* path) {
    if (!ptr || size == 0 || !path) return -1;
    HANDLE h = CreateFileA(
        path,
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) return -2;
    DWORD ret = 0;
    DeviceIoControl(h, FSCTL_SET_SPARSE, NULL, 0, NULL, 0, &ret, NULL);
    LARGE_INTEGER pos;
    pos.QuadPart = (LONGLONG)size;
    if (!SetFilePointerEx(h, pos, NULL, FILE_BEGIN) || !SetEndOfFile(h)) {
        CloseHandle(h);
        return -3;
    }

    const uint8_t* base = (const uint8_t*)(uintptr_t)ptr;
    const uint64_t max_run = 4ull * 1024ull * 1024ull;
    uint64_t off = 0;
    int32_t rc = 0;
    while (off < size && rc == 0) {
        uint64_t rem = size - off;
        if (rem >= 4096ull && page_is_zero(base + off)) {
            off += 4096ull;
            continue;
        }
        uint64_t run_start = off;
        off += (rem < 4096ull) ? rem : 4096ull;
        while (off < size && (off - run_start) < max_run) {
            uint64_t r2 = size - off;
            if (r2 >= 4096ull && page_is_zero(base + off)) break;
            off += (r2 < 4096ull) ? r2 : 4096ull;
        }
        if (ram_write_at(h, run_start, base + run_start, off - run_start) != 0) {
            rc = -4;
            break;
        }
    }
    if (rc == 0) FlushFileBuffers(h);
    CloseHandle(h);
    return rc;
}

/* Parallel sparse loader for `ram.raw` / `as_ram.raw` into VirtualAlloc PAGE_READWRITE RAM.
 * Splits allocated NTFS ranges into <= 16 MiB chunks and reads across up to 4 worker threads. */
typedef struct RamLoadChunk {
    uint64_t off;
    uint64_t len;
} RamLoadChunk;

typedef struct RamLoadCtx {
    const char* path;
    uint8_t* base;
    uint64_t size;
    const RamLoadChunk* chunks;
    LONG count;
    volatile LONG next;
    volatile LONG error;
} RamLoadCtx;

static DWORD WINAPI ram_load_worker(LPVOID arg) {
    RamLoadCtx* ctx = (RamLoadCtx*)arg;
    HANDLE h = CreateFileA(
        ctx->path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        InterlockedExchange(&ctx->error, -10);
        return 1;
    }
    for (;;) {
        LONG idx = InterlockedIncrement(&ctx->next) - 1;
        if (idx >= ctx->count || InterlockedCompareExchange(&ctx->error, 0, 0) != 0) break;
        uint64_t roff = ctx->chunks[idx].off;
        uint64_t rlen = ctx->chunks[idx].len;
        if (roff > ctx->size || rlen > ctx->size - roff) {
            InterlockedExchange(&ctx->error, -4);
            break;
        }
        uint64_t done = 0;
        while (done < rlen) {
            uint64_t rem = rlen - done;
            DWORD chunk = (rem > 0x04000000ull) ? 0x04000000u : (DWORD)rem;
            OVERLAPPED ov;
            memset(&ov, 0, sizeof(ov));
            uint64_t at = roff + done;
            ov.Offset = (DWORD)(at & 0xFFFFFFFFull);
            ov.OffsetHigh = (DWORD)(at >> 32);
            DWORD got = 0;
            if (!ReadFile(h, ctx->base + at, chunk, &got, &ov) || got == 0) {
                InterlockedExchange(&ctx->error, -5);
                break;
            }
            done += (uint64_t)got;
        }
    }
    CloseHandle(h);
    return 0;
}

int32_t whpx_ram_load_raw_sparse(uint64_t ptr, uint64_t size, const char* path) {
    if (!ptr || size == 0 || !path) return -1;
    HANDLE h = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) return -2;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz) || (uint64_t)sz.QuadPart != size) {
        CloseHandle(h);
        return -3;
    }

    uint8_t* base = (uint8_t*)(uintptr_t)ptr;
    const uint64_t split_sz = 16ull * 1024ull * 1024ull;
    uint32_t cap = 256;
    uint32_t count = 0;
    uint64_t total_alloc = 0;
    RamLoadChunk* chunks = (RamLoadChunk*)malloc(sizeof(RamLoadChunk) * cap);
    if (!chunks) { CloseHandle(h); return -7; }

    FILE_ALLOCATED_RANGE_BUFFER query;
    FILE_ALLOCATED_RANGE_BUFFER ranges[256];
    uint64_t cur = 0;
    int fallback = 0;
    while (cur < size) {
        query.FileOffset.QuadPart = (LONGLONG)cur;
        query.Length.QuadPart = (LONGLONG)(size - cur);
        DWORD bytes_ret = 0;
        BOOL ok = DeviceIoControl(h, FSCTL_QUERY_ALLOCATED_RANGES, &query, sizeof(query), ranges, sizeof(ranges), &bytes_ret, NULL);
        DWORD err = ok ? ERROR_SUCCESS : GetLastError();
        if (!ok && err != ERROR_MORE_DATA) { fallback = 1; break; }
        uint32_t rcount = bytes_ret / (uint32_t)sizeof(FILE_ALLOCATED_RANGE_BUFFER);
        if (rcount == 0) break;
        for (uint32_t i = 0; i < rcount; ++i) {
            uint64_t roff = (uint64_t)ranges[i].FileOffset.QuadPart;
            uint64_t rlen = (uint64_t)ranges[i].Length.QuadPart;
            uint64_t sub = 0;
            while (sub < rlen) {
                uint64_t take = (rlen - sub > split_sz) ? split_sz : (rlen - sub);
                if (count == cap) {
                    uint32_t ncap = cap * 2u;
                    RamLoadChunk* nc = (RamLoadChunk*)realloc(chunks, sizeof(RamLoadChunk) * ncap);
                    if (!nc) { free(chunks); CloseHandle(h); return -8; }
                    chunks = nc;
                    cap = ncap;
                }
                chunks[count].off = roff + sub;
                chunks[count].len = take;
                count++;
                total_alloc += take;
                sub += take;
            }
            cur = roff + rlen;
        }
        if (err != ERROR_MORE_DATA) break;
    }

    int32_t rc = 0;
    if (fallback) {
        rc = (ram_read_all(h, base, size) == 0) ? 0 : -6;
        CloseHandle(h);
        free(chunks);
        return rc;
    }
    CloseHandle(h);

    if (count == 0) {
        free(chunks);
        return 0;
    }

    RamLoadCtx ctx;
    ctx.path = path;
    ctx.base = base;
    ctx.size = size;
    ctx.chunks = chunks;
    ctx.count = (LONG)count;
    ctx.next = 0;
    ctx.error = 0;

    if (total_alloc <= split_sz || count <= 1) {
        ram_load_worker(&ctx);
    } else {
        uint32_t nthreads = (count < 4u) ? count : 4u;
        HANDLE th[4] = { NULL, NULL, NULL, NULL };
        for (uint32_t t = 0; t < nthreads; ++t) {
            th[t] = CreateThread(NULL, 0, ram_load_worker, &ctx, 0, NULL);
        }
        for (uint32_t t = 0; t < nthreads; ++t) {
            if (th[t]) {
                WaitForSingleObject(th[t], INFINITE);
                CloseHandle(th[t]);
            }
        }
    }
    rc = (int32_t)ctx.error;
    free(chunks);
    return rc;
}
