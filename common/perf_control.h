#pragma once

#include <cstdlib>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace pbbs_time_detail {
// perf stat/record --delay=-1 --control=fifo:... . Acknowledge each
// transition before entering the measured region or starting cleanup.
class perf_control {
  int control = -1, ack = -1;

public:
  perf_control() {
    const char* dir = std::getenv("BENCH_PERF_DIR");
    if (!dir) return;
    control = open((std::string(dir) + "/control").c_str(), O_WRONLY);
    ack = open((std::string(dir) + "/ack").c_str(), O_RDONLY);
    if (control < 0 || ack < 0)
      throw std::runtime_error("cannot open perf control FIFOs");
  }

  ~perf_control() {
    if (control >= 0) close(control);
    if (ack >= 0) close(ack);
  }

  template<size_t N>
  void command(const char (&cmd)[N]) {
    if (control < 0) return;
    char reply[16];
    if (write(control, cmd, N - 1) != N - 1 ||
        read(ack, reply, sizeof(reply)) < 3 || std::string(reply, 3) != "ack")
      throw std::runtime_error("missing perf acknowledgement");
  }
};
}  // namespace pbbs_time_detail
