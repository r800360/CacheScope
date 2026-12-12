# Validation and recorded example

[Full report](https://r800360.github.io/CacheScope/example/report.html) · [Three-run overlay](https://r800360.github.io/CacheScope/example/comparison.html) · [Markdown summary](example/summary.md) · [CI workflow runs](https://github.com/r800360/CacheScope/actions/workflows/ci.yml)

## Recorded run protocol

Three consecutive CacheScope 1.2.0 runs on a physical Intel Core Ultra 7 255H laptop with Windows 11 Home build 26300. Each sweep was pinned to logical CPU 0. The Windows topology query reported a 48 KiB L1d, a 3 MiB L2, a 24 MiB L3, and a 64 B line for that CPU. The example was recorded in a normal desktop session on December 12, 2026. Background load and clock changes remain possible across the runs.

The build used optimized MSVC x64. The full probe set was enabled with a 64 MiB cap, 7 nominal samples, and a 6 ms target per timed batch. The JSON contains actual counts and run timestamps. To collect a similarly configured sequence from an extracted Windows x64 archive:

~~~powershell
1..3 | ForEach-Object {
    ./bin/cachescope_cli.exe --preset standard --max-mib 64 --samples 7 --sample-ms 6 --cpu 0 --label "Run $_" --quiet --out results
}
./bin/cachescope_compare.exe --out results/comparison.html results
~~~

On another machine, use its reported eligible CPU list from `--info` and choose a larger cap if needed to cover its last-level cache.

## What the data showed

Dependent-load latency below is the median at each footprint, in nanoseconds per load. Reported capacity markers help orient the reader in the curve.

| Footprint | Run 1 | Run 2 | Run 3 |
|---|---:|---:|---:|
| 24 KiB | 2.39 | 3.09 | 3.11 |
| 1.5 MiB | 11.50 | 11.17 | 11.07 |
| 12 MiB | 30.50 | 37.79 | 39.38 |
| 48 MiB | 158.19 | 191.26 | 211.65 |

- The dependent chain was consistently slower at the larger footprints. The 1.5 MiB point was close across three captures. The 48 MiB point varied by more than 50 ns, so the range gives a more useful picture than a single value.
- The CPU 0 + 1 shared-counter layout cost **3.8–5.0×** as much elapsed time per increment as the padded layout across three runs. Both benchmark workers reported successful placement. The experiment records logical IDs and layout, so it can support a false-sharing comparison for that pair.
- The serialized line-pair result was inconclusive once and measured a **64 B** transition twice. The OS reported **64 B** in all three. The first conflict knee at 4 KiB stride moved between **6 and 13 blocks**, despite constant reported geometry. Use these curves to discuss experimental uncertainty and indexing assumptions.
- The translation probe detected a step at **256 base-page slots** in all three captures, equivalent to a 1 MiB address span at 4 KiB per page. This describes the tested pointer pattern.

The website figure uses the median of the three run medians at each shared footprint. Its shaded area spans the lowest and highest run medians. The individual HTML report bands summarize timed batches within one run.

| Run | Data |
|---|---|
| 1 | [CSV](example/run-1.csv) · [JSON](example/run-1.json) · [HTML](https://r800360.github.io/CacheScope/example/report.html) |
| 2 | [CSV](example/run-2.csv) · [JSON](example/run-2.json) |
| 3 | [CSV](example/run-3.csv) · [JSON](example/run-3.json) |

## Software acceptance checks

| Check | Evidence |
|---|---|
| Correctness and regressions | CTest covers cycle construction, sweep generation, sample statistics, aligned small footprints, affinity restoration, cancellation, malformed input, export collisions, and CSV round trips. CLI tests reject invalid timing and size arguments. |
| Packaging | Native jobs install into a fresh staging tree, run the installed CLI and comparer, and check JSON parseability, CSV rows, common sweep coordinates and all four report formats. Linux desktop is exercised with Xvfb. |
| Windows desktop and text | A staged standalone desktop executable rendered a frame on Windows 11. The Win32 CLI and tests ran under 64-bit Windows. A separate run used a non-ASCII label and output path, verified all exports, and regenerated a comparison in that directory. |
| Linux CPU eligibility | A WSL2 functional run scoped to CPU IDs 1 and 3 pinned its single-thread sweep to CPU 3 and recorded a pinned 3 + 1 coherence measurement. Native Linux validation is recorded in the workflow. |
| Portability matrix | Releases cover Windows x64/x86, Linux x64/x86/ARM64, and macOS ARM64/x64. CI validates function and package integrity. The physical-machine example supplies the benchmark observations above. |

Release archives ship alongside `SHA256SUMS.txt`. Verify one archive on Windows with `Get-FileHash -Algorithm SHA256 <archive>`, on Linux with `sha256sum <archive>`, or on macOS with `shasum -a 256 <archive>`, and compare its digest with the published entry.
