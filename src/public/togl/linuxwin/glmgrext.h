//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// glmgrext.h
// helper file for extension testing and runtime importing of entry points
//
//===============================================================================

#pragma once

#ifdef OSX
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#elif defined(DX_TO_GL_ABSTRACTION)
#include <GL/gl.h>
#include <GL/glext.h>
#else
#error
#endif

#ifndef GL_EXT_framebuffer_sRGB
	#define GL_FRAMEBUFFER_SRGB_EXT                 0x8DB9
	#define GL_FRAMEBUFFER_SRGB_CAPABLE_EXT         0x8DBA
#endif

#ifndef ARB_texture_rg
	#define GL_COMPRESSED_RED                 0x8225
	#define GL_COMPRESSED_RG                  0x8226
	#define GL_RG                             0x8227
	#define GL_RG_INTEGER                     0x8228
	#define GL_R8                             0x8229
	#define GL_R16                            0x822A
	#define GL_RG8                            0x822B
	#define GL_RG16                           0x822C
	#define GL_R16F                           0x822D
	#define GL_R32F                           0x822E
	#define GL_RG16F                          0x822F
	#define GL_RG32F                          0x8230
	#define GL_R8I                            0x8231
	#define GL_R8UI                           0x8232
	#define GL_R16I                           0x8233
	#define GL_R16UI                          0x8234
	#define GL_R32I                           0x8235
	#define GL_R32UI                          0x8236
	#define GL_RG8I                           0x8237
	#define GL_RG8UI                          0x8238
	#define GL_RG16I                          0x8239
	#define GL_RG16UI                         0x823A
	#define GL_RG32I                          0x823B
	#define GL_RG32UI                         0x823C
#endif

#ifndef GL_EXT_bindable_uniform
	#define GL_UNIFORM_BUFFER_EXT             0x8DEE
#endif

// unpublished extension enums (thus the "X")

// from EXT_framebuffer_multisample_blit_scaled..
#define XGL_SCALED_RESOLVE_FASTEST_EXT 0x90BA
#define XGL_SCALED_RESOLVE_NICEST_EXT 0x90BB

#ifndef GL_TEXTURE_MINIMIZE_STORAGE_APPLE
#define GL_TEXTURE_MINIMIZE_STORAGE_APPLE  0x85B6
#endif

#ifndef GL_ALL_COMPLETED_NV
#define GL_ALL_COMPLETED_NV               0x84F2
#endif

#ifndef GL_MAP_READ_BIT
#define GL_MAP_READ_BIT                   0x0001
#endif

#ifndef GL_MAP_WRITE_BIT
#define GL_MAP_WRITE_BIT                  0x0002
#endif

#ifndef GL_MAP_INVALIDATE_RANGE_BIT
#define GL_MAP_INVALIDATE_RANGE_BIT       0x0004
#endif

#ifndef GL_MAP_INVALIDATE_BUFFER_BIT
#define GL_MAP_INVALIDATE_BUFFER_BIT      0x0008
#endif

#ifndef GL_MAP_FLUSH_EXPLICIT_BIT
#define GL_MAP_FLUSH_EXPLICIT_BIT         0x0010
#endif

#ifndef GL_MAP_UNSYNCHRONIZED_BIT
#define GL_MAP_UNSYNCHRONIZED_BIT         0x0020
#endif

// ARB_timer_query / ARB_debug_output: not in Apple's headers; the features are checked for at run time
#ifndef GL_TIMESTAMP
#define GL_TIMESTAMP                       0x8E28
#endif

#ifndef GL_DEBUG_SOURCE_API_ARB
#define GL_DEBUG_OUTPUT_SYNCHRONOUS_ARB         0x8242
#define GL_DEBUG_SOURCE_API_ARB                 0x8246
#define GL_DEBUG_SOURCE_WINDOW_SYSTEM_ARB       0x8247
#define GL_DEBUG_SOURCE_SHADER_COMPILER_ARB     0x8248
#define GL_DEBUG_SOURCE_THIRD_PARTY_ARB         0x8249
#define GL_DEBUG_SOURCE_APPLICATION_ARB         0x824A
#define GL_DEBUG_SOURCE_OTHER_ARB               0x824B
#define GL_DEBUG_TYPE_ERROR_ARB                 0x824C
#define GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR_ARB   0x824D
#define GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR_ARB    0x824E
#define GL_DEBUG_TYPE_PORTABILITY_ARB           0x824F
#define GL_DEBUG_TYPE_PERFORMANCE_ARB           0x8250
#define GL_DEBUG_TYPE_OTHER_ARB                 0x8251
#define GL_DEBUG_SEVERITY_HIGH_ARB              0x9146
#define GL_DEBUG_SEVERITY_MEDIUM_ARB            0x9147
#define GL_DEBUG_SEVERITY_LOW_ARB               0x9148
#endif

