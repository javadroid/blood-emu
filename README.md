# blood-android-emu

From-scratch **WHPX Hypervisor VMM**, **Android Emulator**, and **Blood Guest/Image Builder** written in [Blood](https://github.com/anomalyco/blood) (`0.0.23`) for Windows 11 x86-64.

Single native binary size: **~553 KB (`0.54 MB`)**.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the memory map, subsystem architecture, and Phase 3 roadmap (3D GPU + Play Store).

## Quick Start

```powershell
# Host & SDK probe
.\target\blood-android-emu.exe probe

# Live WHPX 64-bit hypervisor self-test
.\target\blood-android-emu.exe vmm-selftest

# Pure-Blood software CPU + VirtIO-MMIO + CoW + Framebuffer self-test
.\target\blood-android-emu.exe sw-selftest

# Build a from-scratch Blood guest OS, Android Sparse disk, DEX, and APK bundle
.\target\blood-android-emu.exe build-image --out-dir target\blood-image

# Boot the Blood-built 64-bit guest OS on WHPX (verifies CPUID "BloodVMM" & VirtIO-MMIO "virt")
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin

# Boot real Android 14 (6.1.23-android14-4) kernel-ranchu in WHPX
.\target\blood-android-emu.exe boot-kernel --ram-mb 512 --timeout-ms 8000 --cmdline "kfence.sample_interval=0 acpi=off"

# Launch interactive emulator window running the Blood-built APK
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window
```
