#pragma once

#include <cachescope/benchmark.hpp>
#include <memory>

namespace cachescope::detail {

class ScopedAffinity {
public:
    ScopedAffinity();
    ~ScopedAffinity();
    ScopedAffinity(const ScopedAffinity&) = delete;
    ScopedAffinity& operator=(const ScopedAffinity&) = delete;

    // Restores the caller's affinity on destruction, including after cancellation.
    bool bind(int cpu);

private:
    struct State;
    std::unique_ptr<State> previous_;
};

// Pins the calling thread to exactly one logical CPU. Used by the multi-thread
// coherency probe, which must place its two workers itself.
bool pin_current_thread(int cpu);

// Best-effort current core frequency in MHz, 0 when the OS does not expose it.
double current_cpu_mhz(int cpu);

// Best-effort maximum (turbo) core frequency in MHz, 0 when unknown. Used only
// to tell the reader when the OS is reporting a static clock.
double maximum_cpu_mhz(int cpu);

// Logical CPUs the process is actually allowed to run on, in ascending order.
std::vector<int> allowed_cpus();

// Refresh geometry for the CPU used to run the sweep, when exposed by the OS.
void select_cache_geometry(SystemInfo& info, int cpu);

} // namespace cachescope::detail
