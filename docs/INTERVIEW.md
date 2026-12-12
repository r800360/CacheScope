# CacheScope portfolio and interview guide

**Shareable links:** [project and downloads](https://r800360.github.io/CacheScope/) · [source](https://github.com/r800360/CacheScope) · [sample report](https://r800360.github.io/CacheScope/example/report.html) · [repeatability comparison](https://r800360.github.io/CacheScope/example/comparison.html)

## Copy-ready résumé language

Choose the angle that fits the role. Use statements you can back up with the linked implementation and validation evidence.

**Systems and performance**

- Designed and shipped CacheScope, a C++ memory-hierarchy benchmark for Windows, Linux, and macOS. Separated dependent-load latency from streaming bandwidth and added experiments for translation reach and false sharing.
- Built repeatable CPU-pinned working-set sweeps with per-point sample statistics, portable HTML/CSV/JSON/Markdown exports, and a comparison tool for repeated runs and cross-machine studies.

**Software engineering and release ownership**

- Released a C++ desktop and CLI benchmarking suite with eight portable platform archives, automated install-and-run tests, SHA-256 checksums, and a public download and documentation site.
- Shared a dependency-free benchmark core across the command line, desktop UI, reporter, and test suite. Isolated SDL3 and Dear ImGui as optional desktop dependencies.

**Project leadership or general technical résumé**

- Took CacheScope from prototype to a public desktop release. Defined the experiment protocol, validated the packaged tools across operating systems and architectures, and published reproducible reports for technical review.

**Compact project description**

> CacheScope is a C++ benchmarking suite that visualizes how a CPU's access latency and bandwidth change with memory footprint, and how thread placement and memory layout affect measured performance.

## Explain it in one minute

> I wanted a benchmark I could hand to someone else without asking them to install a C++ toolchain. CacheScope uses a randomized dependent load chain to measure latency and separate streaming kernels to measure useful bytes per second. It runs the same engine from the CLI and desktop app. Each run records CPU placement, cache metadata, and sample spread, then exports an offline report plus raw data. I published ready-to-run archives through GitHub Actions and GitHub Releases. The example overlay is useful because you can see both the latency increase with working-set size and the amount of variation across three runs on one machine.

**Three-minute demo:** open the sample HTML first. Point to the measured footprint, the latency curve and its percentile band, and one OS-reported capacity marker. Open the three-run overlay to show repeatability. Show an atomic same-line versus separate-line result. Finish at the download page and point to the release checksums and CI workflow. Run the GUI Quick preset locally if time permits.

## Trace the architecture

| Stage | Code to open | What to explain |
|---|---|---|
| Input and lifecycle | [CLI](../src/main.cpp), [GUI](../src/gui_main.cpp) | Both build a `BenchmarkConfig`. The GUI owns SDL/ImGui on its UI thread and uses a worker and synchronized progress state. |
| Hardware and placement | [Platform layer](../src/platform.cpp) | Windows cache records, Linux sysfs, macOS sysctl, and x86 CPUID fallback. The engine takes affinity from the eligible set and restores the caller's original mask when the run returns. |
| Calibration and kernels | [Measurement engine](../src/benchmark.cpp) | Create aligned storage, construct a single cycle, calibrate a batch, warm up, collect sample statistics, and derive descriptive transitions. |
| Output and comparison | [Report writer](../src/report.cpp), [CSV comparer](../src/compare.cpp) | A typed result holds series, metadata, and warnings. CSV parsing accepts older reports and charts use log-scale working-set coordinates. |
| Delivery | [Workflow](../.github/workflows/ci.yml) | Native builds run tests and smoke the installed CLI and comparer. A tag gate checks versions, gathers the platform archives and checksums, then publishes a GitHub Release. Pages serves the public guide and example artifacts from `main/docs`. |

## Technical questions to practice

**Why use a dependent chain for latency?** With independent addresses, a processor can overlap misses and approach a throughput measurement. In the chain, the load result is necessary to compute the next address. Randomizing a single cycle limits predictable stride patterns and covers the requested node set. Hardware may still exhibit other forms of prefetching and translations still contribute to elapsed time.

**How do you know you timed real work?** The timed kernels are out of line, their results reach an observable sink, and the read kernel changes one input per pass. Tests check for finite nonzero rates and a deliberately wide sanity bound. I would inspect optimized assembly and compare against a known microbenchmark when bringing up another compiler or ISA.

**What does 200 GiB/s for a small copy mean?** It is useful copy payload divided by time for a small repeated footprint. A 32 KiB footprint covers two 16 KiB buffers, and each pass credits the 16 KiB copied. The number depends on cached data and the library's copy implementation. It provides little evidence about sustainable DRAM bandwidth.

**What does CPU pinning buy you?** A stable logical CPU reduces migration and makes per-CPU cache metadata relevant. Pinning still allows interruption and contention. On Linux, calling `sched_getaffinity` after pinning hid all other eligible CPUs from the paired probe. Capturing eligibility first, checking worker affinity, and restoring the original mask fixed that failure.

**How can a 64-byte reported line coexist with a different measured transition?** The OS describes the cache geometry. The line-pair curve describes the timing of a particular serialized access sequence. Prefetch may supply the neighbor, or the apparent step may be dominated by placement and noise. I keep the raw curve and record which runs produced a decisive step.

**How would you defend the TLB or conflict result?** A one-node-per-page cycle increases distinct translations while limiting reusable data. A spaced-block cycle tests whether several blocks compete for cache sets. Both are indirect. Hold CPU and configuration constant, vary page size or block spacing, collect hardware counters where available, and check whether the predicted change repeats.

**How do false sharing and ping-pong differ?** False sharing compares the aggregate rate of two atomic operations on different counters with shared versus private line layout. Coherence still moves ownership for relaxed read-modify-write operations. The ping-pong test creates a dependency across two threads and times a complete store/observe handoff and response.

**What is the difference between batch spread and repeatability?** The p05–p95 band summarizes observed timed batches within one run. Independent runs expose changes in clock, cache contention, and scheduler environment. The [validation notes](VALIDATION.md) include examples of both stable and variable points. I would show ranges before claiming a ranking.

**Why separate the GUI from the core?** The same measurement and export paths are exercised by headless tests and both front ends. Optional dependencies and window initialization stay at the boundary. A future device can run the CLI even if its graphics stack cannot host the desktop app.

**What would you add next?** I would add optional PMU counters and topology-aware placement, starting with one OS. Counters for misses and page walks would help test hypotheses from timing curves. I would expose capability checks and keep the portable timing path for systems where counters are inaccessible.

## Behavioral interview prompts

Use these as outlines. Replace any detail about your own actions, discussions, or decisions with what you personally did and can describe.

| Prompt | Situation and task | Action to describe | Evidence or result |
|---|---|---|---|
| Debug a difficult issue | A benchmark run could pin itself successfully while silently skipping coherence on Linux. | Compare the eligible CPU set before and after pinning. Trace the OS calls and test with a restricted CPU set. | [Affinity implementation](../src/platform.cpp), [validation case](VALIDATION.md). |
| Make a quality tradeoff | A single L2 or L3 number is appealing in a summary, while curves vary by workload and placement. | Define a representative footprint, label units, retain raw data and ranges, and inspect repeats. | [Example report](https://r800360.github.io/CacheScope/example/report.html) and [comparison](https://r800360.github.io/CacheScope/example/comparison.html). |
| Deliver a user-facing project | Building from source was a barrier for evaluators. | Package CLI and desktop variants, test staged files, publish stable links and checksums, and add a no-install sample. | [Release](https://github.com/r800360/CacheScope/releases/latest), [workflow](../.github/workflows/ci.yml), and [project site](https://r800360.github.io/CacheScope/). |
| Explain how you used tools | The project started with AI-assisted scaffolding and successive revisions. | Explain what you specified, which assumptions you challenged, what you verified, and what you would redesign. | Walk through a focused patch and reproduce a result from the release. |

## Quick prep checklist

- Be ready to sketch the inner pointer-chase loop and work through the copy-byte accounting.
- Memorize one measured trend and one limitation from the [recorded runs](VALIDATION.md).
- Know which platforms have a desktop download, which have a CLI download, and which checks are functional CI tests.
- Describe your personal decisions and verification work accurately. CacheScope was AI-assisted during prototyping and hardening. Commit metadata identifies the repository maintainer.
