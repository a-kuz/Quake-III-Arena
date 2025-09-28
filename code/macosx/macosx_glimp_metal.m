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

// Metal-based replacement for OpenGL glimp functions on Apple Silicon

#import "macosx_metal.h"
#import "macosx_glimp.h"
#import "macosx_local.h"

#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#import <AppKit/AppKit.h>

// CVars for Metal renderer
cvar_t *r_metalRenderer;
cvar_t *r_metalDebug;
cvar_t *r_metalValidation;

/*
====================
GLimp_Init - Metal version
====================
*/
qboolean GLimp_Init_Metal(void) {
    Com_Printf("Initializing Metal renderer for Apple Silicon...\n");
    
    // Initialize Metal
    if (!Metal_Init()) {
        Com_Printf("GLimp_Init_Metal: Metal initialization failed\n");
        return qfalse;
    }
    
    // Create render window
    Metal_CreateWindow(glConfig.vidWidth, glConfig.vidHeight);
    
    // Set up renderer configuration
    glConfig.renderer_string = "Metal Apple Silicon";
    glConfig.vendor_string = "Apple";
    glConfig.version_string = "Metal 3.0";
    glConfig.extensions_string = "";
    
    // Configure capabilities
    glConfig.maxTextureSize = 16384;
    glConfig.maxActiveTextures = 16;
    glConfig.colorBits = 32;
    glConfig.depthBits = 24;
    glConfig.stencilBits = 8;
    
    // Hardware-specific optimizations for Apple Silicon
    glConfig.hardwareType = GLHW_GENERIC;
    glConfig.deviceSupportsGamma = qtrue;
    glConfig.textureCompression = TC_NONE;
    
    Com_Printf("Metal renderer initialized successfully\n");
    return qtrue;
}

/*
====================
GLimp_Shutdown - Metal version
====================
*/
void GLimp_Shutdown_Metal(void) {
    Metal_DestroyWindow();
    Metal_Shutdown();
}

/*
====================
GLimp_EndFrame - Metal version
====================
*/
void GLimp_EndFrame_Metal(void) {
    Metal_EndFrame();
}

/*
====================
GLimp_LogComment - Metal version
====================
*/
void GLimp_LogComment_Metal(char *comment) {
    if (r_metalDebug && r_metalDebug->integer) {
        Com_Printf("Metal: %s\n", comment);
    }
}

// Wrapper functions to bridge OpenGL calls to Metal

/*
====================
qglClear - Metal wrapper
====================
*/
void qglClear_Metal(GLbitfield mask) {
    Metal_Clear(mask);
}

/*
====================
qglViewport - Metal wrapper
====================
*/
void qglViewport_Metal(GLint x, GLint y, GLsizei width, GLsizei height) {
    Metal_SetViewport(x, y, width, height);
}

/*
====================
qglDrawElements - Metal wrapper
====================
*/
void qglDrawElements_Metal(GLenum mode, GLsizei count, GLenum type, const GLvoid *indices) {
    Metal_DrawElements(count, (const glIndex_t*)indices);
}

/*
====================
qglBindTexture - Metal wrapper
====================
*/
void qglBindTexture_Metal(GLenum target, GLuint texture) {
    Metal_BindTexture(0, texture);
}

/*
====================
qglTexImage2D - Metal wrapper
====================
*/
void qglTexImage2D_Metal(GLenum target, GLint level, GLint internalformat, 
                        GLsizei width, GLsizei height, GLint border, 
                        GLenum format, GLenum type, const GLvoid *pixels) {
    if (pixels && level == 0) {
        Metal_CreateTexture((const byte*)pixels, width, height, qfalse, qtrue);
    }
}

/*
====================
qglDeleteTextures - Metal wrapper
====================
*/
void qglDeleteTextures_Metal(GLsizei n, const GLuint *textures) {
    for (int i = 0; i < n; i++) {
        Metal_DeleteTexture(textures[i]);
    }
}

// Initialize Metal-specific CVars
void GLimp_InitMetal_CVars(void) {
    r_metalRenderer = Cvar_Get("r_metalRenderer", "1", CVAR_ARCHIVE | CVAR_LATCH);
    r_metalDebug = Cvar_Get("r_metalDebug", "0", CVAR_ARCHIVE);
    r_metalValidation = Cvar_Get("r_metalValidation", "0", CVAR_ARCHIVE);
}