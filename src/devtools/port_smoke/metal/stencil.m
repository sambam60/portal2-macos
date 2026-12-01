#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "mojoshader.h"

static id<MTLFunction> loadShader(id<MTLDevice> device, const char *name, const char *path)
{
    NSData *bytes = [NSData dataWithContentsOfFile:@(path)];
    if (!bytes.length) return nil;
    const MOJOSHADER_parseData *shader = MOJOSHADER_parse("metal", name, bytes.bytes,
        (unsigned)bytes.length, NULL, 0, NULL, 0, NULL, NULL, NULL);
    id<MTLFunction> function = nil;
    if (shader->error_count) {
        for (int i = 0; i < shader->error_count; ++i)
            fprintf(stderr, "%s: %s\n", name, shader->errors[i].error);
    } else {
        NSString *source = [@"#include <metal_stdlib>\n" stringByAppendingString:@(shader->output)];
        NSError *error = nil;
        id<MTLLibrary> lib = [device newLibraryWithSource:source options:nil error:&error];
        function = [lib newFunctionWithName:@(name)];
        if (!function) NSLog(@"%s: %@", name, error);
    }
    MOJOSHADER_freeParseData(shader);
    return function;
}

int main(int argc, char **argv)
{
    @autoreleasepool {
        if (argc != 3) return 2;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) { fprintf(stderr, "No Metal device available\n"); return 1; }
        MTLRenderPipelineDescriptor *pipeline = [MTLRenderPipelineDescriptor new];
        pipeline.vertexFunction = loadShader(device, "stencilVS", argv[1]);
        pipeline.fragmentFunction = loadShader(device, "stencilPS", argv[2]);
        if (!pipeline.vertexFunction || !pipeline.fragmentFunction) return 1;
        pipeline.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
        pipeline.stencilAttachmentPixelFormat = MTLPixelFormatStencil8;
        MTLVertexDescriptor *layout = [MTLVertexDescriptor vertexDescriptor];
        for (int i = 0; i < 2; ++i) {
            layout.attributes[i].format = MTLVertexFormatFloat4;
            layout.attributes[i].bufferIndex = 1;
            layout.attributes[i].offset = i * 4 * sizeof(float);
        }
        layout.layouts[1].stride = 8 * sizeof(float);
        pipeline.vertexDescriptor = layout;
        NSError *error = nil;
        id<MTLRenderPipelineState> state = [device newRenderPipelineStateWithDescriptor:pipeline error:&error];
        if (!state) { NSLog(@"Pipeline: %@", error); return 1; }

        enum { width = 32, height = 16 };
        MTLTextureDescriptor *desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:
            MTLPixelFormatRGBA8Unorm width:width height:height mipmapped:NO];
        desc.usage = MTLTextureUsageRenderTarget;
        desc.storageMode = MTLStorageModeShared;
        id<MTLTexture> color = [device newTextureWithDescriptor:desc];
        desc.pixelFormat = MTLPixelFormatStencil8;
        desc.storageMode = MTLStorageModePrivate;
        id<MTLTexture> stencil = [device newTextureWithDescriptor:desc];
        if (!color || !stencil) return 1;
        MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.colorAttachments[0].texture = color;
        pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
        pass.colorAttachments[0].loadAction = MTLLoadActionClear;
        pass.colorAttachments[0].storeAction = MTLStoreActionStore;
        pass.stencilAttachment.texture = stencil;
        pass.stencilAttachment.loadAction = MTLLoadActionClear;
        pass.stencilAttachment.clearStencil = 0;

        id<MTLCommandQueue> queue = [device newCommandQueue];
        id<MTLCommandBuffer> commands = [queue commandBuffer];
        id<MTLRenderCommandEncoder> encoder = [commands renderCommandEncoderWithDescriptor:pass];
        [encoder setRenderPipelineState:state];
        const float constants[] = {0, 1, 0, 0};
        [encoder setVertexBytes:constants length:sizeof(constants) atIndex:0];
        const uint16_t indices[] = {0, 1, 2};
        id<MTLBuffer> index = [device newBufferWithBytes:indices length:sizeof(indices) options:MTLResourceStorageModeShared];
        float vertices[][8] = {{-1,-1,0,1, 0,1,0,1}, {3,-1,0,1, 0,1,0,1}, {-1,3,0,1, 0,1,0,1}};
        for (int draw = 0; draw < 2; ++draw) {
            MTLStencilDescriptor *face = [MTLStencilDescriptor new];
            face.stencilCompareFunction = draw ? MTLCompareFunctionEqual : MTLCompareFunctionAlways;
            face.depthStencilPassOperation = draw ? MTLStencilOperationKeep : MTLStencilOperationReplace;
            MTLDepthStencilDescriptor *depth = [MTLDepthStencilDescriptor new];
            depth.frontFaceStencil = face;
            depth.backFaceStencil = face;
            [encoder setDepthStencilState:[device newDepthStencilStateWithDescriptor:depth]];
            [encoder setStencilReferenceValue:1];
            [encoder setScissorRect:(MTLScissorRect){0, 0, draw ? width : width / 2, height}];
            if (draw) {
                for (int i = 0; i < 3; ++i) { vertices[i][4] = 1; vertices[i][5] = 0; }
            }
            [encoder setVertexBytes:vertices length:sizeof(vertices) atIndex:1];
            [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:3 indexType:MTLIndexTypeUInt16
                indexBuffer:index indexBufferOffset:0];
        }
        [encoder endEncoding];
        [commands commit];
        [commands waitUntilCompleted];
        if (commands.status != MTLCommandBufferStatusCompleted) { NSLog(@"GPU: %@", commands.error); return 1; }
        uint8_t pixels[height][width][4];
        [color getBytes:pixels bytesPerRow:width * 4 fromRegion:MTLRegionMake2D(0, 0, width, height) mipmapLevel:0];
        for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
            uint8_t expected[] = {x < width / 2 ? 255 : 0, 0, 0, 255};
            if (memcmp(pixels[y][x], expected, 4)) {
                fprintf(stderr, "Stencil readback mismatch at (%d, %d)\n", x, y);
                return 1;
            }
        }
        printf("%s: retail stencil shaders passed all %d pixel comparisons\n", device.name.UTF8String, width * height);
        return 0;
    }
}
