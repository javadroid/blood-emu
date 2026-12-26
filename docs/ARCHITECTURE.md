# Architecture: Blood WHPX Hypervisor VMM & Android Emulator

## Overview

`blood-android-emu` is a multi-phase systems engineering project written in **Blood (`0.0.23`)** targeting Windows 11 x86-64:

1. **Track 1 — From-Scratch WHPX Hypervisor VMM (`src/vmm/`, `src/hw/`, `c/whpx_shim.c`)**
   - Directly invokes Windows Hypervisor Platform (`WinHvPlatform.lib`) through a thin, flat `@repr(C)` shim (`c/whpx_shim.c`) with a Win32 watchdog thread for clean cancellation and periodic timer IRQs.
   - Uses Blood `linear` structs (`WhpxPartition`, `HostRam`) to enforce compile-time single-release cleanup.
   - Boots 64-bit x86-64 payloads and Linux/Android `bzImage` (`XLF_KERNEL_64` `startup_64`) kernels directly in long mode without a 16-bit BIOS.
   - Provides 16550A `COM1` UART (`0x3F8..0x3FF`), 8259 PIC, 8254 PIT, CMOS/RTC, IOAPIC stub, checksummed ACPI 1.0 RSDP/RSDT/MADT tables, and a **real PCI Configuration Mechanism #1 (`0xCF8`/`0xCFC`) Host Bridge**.

2. **Track 2 — From-Scratch Android Emulator Layers (`src/img/`, `src/hw/virtio/`, `src/display/`, `src/emu/`)**
   - **System Image Manager & Builder (`src/img/`)**: Auto-discovers Android SDK system images, parses `build.prop` and `VerifiedBootParams.textproto`, indexes Android Sparse Images (`0xED26FF3A`), isolates writes with a 4 KiB CoW overlay, and builds a self-contained Blood guest OS + sparse disk + DEX + APK bundle (`build-image`).
   - **VirtIO-MMIO v2 Stack (`src/hw/virtio/`)**: Split virtqueue transport powering `virtio-blk`, `virtio-input`, `virtio-console`, and `virtio-gpu` (2D scanout).
   - **Display & Input Pipeline (`src/display/`, `c/win_display.c`)**: Pure-Blood `0xAARRGGBB` `Framebuffer`, 5×7 bitmap font, headless `P6` PPM exporter, native Win32 display window (`DisplayWindow` linear handle), and `evdev` touch/key input queue.
   - **Software CPU & Android DEX/APK Runtime (`src/emu/`)**: Deterministic pure-Blood `SwCpu` sharing `hw.IoBus`, plus a from-scratch DEX (`dex\n035\0`..`040\0`) parser, APK ZIP/deflate extractor, Dalvik register interpreter, and interactive Android `Log`/`Canvas` runtime.

3. **Phase 3A — Full Virtual Platform Foundations (`src/hw/pci.blood`, `src/hw/goldfish_pipe.blood`, `src/hw/virtio/net.blood`, `src/hw/virtio/gpu3d.blood`)**
   - **PCI Type 1 Bus (`00:00.0`..`00:06.0`)**: Intel 440FX Host Bridge (`8086:1237`), VirtIO-PCI Block (`1AF4:1001`), Input (`1AF4:1052`), Console (`1AF4:1003`), GPU (`1AF4:1050`, selected by Linux `vgaarb` as boot VGA device), Net (`1AF4:1000`), and Android Ranchu Goldfish Pipe (`1AF4:1110`), with BAR0 size probing.
   - **VirtIO-Net + SLIRP Micro-Responder**: Pure-Blood Ethernet/IPv4/ARP/ICMP stack answering guest ARP and ping requests for gateway `10.0.2.2` with valid RFC 1071 checksums.
   - **Goldfish Pipe v2 (`0xD000_5000`)**: Multiplexes `pipe:qemud:boot-properties`, `pipe:qemud:adb` (`host:version` handshake), and `pipe:opengles`/`pipe:gfxstream` stubs.
   - **VirtIO-GPU 3D Software Rasterizer**: 3D context management, Z-buffer occlusion, and Gouraud-shaded triangle rasterization (`G3D_CLEAR`, `G3D_DRAW_TRI`, `G3D_PRESENT`).

## Guest Physical Memory Map

| GPA / Port Range | Purpose |
| :--- | :--- |
| `0x0000_0500 .. 0x0000_051F` | 64-bit GDT (null, CS `0x08`, DS `0x10`) |
| `0x0000_7000 .. 0x0000_7FFF` | Linux `boot_params` zero page + E820 table |
| `0x0000_9000 .. 0x0000_EFFF` | 4-level identity page tables (0–4 GiB, 2 MiB huge pages) |
| `0x0002_0000 .. 0x0002_0FFF` | Kernel command line string |
| `0x000E_0000 .. 0x000E_02FF` | Minimal ACPI 1.0 RSDP / RSDT / MADT (LAPIC + IOAPIC) |
| `0x0100_0000 ..` | `kernel-ranchu` protected/64-bit payload (`startup_64` at `+0x200`) |
| `0x0800_0000 ..` | `ramdisk.img` (initramfs) |
| `0xCF8 .. 0xCFF` | PCI Type 1 Configuration Mechanism #1 (`00:00.0`..`00:06.0`) |
| `0xD000_0000 .. 0xD000_5FFF` | Slots 0–5: `virtio-blk`, `input`, `console`, `gpu`, `net`, `goldfish_pipe` |
| `0xFEC0_0000 .. 0xFEC0_0FFF` | IOAPIC MMIO |
| `0xFEE0_0000 .. 0xFEE0_0FFF` | Local APIC (WHPX `LocalApicEmulation`) |

## Build & Run Commands

```powershell
blood test
blood check
blood build emu.main -o target\blood-android-emu.exe

.\target\blood-android-emu.exe probe
.\target\blood-android-emu.exe vmm-selftest
.\target\blood-android-emu.exe sw-selftest
.\target\blood-android-emu.exe phase3-selftest
.\target\blood-android-emu.exe build-image --out-dir target\blood-image
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin
.\target\blood-android-emu.exe boot-kernel --image-dir "%ANDROID_HOME%\system-images\android-34\google_apis\x86_64" --ram-mb 512 --timeout-ms 8000
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window
```

## Remaining Phase 3 Roadmap (Phase 3B+)

1. Wire full **VirtIO-PCI transport** (modern PCI capability structures + MSI-X/INTx) so Linux attaches block/net/gpu/input drivers directly to the enumerated `00:01.0`..`00:06.0` PCI devices.
2. Expand **`virtio-net` SLIRP** to full TCP/UDP/DNS host socket forwarding.
3. Upgrade **`virtio-gpu 3D`** to translate real guest GLES/Vulkan (`gfxstream` / VirGL) command streams onto host D3D12/Vulkan.
4. Integrate dynamic `super` partition + AVB mounting and test with an official `google_apis_playstore` system image.
