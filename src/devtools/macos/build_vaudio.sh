#!/bin/sh
set -eu
src=$(cd "$(dirname "$0")/../.." && pwd)
stage=${1:-"$src/../game"}
mpg123=$(brew --prefix mpg123)
out=$(mktemp -d)
trap 'rmdir "$out" 2>/dev/null || true' EXIT
xcrun clang++ -arch arm64 -std=c++11 -O2 -Wall -Wextra -dynamiclib \
    -I"$src/public" -I"$mpg123/include" "$src/engine/voice_codecs/mpg123/vaudio_mpg123.cpp" \
    -L"$mpg123/lib" -lmpg123 -Wl,-install_name,@loader_path/vaudio_mpg123.dylib \
    -o "$out/vaudio_mpg123.dylib"
mv "$out/vaudio_mpg123.dylib" "$stage/bin/"
