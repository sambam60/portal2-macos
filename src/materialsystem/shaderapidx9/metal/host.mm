#include "d3d9metal.h"
#import <Metal/Metal.h>
#include <climits>
#include <SDL.h>
#include <SDL_metal.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdio>
#include <string>
#include <vector>

struct IDirect3D9;
namespace {
SDL_Window *window;
SDL_MetalView view;
std::vector<D3D9MetalDisplayMode> modes;

void *layer(void *, void *handle, uint32_t *width, uint32_t *height)
{
    auto *target = static_cast<SDL_Window *>(handle);
    if (!target) return nullptr;
    if (window != target || !view) {
        if (view) SDL_Metal_DestroyView(view);
        window = target;
        view = SDL_Metal_CreateView(window);
        if (!view) {
            std::fprintf(stderr, "SDL_Metal_CreateView failed: %s\n", SDL_GetError());
            return nullptr;
        }
    }
    int w, h;
    SDL_Metal_GetDrawableSize(window, &w, &h);
    *width = w;
    *height = h;
    return SDL_Metal_GetLayer(view);
}

void *allocate(void *, size_t size, size_t alignment)
{
    if (alignment > static_cast<size_t>(getpagesize())) return nullptr;
    void *ptr = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    return ptr == MAP_FAILED ? nullptr : ptr;
}

void release(void *, void *ptr, size_t size) { munmap(ptr, size); }
void nativeWait(void *) {}

std::string shaderCacheDirectory()
{
    NSFileManager *files = NSFileManager.defaultManager;
    NSURL *base = [files URLsForDirectory:NSCachesDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *cache = [(base ?: files.temporaryDirectory) URLByAppendingPathComponent:@"local.portal2.arm64.metal"
                                                                      isDirectory:YES];
    NSError *error = nil;
    if (![files createDirectoryAtURL:cache withIntermediateDirectories:YES attributes:nil error:&error])
        std::fprintf(stderr, "Metal shader cache unavailable: %s\n", error.localizedDescription.UTF8String);
    return cache.fileSystemRepresentation;
}
}

IDirect3D9 *CreateMetalD3D9()
{
    SDL_DisplayMode mode;
    if (modes.empty() && SDL_GetCurrentDisplayMode(0, &mode) == 0) {
        modes.push_back({unsigned(mode.w), unsigned(mode.h), unsigned(mode.refresh_rate)});
        for (int i = 0; i < SDL_GetNumDisplayModes(0); ++i) {
            if (SDL_GetDisplayMode(0, i, &mode) == 0)
                modes.push_back({unsigned(mode.w), unsigned(mode.h), unsigned(mode.refresh_rate)});
        }
    }
    D3D9MetalHost host{};
    host.size = sizeof(host);
    host.metal_layer = layer;
    host.alloc_app = allocate;
    host.free_app = release;
    host.blocking_begin = host.blocking_end = nativeWait;
    host.vendor_id = 0x106b;
    static const std::string cache = shaderCacheDirectory();
    host.cache_dir = cache.c_str();
    host.modes = modes.data();
    host.mode_count = static_cast<uint32_t>(modes.size());
    int status = d3d9metal_init(&host);
    if (status != D3D9METAL_OK && status != D3D9METAL_E_ALREADY) return nullptr;
    return static_cast<IDirect3D9 *>(d3d9metal_Direct3DCreate9(32));
}

unsigned MetalTextureBudget()
{
    static unsigned budget = static_cast<unsigned>(MIN(MTLCreateSystemDefaultDevice().recommendedMaxWorkingSetSize, static_cast<uint64_t>(INT_MAX)));
    return budget;
}

void ShutdownMetalView()
{
    if (view) SDL_Metal_DestroyView(view);
    view = nullptr;
    window = nullptr;
}
