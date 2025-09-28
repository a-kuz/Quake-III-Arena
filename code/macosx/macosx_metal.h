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

#ifndef __macosx_metal_h
#define __macosx_metal_h

#include "tr_local.h"

#ifdef __OBJC__
#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#import <QuartzCore/CAMetalLayer.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Metal renderer state
typedef struct {
    void *device;           // id<MTLDevice>
    void *commandQueue;     // id<MTLCommandQueue>
    void *library;          // id<MTLLibrary>
    void *layer;            // CAMetalLayer
    void *view;             // MTKView
    void *drawable;         // id<CAMetalDrawable>
    void *renderEncoder;    // id<MTLRenderCommandEncoder>
    void *commandBuffer;    // id<MTLCommandBuffer>
    
    // Render pipeline states
    void *basicPipelineState;
    void *texturePipelineState;
    void *lightmapPipelineState;
    
    // Buffers
    void *vertexBuffer;
    void *indexBuffer;
    void *uniformBuffer;
    
    // Current frame info
    int frameIndex;
    qboolean frameStarted;
    
    // Texture cache
    void *textureCache[MAX_DRAWIMAGES];
    
} metalState_t;

extern metalState_t metalState;

// Metal renderer interface functions
qboolean Metal_Init(void);
void Metal_Shutdown(void);
void Metal_BeginFrame(void);
void Metal_EndFrame(void);
void Metal_CreateWindow(int width, int height);
void Metal_DestroyWindow(void);

// Rendering functions
void Metal_DrawElements(int numIndexes, const glIndex_t *indexes);
void Metal_DrawStripElements(int numIndexes, const glIndex_t *indexes, void **outBaseIndex, int *outNumIndexes);
void Metal_BindTexture(int unit, int textureId);
void Metal_SetViewport(int x, int y, int width, int height);
void Metal_Clear(unsigned long bits);

// Texture functions
int Metal_CreateTexture(const byte *pic, int width, int height, qboolean mipmap, qboolean allowPicmip);
void Metal_DeleteTexture(int textureId);

// Shader functions
void Metal_LoadShaders(void);
void Metal_SetShader(shader_t *shader);

// Buffer functions
void Metal_UploadVertexData(const void *data, int size);
void Metal_UploadIndexData(const void *data, int size);

#ifdef __cplusplus
}
#endif

#endif // __macosx_metal_h