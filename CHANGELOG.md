# Changelog

## 1.2.0

First packaged CacheScope v1 release. Portable downloads include the benchmarking CLI and report comparer for Windows, Linux, and macOS. Windows x64 and Linux x64 also include the desktop interface.

- Runs use a common, aligned working-set axis for dependent latency and the three streaming kernels. Reports identify the CPU that supplied cache geometry when the OS exposes per-CPU metadata.
- Coherence tests capture CPU eligibility before pinning, record actual affinity results, and use aligned private counters. The TLB sweep rotates node offsets within base pages to reduce incidental cache conflicts.
- Inputs are validated before measurement. Ctrl+C and desktop cancellation preserve completed results. Reports include the software version and observed sample spread.
- The desktop app exports HTML, CSV, JSON, and Markdown to a user-writable directory and has shortcuts to open the reports.
- GitHub Actions builds, tests, packages, and publishes the platform archives with a SHA-256 checksum manifest. The [project site](https://r800360.github.io/CacheScope/) includes a recorded example and setup instructions.

## 1.1.0

Source milestone with a headless core, optional SDL3 and Dear ImGui front end, cache and TLB probes, statistical reports, a CSV comparer, and a cross-platform CI matrix.
