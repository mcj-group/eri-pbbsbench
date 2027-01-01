#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>
#include "../parlay/sequence.h"

// Read results independently of the benchmark writer. Fail on truncation,
// invalid tokens and extra entries, including when compiled with NDEBUG.
namespace validation {
inline void require(bool ok, const char* reason) {
  if (!ok) {
    std::cerr << "Validation failed: " << reason << '\n';
    // This is a fatal error in a standalone checker. Do not run process
    // teardown from an arbitrary Cilk worker.
    std::_Exit(EXIT_FAILURE);
  }
}

inline std::string header(std::istream& in) {
  std::string type;
  require(bool(in >> type), "missing header");
  return type;
}

inline bool more(std::istream& in) {
  in >> std::ws;
  require(!in.bad() && (in.eof() || !in.fail()), "input error");
  return !in.eof();
}

template<class T>
T read(std::istream& in) {
  std::string token;
  require(bool(in >> token), "missing value");
  if constexpr (std::is_same_v<T, std::string>) {
    return token;
  } else {
    T x;
    auto end = token.data() + token.size();
    auto result = std::from_chars(token.data(), end, x);
    require(result.ec == std::errc() && result.ptr == end, "invalid number");
    return x;
  }
}

template<class T>
std::vector<T> values(std::istream& in) {
  std::vector<T> v;
  while (more(in)) v.push_back(read<T>(in));
  return v;
}

template<class T>
parlay::sequence<T> indices(const char* path) {
  std::ifstream out(path);
  require(header(out) == "sequenceInt", "wrong index header");
  parlay::sequence<T> ids;
  while (more(out)) {
    auto id = read<int64_t>(out);
    require(id >= 0 && uint64_t(id) <= std::numeric_limits<T>::max(), "invalid index");
    ids.push_back(static_cast<T>(id));
  }
  return ids;
}

// The sweep's integer sorts can contain a billion keys. Retain only the
// input vector and consume the sorted result as a stream.
template<class T>
int sorted(std::istream& in, const char* output) {
  auto expected = values<T>(in);
  std::sort(expected.begin(), expected.end());
  std::ifstream out(output);
  require(header(out) == "sequenceInt", "wrong sort header");
  for (auto x : expected) require(read<int64_t>(out) == int64_t(x), "wrong sorted value");
  require(!more(out), "extra sorted values");
  return 0;
}

// A candidate permutation is lexicographic iff (first byte, rank of tail)
// strictly increases. The empty suffix has rank zero.
template<class Text, class SA>
std::vector<uint32_t> inverse(const Text& text, const SA& sa) {
  const size_t n = text.size();
  require(sa.size() == n && n <= UINT32_MAX, "wrong suffix count");
  std::vector<uint32_t> rank(n + 1);
  for (size_t i = 0; i < n; ++i) {
    size_t j = sa[i];
    require(j < n && !rank[j], "invalid or repeated suffix");
    rank[j] = i + 1;
  }
  for (size_t i = 1; i < n; ++i) {
    size_t a = sa[i-1], b = sa[i];
    require(text[a] < text[b] || (text[a] == text[b] && rank[a+1] < rank[b+1]),
            "suffixes out of order");
  }
  return rank;
}
}  // namespace validation
