#include "common/benchmark_diagnostics.h"
#include "parlay/primitives.h"
#include "parlay/io.h"

parlay::sequence<uint> histogram(parlay::sequence<uint> const &In, uint buckets) {
  return parlay::histogram_by_index(In, buckets, pbbs_diagnostics::phase_timer{});
}
