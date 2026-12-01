#!/bin/bash
# Build the compiler and runtime together so generated messages use the game's protobuf ABI.
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
build="$root/build/protobuf-osx64"
mkdir -p "$build/source" "$build/obj" "$root/lib/public/osx64"
cp -Rp "$root/thirdparty/protobuf-2.3.0/." "$build/source"
# Shell scripts in the distributed source have DOS line endings and no execute bits.
for name in configure config.sub config.guess ltmain.sh install-sh depcomp missing; do
    perl -pi -e 's/\r$//' "$build/source/$name"
    chmod +x "$build/source/$name"
done
perl -pi -e 's/\r$//' "$build/source/config.h.in" "$build/source/Makefile.in" "$build/source/src/Makefile.in"
cd "$build/obj"
# The old config.sub recognizes arm but predates the arm64 triplet. Clang selects the actual ABI.
env CC=clang CXX=clang++ CFLAGS="-arch arm64 -mmacosx-version-min=12.0" \
    CXXFLAGS="-O2 -std=c++11 -arch arm64 -mmacosx-version-min=12.0" \
    "$build/source/configure" --build=arm-apple-darwin --disable-shared --no-recursion
make -C src -j"$(getconf _NPROCESSORS_ONLN)" protoc
cp src/.libs/libprotobuf.a "$root/lib/public/osx64/"
