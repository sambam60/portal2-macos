#if defined(LINUX) || defined(_WIN32) || defined(USE_SDL)
#include "togl/linuxwin/glfuncs.h"
#endif
#if defined(OSX) && !defined(USE_SDL)
#include "togl/osx/glfuncs.h"
#endif

