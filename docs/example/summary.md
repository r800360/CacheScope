# CacheScope report - Core Ultra 7 255H · run 1

| Field | Value |
|---|---|
| Version | 1.2.0 |
| Status | Finished |
| CPU | Intel(R) Core(TM) Ultra 7 255H |
| Operating system | Windows 11 Home build 26300 |
| Architecture | x86_64 (64-bit) |
| Logical CPUs | 16 |
| Page size | 4.0 KiB |
| Installed RAM | 31.40 GiB |
| Compiler | MSVC 1951 |
| Build | optimized (NDEBUG) |
| Preset | standard, 7 samples/point |
| Thread pinned | CPU 0 |
| Core MHz (idle / peak under load) | 2000 / 2000 |
| Run duration | 25.3 s |
| Timestamp (UTC) | 2026-12-12T10:41:34Z |

## Hardware-reported cache geometry

Cache records visible to logical CPU 0.

| Cache | Size | Line | Ways | Shared by | Instances | Source |
|---|---|---|---|---|---|---|
| L1 data | 48.0 KiB | 64 B | 12-way | 1 | 1 | os |
| L1 instruction | 64.0 KiB | 64 B | 16-way | 1 | 1 | os |
| L2 unified | 3.00 MiB | 64 B | 12-way | 1 | 1 | os |
| L3 unified | 24.00 MiB | 64 B | 12-way | 14 | 1 | os |

## Measured summary

| Region | Reported | Measured set | Latency | Cycles | Read | Write | Copy |
|---|---|---|---|---|---|---|---|
| L1 | 48.0 KiB | 24.0 KiB | 2.39 ns | 4.8 | 73.29 GiB/s | 28.46 GiB/s | 163.00 GiB/s |
| L2 | 3.00 MiB | 1.50 MiB | 11.50 ns | 23.0 | 33.45 GiB/s | 21.04 GiB/s | 32.12 GiB/s |
| L3 | 24.00 MiB | 12.00 MiB | 30.50 ns | 61.0 | 26.93 GiB/s | 22.44 GiB/s | 20.28 GiB/s |
| Beyond LLC / memory | - | 48.00 MiB | 158.19 ns | 316.4 | 17.10 GiB/s | 15.86 GiB/s | 27.27 GiB/s |

## Experimental findings

Each value describes a transition in the experiment's access pattern.

- Serialized line-pair transition: not decisive
- Spatial-locality saturation stride: 512 B
- Fastest dependent access: 1.80 ns
- Latency escalation (working set at which latency reached each multiple of that floor): 2x at 96.0 KiB, 4x at 362.1 KiB, 8x at 3.75 MiB, 16x at 11.31 MiB, 32x at 18.00 MiB
- TLB reach knee: 256 pages
- Conflict-miss knee at 4.0 KiB stride: 6 blocks before the detected rise · L1 has the same size/ways stride under simple modulo indexing (48.0 KiB, 12-way). The block count differs.
- Conflict-miss knee at 32.0 KiB stride: 12 blocks before the detected rise · no reported cache has this size/ways stride
- Conflict-miss knee at 256.0 KiB stride: 7 blocks before the detected rise · L2 has the same size/ways stride under simple modulo indexing (3.00 MiB, 12-way). The block count differs.
- Conflict-miss knee at 2.00 MiB stride: 8 blocks before the detected rise · L3 has the same size/ways stride under simple modulo indexing (24.00 MiB, 12-way). The block count differs.

## Cache coherence / false sharing

| CPU pair | Same line | Separate lines | Single thread | Ping-pong |
|---|---|---|---|---|
| Lowest eligible partner ID (CPU 0 + 1) | 15.05 ns | 3.47 ns | 5.98 ns | 174.85 ns |
| Highest eligible partner ID (CPU 0 + 15) | 25.57 ns | 7.67 ns | 8.31 ns | 611.95 ns |

Increment columns are elapsed nanoseconds per operation across the participating threads. Ping-pong measures the round-trip handoff time.

## Warnings

- The experimental cache-line transition was not decisive.
