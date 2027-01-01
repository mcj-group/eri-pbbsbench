#pragma once

#include <cstddef>
#if PBBS_PHASE_STAT || PBBS_PROGRESS
#include <chrono>
#include <cstdio>
#include <utility>
#include <vector>
#endif

// Only the serial driver strand records events, after each parallel phase joins.
// The kernel and time_loop may be compiled in separate translation units.
namespace pbbs_diagnostics {
#if PBBS_PHASE_STAT
inline std::vector<std::pair<const char*, double>> phases;
struct phase_timer {
  using clock = std::chrono::steady_clock;
  clock::time_point last = clock::now();

  void next(const char* label) {
    auto now = clock::now();
    phases.emplace_back(label, std::chrono::duration<double>(now - last).count());
    last = now;
  }
};
#else
struct phase_timer { void next(const char*) {} };
#endif

#if PBBS_PROGRESS
inline std::vector<std::pair<const char*, std::size_t>> counts;
inline void progress(const char* label, std::size_t value) {
  counts.emplace_back(label, value);
}
#else
inline void progress(const char*, std::size_t) {}
#endif

// Discard warm-up events. Retain capacity for the next invocation.
inline void finish([[maybe_unused]] const char* name, [[maybe_unused]] int iteration) {
#if PBBS_PHASE_STAT
  if (iteration > 0)
    for (auto [label, seconds] : phases)
      std::fprintf(stderr, "[phase] %s/iteration/%d %s=%.9f s\n", name, iteration, label, seconds);
  phases.clear();
#endif
#if PBBS_PROGRESS
  if (iteration > 0)
    for (auto [label, value] : counts)
      std::fprintf(stderr, "[progress] %s/iteration/%d %s=%zu\n", name, iteration, label, value);
  counts.clear();
#endif
}
}  // namespace pbbs_diagnostics
