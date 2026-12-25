#!/usr/bin/env bash
# Build private headers from the pinned submodule without modifying its checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
test -f parlaylib/include/parlay/primitives.h || {
  echo "Initialize the parlaylib submodule before building PBBS" >&2
  exit 1
}
mkdir -p .build-parlay
tmp=$(mktemp -d .build-parlay/headers.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
cp -R parlaylib/include/parlay "$tmp/parlay"
for patch in parlay-patches/*.patch; do
  git apply --directory="$tmp" "$patch"
done
# Keep timestamps stable for incremental builds when the headers are unchanged.
if ! diff -qr "$tmp/parlay" .build-parlay/parlay >/dev/null 2>&1; then
  if [[ -d .build-parlay/parlay ]]; then mv .build-parlay/parlay "$tmp/old"; fi
  mv "$tmp/parlay" .build-parlay/parlay
fi
