// This code is part of the Problem Based Benchmark Suite (PBBS)
// Copyright (c) 2010 Guy Blelloch and the PBBS team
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
#include "parlay/io.h"
#include "../../../algorithm/suffix_array.h"
#include <sstream>

int main(int argc, char** argv) {
  using namespace validation;
  if (argc != 3) return 1;
  auto file = parlay::file_map(argv[1]);
  size_t n = file.size();
  auto text = parlay::tabulate(n, [&](size_t i) { return static_cast<unsigned char>(file[i]); });
  std::ifstream out(argv[2]);
  std::string result((std::istreambuf_iterator<char>(out)), {});
  // Accept Rust's labeled tuple and the three PBBS integers.
  std::istringstream fields(result);
  auto number = [&](const char* label) {
    if (result.rfind("len:", 0) == 0) {
      fields >> std::ws;
      for (auto p = label; *p; ++p) require(fields.get() == *p, "bad LRS label");
    }
    return read<size_t>(fields);
  };
  size_t len = number("len:"), a = number("loc1:"), b = number("loc2:");
  require(!more(fields), "extra LRS fields");
  if (n < 2) return len != 0 || a != 0 || b != 0;
  require(a != b && a < n && b < n && len <= n - std::max(a, b), "invalid LRS locations");
  require(std::equal(text.begin()+a, text.begin()+a+len, text.begin()+b), "substrings differ");

  // Validate the suffix permutation independently, then use Kasai's linear
  // scan to compute the true maximum without the benchmark's doubling/RMQ.
  auto sa = suffix_array<uint32_t>(text);
  auto rank = inverse(text, sa);
  size_t longest = 0, h = 0;
  for (size_t i = 0; i < n; ++i) {
    if (rank[i] == 1) { h = 0; continue; }
    size_t j = sa[rank[i] - 2];
    while (i+h < n && j+h < n && text[i+h] == text[j+h]) ++h;
    longest = std::max(longest, h);
    if (h) --h;
  }
  require(len == longest, "LRS is not maximal");
}
