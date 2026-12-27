# blood-emu

A from-scratch **WHPX Hypervisor VMM**, **Android 14 Emulator**, **Hardware WGL OpenGL ES 3.0 GPU Bridge**, **Blood Guest/Image Builder**, and **VirtIO/PCI stack** written in **[Blood](https://github.com/anomalyco/blood)** (`0.0.23`) for Windows 11 x86-64.

- **Single native executable:** **`~1.24 MB`** (`target\blood-android-emu.exe`, `1,297,408` bytes)
- **Test suite:** **`53 / 53` passing** (`blood check`, `blood test`, including `@budget(max_heap_allocs: 0)` GLES hot-path test, 4-vCPU SMP ACPI/MP table tests, `virtio-vsock` credit flow-control test, and device snapshot round-trip tests) + `gl-selftest` (`hw_wgl_es3`)
- **Live Android 14 boot:** Boots `Linux 6.1.23-android14-4` (`kernel-ranchu`) all the way to **`sys.boot_completed=1`** and **Pixel Launcher** with **4-vCPU SMP** (`nproc=4`, CPUs `0-3`), **hardware WGL OpenGL ES 3.0** (with automatic CPU software fallback), **direct WGL `SwapBuffers` presentation** (zero `glReadPixels` stalls), **persistent 2 GiB NTFS-sparse ext4 `/data`**, **live flow-controlled `virtio-vsock` ADB (`127.0.0.1:5555`)**, and **full WHPX VM snapshots** — capable of installing and running real x86_64 APKs including Flutter/Impeller OpenGLES apps.

---

## Performance Benchmarks (Android 14, `--ram-mb 2048 --window`)

| Stage | vCPUs | Time to `sys.boot_completed=1` / Live ADB | Host CPU | Working Set | Direct WGL Posts |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Phase 4C** (baseline) | 1 | ~124–195 s | — | ~2,627 MB | 0% (`glReadPixels`) |
| **Phase 5A** (zero-alloc GLES + direct WGL + persistent `/data` + quiet boot) | 1 | **51.2 s** | 11.1 s | 1,999 MB | 2,144 / 2,144 (100%) |
| **Phase 5B** (4-vCPU SMP, single `bus_mx`) | 4 (`0-3`) | 105.0 s | 44.8 s | 2,324 MB | 1,906 / 1,906 (100%) |
| **Phase 5C** (4-vCPU SMP + split `bus_mx`/`blk_mx`/`gfx_mx` locks) | 4 (`0-3`) | **42.8 s** (2.45× faster than 5B) | 45.5 s | 2,385 MB | 1,568 / 1,568 (100%) |
| **Phase 5C Snapshot Resume** (`--snapshot-load`) | 4 (`0-3`) | **32.0 s** (`2.2 s` host CPU, 0 s Android boot) | **2.2 s** | 2,793 MB | 100 / 100 (100%) |

- Phase 5A cut **IO VM exits by 12.4×** (`548,213` → `44,160`) and eliminated per-opcode `64 KiB` GLES heap churn and per-frame `glReadPixels` + GDI blits.
- Phase 5C split the global SMP device lock into independent `bus_mx`, leaf `blk_mx`, and leaf `gfx_mx` mutexes (canonical lock order `bus_mx -> gfx_mx`), cutting 4-vCPU warm boot from `105.0 s` down to **`42.8 s`**.
- Full 4-vCPU VM snapshots save/restore vCPU registers (`GPRs`, `CRs`, `DRs`, `XCR0`, segments, MSRs, `XSAVE`, LAPIC `InterruptControllerState2`), sparse guest RAM, full device state, sparse `/data` + `/metadata`, and a replayed GLES state journal.

---

## Architecture

| Layer | Modules | What It Implements |
| :--- | :--- | :--- |
| **Track 1 — WHPX 4-vCPU SMP VMM & VM Snapshots** | `c/whpx_shim.{h,c}`, `src/arch/`, `src/vmm/{whpx_ffi,boot,mem,machine,snapshot}.blood` | Direct Windows Hypervisor Platform (`WinHvPlatform.lib`) bridge, `linear` RAII `WhpxPartition` & `HostRam` handles, bounds-checked `GuestMemory`, 4-level identity page tables (0–4 GiB), SMP ACPI 1.0 `RSDP`/`RSDT`/`MADT`/`FADT`/`DSDT` (`GFSH0003`) & MP 1.4 tables (`0..N` LAPICs, non-colliding IOAPIC ID `8`), direct Linux `bzImage` (`startup_64`) loader, CPUID `0x01`/`0x0B`/`0x15`/`0x40000000`, `std.tasks.PoolTasks` + `scope`/`fork` + `Atomic<bool>` SMP orchestration, and full vCPU + 4 MiB-buffered sparse RAM + `BLDDEV01`/`BLDSNAP1` snapshots. |
| **Split-Lock Bus & Legacy/PCI Type 1** | `src/hw/{bus,serial,platform,pci}.blood` | Three independent inline `std.sync.Mutex` domains during SMP: `bus_mx` (IOAPIC, UART 16550A `COM1`, PIC/PIT/CMOS, PCI Type 1, `hvc0`/`hvc1`, `rng`, `eth0`, `virtio-gpu`/`input`/`vsock`, `goldfish_address_space`), leaf `blk_mx` (`vda..vdd`), and leaf `gfx_mx` (`goldfish_pipe` v2, `GoldfishGlesHost`, `Framebuffer`). |
| **VirtIO-PCI Legacy, Modern 1.0 & Persistent Sparse Disk** | `src/hw/virtio/{pci_legacy,pci_modern,vsock,mmio,blk,input,console,gpu,net}.blood`, `c/{disk,net}_shim.{h,c}`, `src/img/{disk,ext4}.blood` | VirtIO-PCI Legacy 0.9.5 (`vda..vdd` write-through NTFS `FSCTL_SET_SPARSE` persistent ext4 `/data` & `/metadata` + positioned `OVERLAPPED` I/O + `disk_copy_sparse`, `hvc0`/`hvc1`, `rng`, `eth0` SLIRP ARP/ICMP/DHCP) and Modern 1.0 (`virtio-gpu` 2D + EDID `480x856`, `virtio-input` touch/keys, flow-controlled `virtio-vsock` serving `qemu-props` & `127.0.0.1:5555` ADB with `VSOCK_OP_CREDIT_UPDATE`). |
| **Hardware WGL ES 3.0 GPU Bridge, Direct Present & GL Journal** | `c/gl_shim.{h,c}`, `src/hw/{goldfish_pipe,address_space}.blood`, `src/hw/gfx/{gl_ffi,opengles}.blood` | Native Windows WGL OpenGL ES 3.0 offscreen renderer (~150 GLESv2/v3 + `renderControl` opcodes, `ColorBuffer` refcounting, `OP_RC_READ_COLOR_BUFFER`, `validate_draw_state`, automatic CPU software fallback), zero-alloc `rx_pos` stream cursor & reused `64 KiB` reply buffer, `CS_OWNDC` cross-thread WGL safety, direct `glBlitFramebuffer` + `SwapBuffers` presentation (`wglSwapIntervalEXT(0)`), and append-only GL state command journaling for snapshot restore. |
| **Image Manager & Builder** | `src/img/{sparse,manager,builder}.blood` | Android Sparse Image (`0xED26FF3A`) random-access decoder, SDK auto-discovery, `build.prop` & `VerifiedBootParams.textproto` parsers, 4 KiB CoW overlay, pure-Blood 2 GiB ext4 formatter, and generator for `blood-guest.bin`, sparse `blood-system.img`, `classes.dex`, `blood-demo.apk`, and `build.prop`. |
| **Display, Input & Standalone DEX Runtime** | `c/win_display.{h,c}`, `src/display/`, `src/emu/` | Pure-Blood `0xAARRGGBB` `Framebuffer`, 5×7 bitmap font, `P6` PPM exporter, linear `DisplayWindow` handle, `evdev` touch/key queue, deterministic pure-Blood `SwCpu`, APK ZIP/deflate extractor, DEX (`035`–`040`) parser, Dalvik register VM, and interactive `Log`/`Canvas` window. |

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the guest physical memory map and design notes.

---

## Prerequisites (Windows 10/11 x86-64)

1. Enable **Windows Hypervisor Platform (WHPX)** in Windows Features.
2. Install **[Blood](https://github.com/anomalyco/blood) `0.0.23`** (`blood` on `PATH`).
3. Install **LLVM Clang 16+** (`clang.exe`, `lld-link.exe`) and **Visual Studio 2022 Build Tools** (C++ desktop workload + Windows 10/11 SDK).
4. *(Optional)* Install an Android SDK `android-34` `x86_64` system image (`kernel-ranchu`) for real Android 14 boot testing.

---

## Build & Test

Run from a **Visual Studio x64 Native Tools Command Prompt** (with `blood` and LLVM `bin` on `PATH`):

```powershell
blood check
blood test
blood build -o target\blood-android-emu.exe
.\target\blood-android-emu.exe gl-selftest
```

*(Optional: set `BLOOD_CPU=native` when building exclusively for the current host CPU.)*

---

## CLI Usage

```powershell
# Probe WHPX capabilities and auto-discover installed Android SDK images
.\target\blood-android-emu.exe probe

# Self-tests
.\target\blood-android-emu.exe vmm-selftest      # Live 64-bit WHPX guest ("HELLO FROM BLOOD WHPX" -> HLT)
.\target\blood-android-emu.exe sw-selftest       # Pure-Blood SwCpu + VirtIO-MMIO + CoW + Framebuffer
.\target\blood-android-emu.exe phase3-selftest   # PCI Type 1, VirtIO-Net SLIRP, Goldfish Pipe, GPU 3D
.\target\blood-android-emu.exe gl-selftest       # Native WGL ES 3.0 / CPU fallback self-test

# Build and boot a from-scratch Blood guest OS & APK bundle
.\target\blood-android-emu.exe build-image --out-dir target\blood-image
.\target\blood-android-emu.exe boot-guest --guest target\blood-image\blood-guest.bin
.\target\blood-android-emu.exe run-emu --apk target\blood-image\blood-demo.apk --window

# Inspect an installed Android system image
.\target\blood-android-emu.exe inspect-image

# Boot real Android 14 with 4-vCPU SMP, direct WGL window, persistent /data, and save a snapshot on exit
.\target\blood-android-emu.exe boot-kernel `
  --image-dir "%ANDROID_HOME%\system-images\android-34\google_apis\x86_64" `
  --ram-mb 2048 --cpus 4 --timeout-ms 0 --window `
  --snapshot-save target\snapshots\launcher

# Resume instantly from a saved VM snapshot (pass --no-persist to skip copying userdata-2g.img)
.\target\blood-android-emu.exe boot-kernel `
  --image-dir "%ANDROID_HOME%\system-images\android-34\google_apis\x86_64" `
  --timeout-ms 0 --window `
  --snapshot-load target\snapshots\launcher
```

Useful flags for `boot-kernel`:
- `--ram-mb <N>` — Guest RAM in MiB (up to `3072` MiB before the `0xD0000000` PCI MMIO hole; `2048` recommended for Android 14).
- `--cpus <N>` — Number of vCPUs (`1`–`8`, default `4`, clamped to host `Tasks.width() + 1`).
- `--timeout-ms <N>` — Run duration in ms (`0` = unlimited interactive mode).
- `--window` / `--dump-fb <out.ppm>` — Show interactive Win32 window (direct WGL presentation) or dump final framebuffer.
- `--state-dir <dir>` / `--no-persist` — Persist sparse `userdata-2g.img` & `metadata.img` across boots (default `target\state`), or run volatile.
- `--snapshot-save <dir>` / `--snapshot-load <dir>` — Save on clean exit (`window_closed` / `timeout` / `max_exits`) or restore a full VM snapshot.
- `--verbose` — Restore verbose guest serial (`loglevel=7`, `earlyprintk`) and `logcat *:W` (quiet by default for ~12× fewer IO VM exits).
- `--adb-port <port>` — Host loopback TCP port bridged to guest `virtio-vsock` ADB (default `5555`).

### Connecting ADB & Installing APKs

```powershell
adb connect 127.0.0.1:5555
adb -s 127.0.0.1:5555 shell getprop sys.boot_completed
adb -s 127.0.0.1:5555 shell nproc
adb -s 127.0.0.1:5555 install -r path\to\app-debug.apk
adb -s 127.0.0.1:5555 exec-out screencap -p > screen.png
```

---

## Scope & Next Milestones

**Works today:** From-scratch 4-vCPU SMP WHPX hypervisor with split `bus`/`blk`/`gfx` locks, full Android 14 userspace boot to Pixel Launcher, hardware WGL ES 3.0 + direct `SwapBuffers` presentation (with automatic CPU fallback), persistent 2 GiB NTFS-sparse ext4 `/data`, live flow-controlled `virtio-vsock` ADB (capable of installing and running large `x86_64` Flutter/Impeller APKs), and full WHPX VM snapshots with GL state journaling. *(Proprietary Google Play Store / GMS binaries are not included in this repository.)*

**Planned improvements:**
1. **Memory-mapped (`MapViewOfFile`) snapshot RAM + GL journal compaction** — target ~1–3 s snapshot resume (avoiding the 1.86 GB RAM file copy and 226 MB GL journal replay).
2. **Shadow GL state validation in `c/gl_shim.c`** — eliminate per-draw `glGetIntegerv` / `glGetVertexAttribiv` driver round-trips for higher FPS.
3. **Dedicated GL worker thread & async VirtIO-blk I/O** — eliminate cross-thread `wglMakeCurrent(NULL, NULL)` handoffs and synchronous host disk waits.
4. **Full `virtio-net` TCP/UDP/DNS host forwarding** and **Vulkan `gfxstream`** support.
5. Remaining GLESv3 edge opcodes (e.g. `2307`) and audio/camera devices.

---

## Contributing & Security

- Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).
- For experimental status and vulnerability reporting, see [SECURITY.md](SECURITY.md).

## License

Released under the [MIT License](LICENSE). Copyright (c) 2026 Javadroid.
