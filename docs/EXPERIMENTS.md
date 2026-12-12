# CacheScope experiment design

This guide explains how each probe works, what a change in its curve can suggest, and how to run a controlled comparison. Start with the [published example](VALIDATION.md) and use **Standard** for the full set of probes.

## Timing and normalization

The core uses a monotonic `steady_clock`. It first doubles the number of kernel calls until a measurable batch is available, then scales the batch toward the requested sample time. Warmup batches precede the recorded batches. Very long single traversals use fewer samples. The export carries the actual sample count and operations per timed batch. Setup and first-touch initialization happen outside the timed region.

Each point reports the median of its timed batches. The 5th and 95th percentiles describe their observed spread. MAD is the median absolute deviation from the sample median. Coefficient of variation is the standard deviation divided by the mean. These are descriptive statistics for the run. A second or third run can expose changes that a narrow within-run spread misses.

Latency is elapsed nanoseconds divided by the number of dependent steps. Throughput is useful bytes divided by elapsed time and by 2³⁰. Cycle estimates multiply nanoseconds by the OS-reported GHz. Frequency snapshots can represent nominal clocks and omit short boosts. Use nanoseconds when comparing systems.

## Probes and interpretation

### Dependent random loads

The engine shuffles node indices and links the permutation into a single cycle. A load returns the index of the next node, which creates a dependency through address generation. The randomized order reduces ordinary stride prefetching. A large cycle visits every node before repetition. A small cycle takes extra laps to amortize loop and timer overhead.

Sweep points grow geometrically and also bracket OS-reported L1, L2, and L3 capacities. Each node is separated by a power-of-two data-line stride. Unknown geometry uses a 64-byte stride. A change in latency can reflect cache capacity, sharing, translation overhead, or memory. The report's **latency escalation** uses the first sampled footprint reaching each multiple of the lowest measured median. Noise can move those thresholds.

### Sequential read, write, and copy

The kernels allow compiler vectorization, hardware prefetching, and outstanding memory requests. The read loop sums the buffer and mutates a seed-dependent sentinel once per pass. The checksum escapes the timed region, and the kernel is kept out of line. Those choices guard against compiler hoisting and dead-work elimination. On a new toolchain, inspect optimized assembly when timing looks implausible.

For a 32 MiB footprint, the copy probe uses 16 MiB each for source and destination and credits 16 MiB of payload per pass. The destination and source cause distinct memory traffic. A write-allocate cache may also fetch destination lines for ownership. Library `memcpy` implementations may switch kernel strategy with size, so bandwidth changes can reflect both hierarchy and implementation.

### Serialized line pairs

A cycle visits aligned regions in randomized order. A first load returns a node index. One bit from that value selects between adjacent byte offsets for the second load, whose result is fed back into the next node index. The curve reports nanoseconds per pair. A change-point heuristic looks for a sustained increase across the offset sweep.

The allocated region span exceeds the number of bytes fetched by the two loads. Which levels serve those requests depends on replacement, layout, and the rest of the workload. Neighbor-line prefetch and noisy shared caches can shift or obscure the observed transition. The hardware-reported line and measured transition are both available in the report.

### Spatial-locality stride

The probe touches one byte at regular strides from 4 B up to 2 KiB when the footprint permits. Under dense access, a fetch serves multiple touched bytes. Sparse accesses increase cost per touch until bandwidth, prefetch, or translation behavior changes. The saturation stride is a descriptive feature of this curve. Try comparing an array-of-structures field walk to a contiguous field array using the stride shape as a starting hypothesis.

### Cache conflicts

For a cache with simple modulo set indexing, two addresses separated by cache capacity divided by ways have the same set index. The probe walks an increasing number of spaced blocks and looks for a sustained latency rise. Virtual and physical addresses can diverge beyond the page offset. Hashing, replacement policies, and cache slicing can change the result. Use the reported geometry and the measured block count to assess whether the simple-indexing explanation holds.

### Translation reach

The TLB probe allocates base-page-aligned slots and places one node in each. It rotates the in-page offset by a cache line to reduce systematic set conflicts. The cycle sweeps page count over powers of two. An increase can reflect translation reach, page walks, data-cache conflicts, or page size policy. Transparent huge pages and virtual-machine mappings can change the effective translation granularity.

### Coherence and false sharing

Two threads issue relaxed atomic increments on distinct counters. The shared layout places the two counters together. The private layout uses 256-byte alignment to isolate counters for supported line sizes. A barrier coordinates the start, and the latest finish timestamp determines elapsed time. The reported ns/op divides by total increments across both workers. It is the inverse aggregate rate.

A separate ping-pong test uses release stores and acquire loads to measure a round-trip handoff. CPU IDs describe placement. Establish SMT, core, cluster, or socket relationships with system topology tools before using those terms in an interpretation. The program records whether affinity succeeded. A single-core allocation skips the paired probe.

## Lab exercises

1. **Cache capacity.** Use Standard and mark the reported boundaries on the dependent-latency chart. Compare the 24 KiB and several-MiB points. Explain two plausible reasons a transition can appear away from a line.
2. **Locality.** Compare the streaming read and stride curves. Estimate the extra fetched bytes for a loop that reads one field out of a large record and describe when a structure-of-arrays layout helps.
3. **Scheduling.** Run three times on one eligible CPU, then run on a different core class or with `--no-pin`. Keep the power profile comparable and label each set before combining the CSVs.
4. **Translation.** Plot the TLB curve against pages. Convert a detected step into address span using the OS base page size. Describe how huge pages or TLB set conflicts can change the result.
5. **Coherence.** Compute the ratio of the shared and padded counter rates for the same placement. Describe one mitigation such as per-thread counters with a later reduction. Verify the placement topology separately if comparing CPU pairs.

Further reading: [Intel architecture optimization manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel64-and-ia32-architectures-optimization.html) and [Linux thread affinity reference](https://man7.org/linux/man-pages/man2/sched_setaffinity.2.html).
