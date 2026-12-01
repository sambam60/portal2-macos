#!/bin/bash
# Usage: run.sh /path/to/mojoshader /path/to/game/platform/shaders/fxc
set -eu
source_dir=$(cd "$(dirname "$0")" && pwd)
mojo=$(cd "${1:?Pass the MojoShader checkout}" && pwd)
shaders=$(cd "${2:?Pass the retail shaders/fxc directory}" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cmake -S "$mojo" -B "$work/build" -DPROFILE_METAL=ON -DPROFILE_SPIRV=OFF -DPROFILE_GLSPIRV=OFF
cmake --build "$work/build" --target mojoshader -j 2
python3 "$source_dir/retail_stencil.py" "$shaders" "$work"
xcrun clang -arch arm64 -fobjc-arc -Wall -Wextra -I"$mojo" "$source_dir/stencil.m" \
    "$work/build/libmojoshader.a" -framework Foundation -framework Metal -o "$work/stencil"
"$work/stencil" "$work/vs20" "$work/ps20b"
