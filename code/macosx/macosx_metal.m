/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#import "macosx_metal.h"
#import "macosx_local.h"

#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#import <QuartzCore/CAMetalLayer.h>
#import <AppKit/AppKit.h>

metalState_t metalState;

static const char* vertexShaderSource = R"(
#include <metal_stdlib>
using namespace metal;

struct VertexIn {
    float3 position [[attribute(0)]];
    float2 texcoord [[attribute(1)]];
    float4 color [[attribute(2)]];
};

struct VertexOut {
    float4 position [[position]];
    float2 texcoord;
    float4 color;
};

struct Uniforms {
    float4x4 modelViewProjectionMatrix;
};

vertex VertexOut vertex_main(VertexIn in [[stage_in]],
                            constant Uniforms& uniforms [[buffer(0)]]) {
    VertexOut out;
    out.position = uniforms.modelViewProjectionMatrix * float4(in.position, 1.0);
    out.texcoord = in.texcoord;
    out.color = in.color;
    return out;
}
)";

static const char* fragmentShaderSource = R"(
#include <metal_stdlib>
using namespace metal;

struct VertexOut {
    float4 position [[position]];
    float2 texcoord;
    float4 color;
};

fragment float4 fragment_main(VertexOut in [[stage_in]],
                             texture2d<float> colorTexture [[texture(0)]],
                             sampler colorSampler [[sampler(0)]]) {
    float4 color = colorTexture.sample(colorSampler, in.texcoord);
    return color * in.color;
}
)";

/*
====================
Metal_Init
====================
*/
qboolean Metal_Init(void) {
    Com_Memset(&metalState, 0, sizeof(metalState));
    
    // Get the default Metal device (Apple Silicon GPU)
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (!device) {
        Com_Printf("Metal: Failed to create Metal device\n");
        return qfalse;
    }
    
    metalState.device = (__bridge_retained void*)device;
    
    // Create command queue
    id<MTLCommandQueue> commandQueue = [device newCommandQueue];
    if (!commandQueue) {
        Com_Printf("Metal: Failed to create command queue\n");
        return qfalse;
    }
    
    metalState.commandQueue = (__bridge_retained void*)commandQueue;
    
    Com_Printf("Metal: Initialized successfully on device: %s\n", 
               [[device name] UTF8String]);
    
    return qtrue;
}

/*
====================
Metal_Shutdown
====================
*/
void Metal_Shutdown(void) {
    if (metalState.commandQueue) {
        CFRelease(metalState.commandQueue);
        metalState.commandQueue = NULL;
    }
    
    if (metalState.device) {
        CFRelease(metalState.device);
        metalState.device = NULL;
    }
    
    Com_Memset(&metalState, 0, sizeof(metalState));
}

/*
====================
Metal_LoadShaders
====================
*/
void Metal_LoadShaders(void) {
    id<MTLDevice> device = (__bridge id<MTLDevice>)metalState.device;
    
    NSString *shaderSource = [NSString stringWithFormat:@"%s\n%s", 
                             vertexShaderSource, fragmentShaderSource];
    
    NSError *error = nil;
    id<MTLLibrary> library = [device newLibraryWithSource:shaderSource
                                                  options:nil
                                                    error:&error];
    
    if (!library) {
        Com_Printf("Metal: Failed to create shader library: %s\n", 
                   [[error localizedDescription] UTF8String]);
        return;
    }
    
    metalState.library = (__bridge_retained void*)library;
    
    // Create vertex and fragment functions
    id<MTLFunction> vertexFunction = [library newFunctionWithName:@"vertex_main"];
    id<MTLFunction> fragmentFunction = [library newFunctionWithName:@"fragment_main"];
    
    // Create render pipeline descriptor
    MTLRenderPipelineDescriptor *pipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];
    pipelineDescriptor.label = @"Basic Pipeline";
    pipelineDescriptor.vertexFunction = vertexFunction;
    pipelineDescriptor.fragmentFunction = fragmentFunction;
    pipelineDescriptor.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
    
    // Create render pipeline state
    id<MTLRenderPipelineState> pipelineState = [device newRenderPipelineStateWithDescriptor:pipelineDescriptor
                                                                                       error:&error];
    
    if (!pipelineState) {
        Com_Printf("Metal: Failed to create pipeline state: %s\n", 
                   [[error localizedDescription] UTF8String]);
        return;
    }
    
    metalState.basicPipelineState = (__bridge_retained void*)pipelineState;
}

/*
====================
Metal_CreateWindow
====================
*/
void Metal_CreateWindow(int width, int height) {
    // Create MTKView
    NSRect frame = NSMakeRect(0, 0, width, height);
    MTKView *view = [[MTKView alloc] initWithFrame:frame 
                                            device:(__bridge id<MTLDevice>)metalState.device];
    
    view.colorPixelFormat = MTLPixelFormatBGRA8Unorm;
    view.clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
    
    metalState.view = (__bridge_retained void*)view;
    
    // Load shaders after creating the view
    Metal_LoadShaders();
}

/*
====================
Metal_DestroyWindow
====================
*/
void Metal_DestroyWindow(void) {
    if (metalState.view) {
        CFRelease(metalState.view);
        metalState.view = NULL;
    }
    
    if (metalState.library) {
        CFRelease(metalState.library);
        metalState.library = NULL;
    }
    
    if (metalState.basicPipelineState) {
        CFRelease(metalState.basicPipelineState);
        metalState.basicPipelineState = NULL;
    }
}

/*
====================
Metal_BeginFrame
====================
*/
void Metal_BeginFrame(void) {
    if (metalState.frameStarted) {
        return;
    }
    
    id<MTLCommandQueue> commandQueue = (__bridge id<MTLCommandQueue>)metalState.commandQueue;
    id<MTLCommandBuffer> commandBuffer = [commandQueue commandBuffer];
    
    metalState.commandBuffer = (__bridge_retained void*)commandBuffer;
    metalState.frameStarted = qtrue;
}

/*
====================
Metal_EndFrame
====================
*/
void Metal_EndFrame(void) {
    if (!metalState.frameStarted) {
        return;
    }
    
    id<MTLCommandBuffer> commandBuffer = (__bridge id<MTLCommandBuffer>)metalState.commandBuffer;
    
    if (metalState.drawable) {
        [commandBuffer presentDrawable:(__bridge id<CAMetalDrawable>)metalState.drawable];
        CFRelease(metalState.drawable);
        metalState.drawable = NULL;
    }
    
    [commandBuffer commit];
    
    CFRelease(metalState.commandBuffer);
    metalState.commandBuffer = NULL;
    metalState.frameStarted = qfalse;
    
    metalState.frameIndex++;
}

/*
====================
Metal_Clear
====================
*/
void Metal_Clear(unsigned long bits) {
    // Metal clears automatically based on MTKView configuration
    // Additional clearing logic can be implemented here if needed
}

/*
====================
Metal_SetViewport
====================
*/
void Metal_SetViewport(int x, int y, int width, int height) {
    // Viewport will be set when creating render pass
    // Store values for later use
}

/*
====================
Metal_DrawElements
====================
*/
void Metal_DrawElements(int numIndexes, const glIndex_t *indexes) {
    // Implementation for drawing indexed primitives
    // This would involve setting up render encoder, pipeline state, etc.
}

/*
====================
Metal_CreateTexture
====================
*/
int Metal_CreateTexture(const byte *pic, int width, int height, qboolean mipmap, qboolean allowPicmip) {
    id<MTLDevice> device = (__bridge id<MTLDevice>)metalState.device;
    
    MTLTextureDescriptor *textureDescriptor = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                                   width:width
                                                                                                  height:height
                                                                                               mipmapped:mipmap];
    
    id<MTLTexture> texture = [device newTextureWithDescriptor:textureDescriptor];
    
    if (!texture) {
        return 0;
    }
    
    // Upload texture data
    MTLRegion region = MTLRegionMake2D(0, 0, width, height);
    [texture replaceRegion:region mipmapLevel:0 withBytes:pic bytesPerRow:width * 4];
    
    // Store texture reference (simplified - would need proper texture management)
    static int textureId = 1;
    return textureId++;
}

/*
====================
Metal_DeleteTexture
====================
*/
void Metal_DeleteTexture(int textureId) {
    // Implementation for texture deletion
}

/*
====================
Metal_BindTexture
====================
*/
void Metal_BindTexture(int unit, int textureId) {
    // Implementation for texture binding
}