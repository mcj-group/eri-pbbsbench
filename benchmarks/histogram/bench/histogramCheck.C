// This code is part of the Problem Based Benchmark Suite (PBBS)
// Copyright (c) 2011 Guy Blelloch and the PBBS team
//
// Permission is hereby granted, free of charge, to any person obtaining a
// copy of this software and associated documentation files (the
// "Software"), to deal in the Software without restriction, including
// without limitation the rights (to use, copy, modify, merge, publish,
// distribute, sublicense, and/or sell copies of the Software, and to
// permit persons to whom the Software is furnished to do so, subject to
// the following conditions:
//
// The above copyright notice and this permission notice shall be included
// in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
// OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
// MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
// LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
// OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
// WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#include "common/validation.h"

int main(int argc, char** argv) {
  using namespace validation;
  if (argc != 3 && argc != 4) return 1;
  std::ifstream in(argv[1]), out(argv[2]);
  require(header(in) == "sequenceInt" && header(out) == "sequenceInt", "wrong histogram header");
  // The runner supplies the configured bin count, including trailing zeros.
  auto bins = values<uint32_t>(out);
  if (argc == 4) require(bins.size() == std::stoull(argv[3]), "wrong bin count");
  while (more(in)) {
    size_t k = read<size_t>(in);
    require(k < bins.size() && bins[k] != 0, "missing histogram occurrence");
    --bins[k];
  }
  for (auto count : bins) require(count == 0, "extra histogram occurrence");
}
