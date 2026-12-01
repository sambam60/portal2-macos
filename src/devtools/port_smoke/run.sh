#!/bin/bash
# Builds and runs the arm64 foundation-library smoke test.
# Run from the source root after building tier0, tier1, mathlib, vstdlib and interfaces.
set -e
SDK=$(xcrun --sdk macosx --show-sdk-path)
OUT=$(mktemp -d)
clang++ -arch arm64 -std=gnu++11 -w -O1 -g -fno-strict-aliasing -Wno-c++11-narrowing \
	-DGNUC -DPOSIX -D_POSIX -DCOMPILER_GCC -D_OSX -DOSX -DPLATFORM_64BITS -DNDEBUG -D_DLL_EXT=.dylib \
	-D_DARWIN_UNLIMITED_SELECT -DFD_SETSIZE=10240 \
	-Ithirdparty/sse2neon/x86shim -I"$SDK/usr/include/malloc" -Icommon -Ipublic -Ipublic/tier0 -Ipublic/tier1 \
	devtools/port_smoke/smoke.cpp \
	lib/public/osx64/tier1.a lib/public/osx64/mathlib.a lib/public/osx64/interfaces.a \
	../game/bin/libtier0.dylib ../game/bin/libvstdlib.dylib -liconv -o "$OUT/smoke"
DYLD_LIBRARY_PATH="$(cd ../game/bin && pwd)" "$OUT/smoke"
