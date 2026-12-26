# blood-android-emu

From-scratch **WHPX Hypervisor VMM**, **Android Emulator**, **Blood Guest/Image Builder**, and **Phase 3A PCI/Net/Goldfish-Pipe/GPU-3D stack** written in [Blood](https://github.com/anomalyco/blood) (`0.0.23`) for Windows 11 x86-64.

Single native binary size: **`598,016` bytes (`0.57 MB`)**.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the memory map, subsystem architecture, and Phase 3B+ roadmap.

## Quick Start

```powershell
.\target\blood-android-emu.exe probe
.\target\blood-android-emu.exe vmm-selftest
.\target\blood-android-emu.exe sw-selftest
.\target\blood-android-emu.exe phase3-selftest
.\target\blood-android-emu.exe build-image --out-dir target\blood-image
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin
.\target\blood-android-emu.exe boot-kernel --image-dir "E:\Android\system-images\android-34\google_apis\x86_64" --ram-mb 512 --timeout-ms 8000
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window
```
