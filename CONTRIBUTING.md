# Contributing to blood-emu

Thanks for your interest in contributing to **blood-emu**!

## Prerequisites (Windows 10/11 x86-64)

- **Windows Hypervisor Platform (WHPX)** enabled (Windows Features -> *Windows Hypervisor Platform*)
- **[Blood](https://github.com/anomalyco/blood) `0.0.23`** on `PATH`
- **LLVM Clang 16+** and `lld-link.exe`
- **Visual Studio 2022 Build Tools** (C++ desktop workload) with a Windows 10/11 SDK providing `WinHvPlatform.h` and `WinHvPlatform.lib`
- *(Optional)* Android SDK `android-34` `x86_64` system image (`kernel-ranchu`) for live Android kernel boot testing

## Building & Testing

Open a **Visual Studio x64 Native Tools Command Prompt** (or invoke `vcvars64.bat`) with `blood` and LLVM `bin` on `PATH`:

```powershell
# Type & ownership check
blood check

# Run unit tests (24 tests covering VMM, boot, UART, PCI, VirtIO, sparse/CoW, SwCpu, DEX)
blood test

# Lint check
blood lint

# Build the native Windows executable
blood build emu.main -o target\blood-android-emu.exe
```

## Pull Request Checklist

- Keep pure emulator/VMM logic in Blood (`src/`) and keep C FFI shims (`c/`) minimal and ABI-safe.
- Follow Blood `0.0.23` conventions (explicit `pub`/`priv` visibility, `linear` handles for OS/WHPX resources, no `/* */` block comments, bounds-checked memory access).
- Add or update sibling `*_tests.blood` tests for any new hardware device, loader, or opcode.
- Verify `blood check`, `blood test`, and `blood build emu.main` succeed cleanly before opening a PR.
- Do not commit Android SDK images, proprietary binaries, or machine-specific paths.
