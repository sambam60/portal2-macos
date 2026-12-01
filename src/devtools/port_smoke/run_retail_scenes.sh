#!/bin/bash
# Check the actual retail archives and staged ARM64 scene and audio modules.
set -e
SDK=$(xcrun --sdk macosx --show-sdk-path)
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT
stage=$(cd "${1:-../game}" && pwd)
if [ ! -f "$stage/portal2/scenes/scenes.image" ]; then
    echo "Missing base scene archive under $stage/portal2" >&2
    exit 1
fi
clang++ -arch arm64 -std=gnu++11 -w -O1 -g -fno-strict-aliasing -Wno-c++11-narrowing \
	-DGNUC -DPOSIX -D_POSIX -DCOMPILER_GCC -D_OSX -DOSX -DPLATFORM_64BITS -DNDEBUG -D_DLL_EXT=.dylib \
	-D_DARWIN_UNLIMITED_SELECT -DFD_SETSIZE=10240 \
	-Ithirdparty/sse2neon/x86shim -I"$SDK/usr/include/malloc" -Icommon -Ipublic -Ipublic/tier0 -Ipublic/tier1 \
	devtools/port_smoke/retail_scenes.cpp \
	lib/public/osx64/tier1.a lib/public/osx64/mathlib.a lib/public/osx64/interfaces.a \
	"$stage/bin/libtier0.dylib" "$stage/bin/libvstdlib.dylib" -liconv -o "$OUT/retail_scenes"
for game in "$stage"/portal2 "$stage"/portal2_dlc*; do
    [ -f "$game/scenes/scenes.image" ] || continue
    echo "$game"
    DYLD_LIBRARY_PATH="$stage/bin" "$OUT/retail_scenes" "$stage/bin" "$game"
done
