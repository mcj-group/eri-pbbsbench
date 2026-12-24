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

#include <iostream>
#include <numeric>
#include <vector>
#include "float.h"
#include <algorithm>
#include <cstring>
#include "parlay/primitives.h"
#include "common/geometry.h"
#include "common/geometryIO.h"
#include "common/topology.h"
#include "common/parse_command_line.h"
#include "refine.h"
#include "common/topology_from_triangles.h"

using std::cout;
using std::endl;
using parlay::sequence;
using parlay::tabulate;
using parlay::reduce;

using namespace benchIO;

#define MIN_ANGLE 30.0

bool skinnyTriangle(triangle<point> *t) {
  if (minAngleCheck(t->vtx[0]->pt, t->vtx[1]->pt, t->vtx[2]->pt, MIN_ANGLE))
    return 1;
  return 0;
}

// double angle(tri *t) {
//   return min(angle(t->vtx[0]->pt, t->vtx[1]->pt, t->vtx[2]->pt),
// 	     min(angle(t->vtx[1]->pt, t->vtx[0]->pt, t->vtx[2]->pt),
// 		 angle(t->vtx[2]->pt, t->vtx[0]->pt, t->vtx[1]->pt)));
// }

bool check(triangles<point> &Tri) {
  size_t m = Tri.numTriangles();
  sequence<vertex<point>> Vertices;
  sequence<triangle<point>> Triangles;
  std::tie(Triangles,Vertices) = topology_from_triangles(Tri);
  if (check_delaunay(Triangles, 10)) return 1;
  
  size_t num_bad = reduce(tabulate(m, [&] (size_t i) -> size_t {
					return skinnyTriangle(&Triangles[i]);}));
  if (num_bad > 0) {
    cout << "Delaunay refine check: " << num_bad << " skinny triangles" << endl;
    return 1;
  }
  return 0;
}

int main(int argc, char* argv[]) {
  commandLine P(argc,argv,
		"[-r <numtests>] <inFile> <outfile>");
  pair<char*,char*> fnames = P.IOFileNames();
  char* iFile = fnames.first;
  char* oFile = fnames.second;

  auto input = readTrianglesFromFile<point>(iFile, 0);
  auto T = readTrianglesFromFile<point>(oFile, 0);
  const size_t n = T.numPoints(), m = T.numTriangles();
  if (n < input.numPoints() || m < input.numTriangles() || !m) return 1;
  auto close = [](double x, double y) {
    return std::abs(x - y) <= 1e-10 * std::max(1.0, std::abs(x));
  };
  for (size_t i = 0; i < n; ++i) {
    auto p = T.P[i];
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) return 1;
    if (i < input.numPoints() &&
        (!close(p.x, input.P[i].x) || !close(p.y, input.P[i].y))) return 1;
  }

  // The benchmark refines a connected disk. Reject missing components,
  // repeated directed edges and holes before testing angles and circumcircles.
  std::vector<size_t> parent(n);
  std::iota(parent.begin(), parent.end(), 0);
  auto root = [&](size_t i) {
    while (parent[i] != i) { parent[i] = parent[parent[i]]; i = parent[i]; }
    return i;
  };
  std::vector<uint64_t> edges;
  edges.reserve(3*m);
  size_t components = n;
  for (auto face : T.T) {
    for (int j = 0; j < 3; ++j) {
      size_t a = face[j], b = face[(j+1)%3];
      if (a >= n || b >= n || a == b) return 1;
      edges.push_back((uint64_t(std::min(a,b)) << 33) | (uint64_t(std::max(a,b)) << 1) | (a>b));
      a = root(a);
      b = root(b);
      if (a != b) { parent[a] = b; --components; }
    }
  }
  if (components != 1) return 1;
  std::sort(edges.begin(), edges.end());
  size_t boundary = 0;
  for (size_t i = 0; i < edges.size();) {
    size_t j = i + 1;
    while (j < edges.size() && edges[i]/2 == edges[j]/2) ++j;
    if (j == i + 1) ++boundary;
    else if (j != i + 2 || edges[i] == edges[i+1]) return 1;
    i = j;
  }
  if (m + boundary + 2 != 2*n) return 1;
  return check(T);
}
