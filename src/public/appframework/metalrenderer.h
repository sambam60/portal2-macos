#pragma once

#include "tier0/icommandline.h"
#include "tier1/strtools.h"

inline bool IsMetalRendererRequested()
{
#ifdef OSX
    const char *shader = CommandLine()->ParmValue("-shaderapi", "");
    return !Q_stricmp(shader, "shaderapimetal.dylib");
#else
    return false;
#endif
}
