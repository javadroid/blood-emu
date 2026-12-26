# Security Policy

## Experimental / Research Status

`blood-emu` is an **experimental systems engineering project** built on **[Blood](https://github.com/anomalyco/blood) `0.0.23` (pre-alpha)** and Windows Hypervisor Platform (`WHPX`). It is intended for research, learning, and local development — **not for isolating untrusted production workloads**.

## Reporting a Vulnerability

If you discover a security vulnerability (such as a guest-to-host memory safety bug, WHPX shim issue, sparse image/DEX/APK parser overflow, or unintended host path access):

1. Please avoid posting exploit details publicly before a fix is available.
2. Report it privately using **GitHub Security Advisories** on this repository (or open an issue without exploit details asking for a private contact channel).
3. Include the affected file/module, commit SHA, reproduction steps, and expected vs. actual behavior.
