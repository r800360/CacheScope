# CacheScope

CacheScope is a portable C++ benchmark for CPU caches and the memory hierarchy. It measures dependent-load latency, streaming throughput, line-pair and stride behavior, translation pressure, and false sharing. Every run can export an offline HTML report, CSV, JSON, and Markdown.

**[Download CacheScope](https://r800360.github.io/CacheScope/)** · **[View a real report](https://r800360.github.io/CacheScope/example/report.html)** · **[GitHub Releases](https://github.com/r800360/CacheScope/releases/latest)**

## Run a benchmark

Extract a release archive. On Windows x64, open `bin/cachescope_gui.exe`, choose **Quick**, and select **Run benchmark**. Linux x64 desktop users can start `./bin/cachescope_gui` from a graphical session. The desktop app offers shortcuts to the report and results folder.

The same engine powers both CLI programs in every archive. Run these commands from the extracted folder. On Windows, use `./bin/cachescope_cli.exe` and `./bin/cachescope_compare.exe`.

```sh
./bin/cachescope_cli --preset quick --out results --open
./bin/cachescope_cli --info
./bin/cachescope_compare --out comparison.html results other-machine.csv
```

Use `--preset standard --repeat 3` for a repeatability check. Add `--cpu N` on Windows or Linux to use a particular eligible logical CPU. Omit `--open` on a headless machine. The [first-run guide](docs/START.md) covers archive layout, CPU selection, and checksums.

## Release platforms

| Platform | Downloads | Compatibility target |
|---|---|---|
| Windows | x64 desktop and CLI, x86 CLI | Windows 10/11. A graphics driver with OpenGL 3 is required for desktop. |
| Linux | x64 and ARM64 CLI, x86 CLI, x64 desktop | CLI targets glibc 2.35 or later. x86 requires the 32-bit loader. Desktop targets Ubuntu 24.04 and a graphical session with OpenGL 3. |
| macOS | Apple silicon and Intel CLI | macOS deployment target 12.0. Native CI runs on macOS 15. The optional GUI can be built from source. |

The Windows release links the C/C++ runtime directly into the executables. Linux releases link the compiler runtime directly and use the host libc. The Windows and macOS downloads lack platform code signing. GitHub Releases publishes the archive checksums.

## Build from source

Requirements are CMake 3.21 or newer (3.22 for the provided presets) and a C++20-capable toolchain. CMake prefers C++23 when the compiler advertises it. Headless builds use the standard library and platform APIs.

```sh
cmake --preset headless-release
cmake --build --preset headless-release --parallel
ctest --preset headless-release
./build/headless-release/bin/cachescope_cli --preset quick --out results
```

On Windows, start the last command as `./build/headless-release/bin/cachescope_cli.exe`. The Visual Studio generator works from a regular shell with the C++ workload installed. Use `cmake -S . -B build` and `cmake --build build --config Release` when building without presets.

- **32-bit:** use the `windows-x86` or `linux-x86` preset in all three CMake commands. Linux x86 requires a multilib toolchain such as `g++-multilib`.
- **Optional GUI:** bootstrap vcpkg, set `VCPKG_ROOT` to its checkout, and configure and build with preset `release`. See the baseline in [vcpkg.json](vcpkg.json). On Ubuntu, [the CI dependency script](scripts/install_linux_gui_deps.sh) lists the OpenGL and SDL3 system packages.
- **One-command source run:** use `bash scripts/run_experiment.sh --preset quick` or `powershell -ExecutionPolicy Bypass -File ./scripts/run_experiment.ps1 -Preset quick`.
- **Local staging:** use `cmake --install build/headless-release --config Release --prefix ./stage`. The archive layout places executables in `bin/`.

## Interpret and compare results

| Measurement | Method |
|---|---|
| Dependent latency | Traverse a randomized cycle with one node per modeled cache line. Report nanoseconds per dependent load. |
| Read, write, copy | Sweep common total footprints. Report useful GiB/s. Copy splits its footprint between source and destination. |
| Line pair and stride | Serialize a nearby load at each offset. Probe spatial locality separately with regular strides. |
| Conflict and TLB | Sweep block count at selected spacings and touch one node per base-page slot. Treat detected steps as hypotheses about cache conflicts and translation behavior. |
| Coherence | Compare aggregate time per atomic increment with counters on the same and separate lines. Measure a store/observe round trip separately. |

The HTML shows batch medians and the observed p05–p95 spread. The JSON includes sample counts, dispersion, run settings, cache metadata, and coherence results. The CSV feeds the comparer, including results from older CacheScope versions. Markdown is convenient for quoting a run in a write-up.

Compare the same software version, preset, working sets, and core class. Collect three runs under similar power, thermal, and background load conditions. Use measured nanoseconds as the primary latency metric. Estimated cycles use operating-system frequency snapshots. Cache summaries show representative footprints relative to reported capacity. The shape of the full curve and run-to-run spread put those summaries in context.

Important flags include `--min-kib`, `--max-mib`, `--samples`, `--sample-ms`, `--only-sweeps`, `--no-pin`, and `--formats html,csv,json,md`. See `--help` for each probe toggle. Ctrl+C saves measurements completed so far when the current measurement returns.

## Project materials

- [Experiment design and lab exercises](docs/EXPERIMENTS.md)
- [Example measurements, interpretation, and acceptance checks](docs/VALIDATION.md)
- [Portfolio, résumé, and interview preparation](docs/INTERVIEW.md)
- [Release history](CHANGELOG.md)
- [CI and release pipeline](.github/workflows/ci.yml)

`src/benchmark.cpp` implements the probes and timing harness. `src/platform.cpp` reads hardware metadata and handles CPU placement. `src/report.cpp` writes reports and `src/compare.cpp` overlays CSV data. The CLI and optional SDL3/ImGui GUI call the same library. GitHub Actions tests the installed programs, archives them, checks the tag version, and publishes assets with a checksum manifest.
