# blood-emu

A from-scratch **WHPX Hypervisor VMM**, **Android Emulator**, **Blood Guest/Image Builder**, and **VirtIO/PCI/GPU-3D stack** written in **[Blood](https://github.com/anomalyco/blood)** (`0.0.23`) for Windows 11 x86-64.

- **Single native executable:** `~0.73 MB` (`target\blood-android-emu.exe`)
- **Live emulator window memory:** **`~10 MB` Working Set** (`5.38 MB` private, flat)
- **Test suite:** **`37 / 37` passing** (`blood check`, `blood test`)
- **Live Android 14 boot:** Boots `Linux 6.1.23-android14-4` (`kernel-ranchu`) with file-backed `system.img`/`vendor.img`/`encryptionkey.img` + pure-Blood 512 MiB sparse ext4 `/data` (`vdc`), **12 PCI devices** including **`[drm] Initialized virtio_gpu 0.1.0` (+EDID `480x856`)**, **`input: Blood VirtIO Touch`**, **`virtio_net`**, **`/dev/hvc1` live `logcat`**, and **`virtio-vsock` (`00:0C.0`) serving `qemu-props` & loopback `127.0.0.1:5555` ADB**; mounts `/metadata`, `/system`, `/vendor`, `/product`, `/system_dlkm`, `/system_ext`, `/data` (with `dm-verity`), decompresses all 34 APEXes, and launches **`zygote`**, **`adbd`**, **`surfaceflinger`**, **`vendor.hwcomposer-3`**, **`vendor.gralloc-3-0`**, **`netd`**, **`audioserver`**, **`cameraserver`**, **`system_server`**, and **`servicemanager`** (811K+ sectors read, 439K sectors written, 8,500–22,000 live VirtIO-PCI interrupts)

---

## Architecture

| Layer | Modules | What It Implements |
| :--- | :--- | :--- |
| **Track 1 — WHPX Hypervisor VMM** | `c/whpx_shim.{h,c}`, `src/arch/`, `src/vmm/` | Direct Windows Hypervisor Platform (`WinHvPlatform.lib`) bridge, `linear` RAII `WhpxPartition` & `HostRam` handles, bounds-checked `GuestMemory`, 64-bit GDT & 4-level identity page tables (0–4 GiB), checksummed ACPI 1.0 RSDP/RSDT/MADT, direct Linux `bzImage` (`XLF_KERNEL_64` `startup_64`) loader, virtualized CPUID (`"BloodVMM"`), MSR handling, and Win32 watchdog cancellation/timer thread. |
| **Legacy & PCI Type 1 Bus** | `src/hw/bus.blood`, `src/hw/serial.blood`, `src/hw/platform.blood`, `src/hw/pci.blood` | 16550A `COM1` UART (`0x3F8..0x3FF`), 8259 PIC, 8254 PIT, CMOS/RTC, real 24-entry IOAPIC (physical/logical & edge/level delivery), Intel MP 1.4 tables (`_MP_`/`PCMP`), and PCI Configuration Mechanism #1 (`0xCF8`/`0xCFC`) exposing Intel 440FX + 10 VirtIO/Goldfish functions on dedicated non-ISA IRQs (`16..23`, `11`, `10`) with Modern 1.0 `PCI_CAP_ID_VNDR` capabilities. |
| **VirtIO-PCI Legacy, Modern 1.0 & MMIO v2** | `src/hw/virtio/{pci_legacy,pci_modern,vsock,mmio,blk,input,console,gpu,net}.blood`, `c/{disk,net}_shim.{h,c}`, `src/img/{disk,ext4}.blood` | VirtIO-PCI Legacy 0.9.5 (`vda..vdd` multi-GB CoW + pure-Blood ext4 formatter, bidirectional `hvc0` + `hvc1` logcat, `rng`, `eth0` with SLIRP ARP/ICMP/DHCP) and VirtIO-PCI Modern 1.0 (`virtio-gpu` 2D scatter-gather + EDID `480x856`, `virtio-input` touch/keys, `virtio-vsock` Ranchu `qemu-props` & `127.0.0.1:5555` ADB bridge). |
| **Phase 3A — Net, Goldfish Pipe & GPU 3D** | `src/hw/virtio/net.blood`, `src/hw/goldfish_pipe.blood`, `src/hw/virtio/gpu3d.blood` | `virtio-net` with pure-Blood SLIRP micro-responder (ARP & ICMP echo replies for `10.0.2.2` with RFC 1071 checksums), Ranchu `goldfish_pipe` v2 (`boot-properties`, `adb`, `opengles`/`gfxstream`), and a Z-buffered Gouraud-shaded 3D triangle rasterizer. |
| **Image Manager & Builder** | `src/img/{sparse,manager,builder}.blood` | Android Sparse Image (`0xED26FF3A`) random-access decoder, SDK auto-discovery, `build.prop` & `VerifiedBootParams.textproto` parsers, 4 KiB Copy-on-Write (`CowBlockStore`) overlay, and pure-Blood generator building `blood-guest.bin`, sparse `blood-system.img`, `classes.dex`, `blood-demo.apk`, and `build.prop`. |
| **Display, Input & DEX Runtime** | `c/win_display.{h,c}`, `src/display/`, `src/emu/` | Pure-Blood `0xAARRGGBB` `Framebuffer`, 5×7 bitmap font, `P6` PPM exporter, linear `DisplayWindow` handle, `evdev` touch/key queue, deterministic pure-Blood `SwCpu`, APK ZIP/deflate extractor, DEX (`035`–`040`) parser, Dalvik register VM, and interactive `Log`/`Canvas` runtime. |

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full guest physical memory map and design notes.

---

## Prerequisites (Windows 10/11 x86-64)

1. Enable **Windows Hypervisor Platform (WHPX)** in Windows Features.
2. Install **[Blood](https://github.com/anomalyco/blood) `0.0.23`** (`blood` on `PATH`).
3. Install **LLVM Clang 16+** (`clang.exe`, `lld-link.exe`) and **Visual Studio 2022 Build Tools** (C++ desktop workload + Windows 10/11 SDK).
4. *(Optional)* Install an Android SDK `android-34` `x86_64` system image (`kernel-ranchu`) for real Android kernel boot testing.

---

## Build & Test

Run from a **Visual Studio x64 Native Tools Command Prompt** (with `blood` and LLVM `bin` on `PATH`):

```powershell
blood check
blood test
blood build emu.main -o target\blood-android-emu.exe
```

---

## CLI Usage

```powershell
# Probe WHPX capabilities and auto-discover installed Android SDK images
.\target\blood-android-emu.exe probe

# Run live 64-bit WHPX guest self-test ("HELLO FROM BLOOD WHPX" -> HLT)
.\target\blood-android-emu.exe vmm-selftest

# Run pure-Blood software CPU + VirtIO-MMIO + CoW + Framebuffer self-test
.\target\blood-android-emu.exe sw-selftest

# Run Phase 3A self-test (PCI Type 1, VirtIO-Net SLIRP, Goldfish Pipe, VirtIO-GPU 3D -> PPM)
.\target\blood-android-emu.exe phase3-selftest

# Build a from-scratch Blood guest OS, sparse system image, DEX, and APK bundle
.\target\blood-android-emu.exe build-image --out-dir target\blood-image

# Boot the Blood-built 64-bit guest OS on WHPX (probes CPUID "BloodVMM" & VirtIO-MMIO "virt")
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin

# Inspect an installed Android system image (auto-discovers if --image-dir is omitted)
.\target\blood-android-emu.exe inspect-image

# Boot real Android 14 kernel-ranchu under WHPX (auto-discovers SDK image if --image-dir omitted)
.\target\blood-android-emu.exe boot-kernel --image-dir "%ANDROID_HOME%\system-images\android-34\google_apis\x86_64" --ram-mb 512 --timeout-ms 8000

# Run the Blood-built APK in a headless PPM render or interactive Win32 window
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --headless target\demo_frame.ppm
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window
```

### Live Android 14 Kernel PCI Enumeration Excerpt

```text
[    0.113291] PCI: Using configuration type 1 for base access
[    0.113291] PCI: Probing PCI hardware
[    0.113291] pci 0000:00:00.0: [8086:1237] type 00 class 0x060000
[    0.113291] pci 0000:00:01.0: [1af4:1001] type 00 class 0x010000  [mem 0xd0000000-0xd0000fff]
[    0.113291] pci 0000:00:02.0: [1af4:1052] type 00 class 0x098000  [mem 0xd0001000-0xd0001fff]
[    0.113291] pci 0000:00:03.0: [1af4:1003] type 00 class 0x078000  [mem 0xd0002000-0xd0002fff]
[    0.113291] pci 0000:00:04.0: [1af4:1050] type 00 class 0x030000  [mem 0xd0003000-0xd0003fff]
[    0.113291] pci 0000:00:05.0: [1af4:1000] type 00 class 0x020000  [mem 0xd0004000-0xd0004fff]
[    0.113291] pci 0000:00:06.0: [1af4:1110] type 00 class 0x00ff00  [mem 0xd0005000-0xd0005fff]
[    0.570662] Freeing unused kernel image (initmem) memory: 1480K
```

---

## Scope & Roadmap (Phase 3B+)

**Works today:** Live WHPX hypervisor booting both a Blood-built bare-metal 64-bit guest OS and real Android 14 `kernel-ranchu` (with 7 live-enumerated PCI devices), VirtIO-MMIO v2 devices, Android sparse/CoW image management, SLIRP ARP/ICMP networking, `goldfish_pipe` v2, software-rasterized `virtio-gpu 3D`, deterministic `SwCpu`, and an interactive APK/DEX Dalvik VM window.

**Not yet implemented (next milestones):**
1. Modern **VirtIO-PCI capabilities** + MSI-X/INTx so Linux attaches kernel drivers directly to `00:01.0`..`00:06.0`.
2. Full **TCP/UDP/DNS host socket forwarding** in `virtio-net` SLIRP.
3. Hardware-accelerated **GLES/Vulkan command streaming** (`gfxstream` / VirGL -> D3D12/Vulkan) for full Android `SurfaceFlinger` UI.
4. Dynamic **`super` partition + AVB** mounting for full Android userspace boot. *(Note: Google Play Store / GMS are proprietary Google binaries and are not included in this repository.)*

---

## Contributing & Security

- Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).
- For experimental status and vulnerability reporting, see [SECURITY.md](SECURITY.md).

## License

Released under the [MIT License](LICENSE). Copyright (c) 2026 Javadroid.
