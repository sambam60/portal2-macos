#!/bin/bash
# Builds and runs the arm64 window test (SDL window manager + togl Direct3D layer).
# Run from the source root after building appframework, togl and the foundation libraries.
# Opens a window for about three seconds.
set -e
SDK=$(xcrun --sdk macosx --show-sdk-path)
OUT=$(mktemp -d)
clang++ -arch arm64 -std=gnu++11 -w -O1 -g -fno-strict-aliasing -Wno-c++11-narrowing \
	-DGNUC -DPOSIX -D_POSIX -DCOMPILER_GCC -D_OSX -DOSX -DPLATFORM_64BITS -DNDEBUG -D_DLL_EXT=.dylib \
	-D_DARWIN_UNLIMITED_SELECT -DFD_SETSIZE=10240 \
	-DDX_TO_GL_ABSTRACTION -DUSE_SDL -DGL_GLEXT_PROTOTYPES \
	-Ithirdparty/sse2neon/x86shim -I"$SDK/usr/include/malloc" -I/opt/homebrew/include/SDL2 \
	-Icommon -Ipublic -Ipublic/tier0 -Ipublic/tier1 \
	devtools/port_smoke/wintest.cpp \
	lib/public/osx64/appframework.a lib/public/osx64/tier2.a lib/public/osx64/tier1.a \
	lib/public/osx64/mathlib.a lib/public/osx64/interfaces.a \
	../game/bin/libtogl.dylib ../game/bin/libtier0.dylib ../game/bin/libvstdlib.dylib \
	-L/opt/homebrew/lib -lSDL2 -liconv \
	-framework OpenGL -framework Cocoa -framework IOKit -framework Carbon \
	-o "$OUT/wintest"
DYLD_LIBRARY_PATH="$(cd ../game/bin && pwd)" "$OUT/wintest" "$@"
