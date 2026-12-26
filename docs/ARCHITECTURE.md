# Architecture: Blood WHPX Hypervisor VMM & Android Emulator

## Overview

`blood-android-emu` is a two-track systems engineering project written in **Blood (`0.0.23`)** targeting Windows 11 x86-64:

1. **Track 1 — From-Scratch WHPX Hypervisor VMM (`src/vmm/`, `src/hw/`, `c/whpx_shim.c`)**
   - Directly invokes Windows Hypervisor Platform (`WinHvPlatform.lib`) through a thin, flat `@repr(C)` shim (`c/whpx_shim.c`).
   - Uses Blood `linear` structs (`WhpxPartition`, `HostRam`) to enforce compile-time single-release cleanup.
   - Boots 64-bit x86-64 payloads and Linux/Android `bzImage` (`XLF_KERNEL_64` `startup_64`) kernels directly in long mode without a 16-bit BIOS.
   - Provides 16550A `COM1` UART (`0x3F8..0x3FF`), 8259 PIC, 8254 PIT (with port `0x61` calibration toggle), CMOS/RTC, PCI config stub, IOAPIC stub, and checksummed ACPI 1.0 RSDP/RSDT/MADT tables.

2. **Track 2 — From-Scratch Android Emulator Layers (`src/img/`, `src/hw/virtio/`, `src/display/`, `src/emu/`)**
   - **System Image Manager (`src/img/`)**: Auto-discovers Android SDK system images, parses `build.prop` and `VerifiedBootParams.textproto`, indexes Android Sparse Images (`0xED26FF3A`) without full expansion, and isolates writes with a 4 KiB Copy-on-Write (`CowBlockStore`) overlay.
   - **VirtIO-MMIO v2 Stack (`src/hw/virtio/`)**: Spec-compliant VirtIO-MMIO v2 transport and split virtqueue ring engine powering `virtio-blk`, `virtio-input`, `virtio-console`, and `virtio-gpu` (2D scanout).
   - **Display & Input Pipeline (`src/display/`, `c/win_display.c`)**: Pure-Blood `0xAARRGGBB` `Framebuffer` (zero-conversion top-down 32-bit Win32 DIB), 5×7 bitmap font, headless `P6` PPM exporter, native Win32 display window (`DisplayWindow` linear handle), and `evdev` touch/key input queue.
   - **Software CPU & Android DEX/APK Runtime (`src/emu/`)**: Deterministic pure-Blood `SwCpu` sharing `hw.IoBus` for hardware-independent tests, plus a from-scratch DEX (`dex\n035\0`..`040\0`) parser, APK ZIP/deflate extractor, Dalvik register interpreter, and Android framework hooks (`Log`, `Canvas`, `Build`).

## Guest Physical Memory Map (Track 1 x86-64)

| GPA Range | Purpose |
| :--- | :--- |
| `0x0000_0500 .. 0x0000_051F` | 64-bit GDT (null, CS `0x08`, DS `0x10`) |
| `0x0000_7000 .. 0x0000_7FFF` | Linux `boot_params` zero page + E820 table |
| `0x0000_9000 .. 0x0000_EFFF` | 4-level identity page tables (0–4 GiB, 2 MiB huge pages) |
| `0x0002_0000 .. 0x0002_0FFF` | Kernel command line string |
| `0x000E_0000 .. 0x000E_02FF` | Minimal ACPI 1.0 RSDP / RSDT / MADT (LAPIC + IOAPIC) |
| `0x0100_0000 ..` | `kernel-ranchu` protected/64-bit payload (`startup_64` at `+0x200`) |
| `0x0800_0000 ..` | `ramdisk.img` (initramfs) |
| `0xD000_0000 .. 0xD000_3FFF` | VirtIO-MMIO v2 slots (`blk`, `input`, `console`, `gpu`) |
| `0xFEC0_0000 .. 0xFEC0_0FFF` | IOAPIC MMIO |
| `0xFEE0_0000 .. 0xFEE0_0FFF` | Local APIC (WHPX `LocalApicEmulation`) |

## Build & Run Commands

```powershell
# Run unit tests
blood test

# Type/ownership check & lint
blood check
blood lint

# Build native Windows executable (inside VS x64 Native Tools / vcvars64 environment)
blood build emu.main -o target\blood-android-emu.exe

# Run subcommands
.\target\blood-android-emu.exe probe
.\target\blood-android-emu.exe vmm-selftest
.\target\blood-android-emu.exe sw-selftest
.\target\blood-android-emu.exe build-image --out-dir target\blood-image
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin
.\target\blood-android-emu.exe inspect-image
.\target\blood-android-emu.exe boot-kernel --ram-mb 512 --timeout-ms 8000 --cmdline "kfence.sample_interval=0 acpi=off"
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --headless target\demo_frame.ppm
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window
```

## Phase 3 Roadmap (Full Android 14 GUI & Google Play Store)

Booting full Android 14 userspace (`SurfaceFlinger`, Launcher, Google Play Store) requires:
1. Full **3D GPU command virtualization** (`VirtIO-GPU 3D` / `gfxstream` translating OpenGL ES 3.2 + Vulkan to host D3D12/Vulkan).
2. **VirtIO-net** + user-mode TCP/IP stack (SLIRP) for Play Store connectivity.
3. Complete **goldfish_pipe / qemud / AVB dynamic `super` partition** mounting and SMP multi-vCPU scheduling.
4. A **`google_apis_playstore`** system image (Play Store/GMS are proprietary Google binaries).
