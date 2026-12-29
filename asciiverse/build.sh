#!/bin/sh
# Builds Reactor Simulator for the Asciiverse catalog, runs its unit tests where
# they can run, and lays out the archive in out/: reactor (reactor.exe), notes and
# license.
#   Linux:   docker run --rm -v "$PWD":/src -w /src alpine:3.22 sh asciiverse/build.sh
#            (fully static)
#   macOS:   sh asciiverse/build.sh
#   Windows: sh asciiverse/build.sh x86_64-w64-mingw32    (or aarch64-, from
#            Linux: MinGW-w64 or llvm-mingw)
set -eu
cross=${1:-}
exe=
cxx=c++
flags="-std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Werror -O2 -Isrc"
link=
if [ -n "$cross" ]; then
  exe=.exe
  cxx=$cross-g++
  link="-static -s"
elif [ -f /etc/alpine-release ]; then
  apk add --no-cache build-base linux-headers >/dev/null
  link="-static -s"
fi
rm -rf out build
mkdir -p out build
for file in src/*.cpp; do
  $cxx $flags -c "$file" -o "build/$(basename "$file" .cpp).o"
done
$cxx -o "out/reactor$exe" build/*.o $link
if [ -z "$cross" ]; then
  rm build/main.o
  $cxx $flags -o build/run_tests tests/*.cpp build/*.o $link
  build/run_tests
fi
[ "$(uname)" != Darwin ] || strip out/reactor
cp README.md PATCHES.md LICENSE out/
