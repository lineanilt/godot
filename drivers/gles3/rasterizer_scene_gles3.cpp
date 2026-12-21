
/**************************************************************************/
/*  rasterizer_scene_gles3.cpp                                            */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include <atomic>

#include "rasterizer_scene_gles3.h"

#include "core/math/math_funcs.h"
#include "core/os/os.h"
#include "core/project_settings.h"
#include "gl43_effect_helpers.h"
#include "rasterizer_canvas_gles3.h"
#include "rasterizer_storage_gles3.h"
#include "shared_gl43_context.h"
#include "servers/camera/camera_feed.h"
#include "servers/gl43/gl43_server.h"
#include "servers/visual/visual_server_raster.h"

#if defined(WINDOWS_ENABLED)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(X11_ENABLED)
#include <dlfcn.h>
#endif

#ifndef GL_DOUBLE
#define GL_DOUBLE 0x140A
#endif
#ifndef GL_DOUBLE_VEC2
#define GL_DOUBLE_VEC2 0x8FFC
#endif
#ifndef GL_DOUBLE_VEC3
#define GL_DOUBLE_VEC3 0x8FFD
#endif
#ifndef GL_DOUBLE_VEC4
#define GL_DOUBLE_VEC4 0x8FFE
#endif
#ifndef GL_UNSIGNED_INT_VEC2
#define GL_UNSIGNED_INT_VEC2 0x8DC6
#endif
#ifndef GL_UNSIGNED_INT_VEC3
#define GL_UNSIGNED_INT_VEC3 0x8DC7
#endif
#ifndef GL_UNSIGNED_INT_VEC4
#define GL_UNSIGNED_INT_VEC4 0x8DC8
#endif
#ifndef GL_FLOAT_MAT2x3
#define GL_FLOAT_MAT2x3 0x8B65
#endif
#ifndef GL_FLOAT_MAT2x4
#define GL_FLOAT_MAT2x4 0x8B66
#endif
#ifndef GL_FLOAT_MAT3x2
#define GL_FLOAT_MAT3x2 0x8B67
#endif
#ifndef GL_FLOAT_MAT3x4
#define GL_FLOAT_MAT3x4 0x8B68
#endif
#ifndef GL_FLOAT_MAT4x2
#define GL_FLOAT_MAT4x2 0x8B69
#endif
#ifndef GL_FLOAT_MAT4x3
#define GL_FLOAT_MAT4x3 0x8B6A
#endif
#ifndef GL_DOUBLE_MAT2
#define GL_DOUBLE_MAT2 0x8F46
#endif
#ifndef GL_DOUBLE_MAT3
#define GL_DOUBLE_MAT3 0x8F47
#endif
#ifndef GL_DOUBLE_MAT4
#define GL_DOUBLE_MAT4 0x8F48
#endif
#ifndef GL_DOUBLE_MAT2x3
#define GL_DOUBLE_MAT2x3 0x8F49
#endif
#ifndef GL_DOUBLE_MAT2x4
#define GL_DOUBLE_MAT2x4 0x8F4A
#endif
#ifndef GL_DOUBLE_MAT3x2
#define GL_DOUBLE_MAT3x2 0x8F4B
#endif
#ifndef GL_DOUBLE_MAT3x4
#define GL_DOUBLE_MAT3x4 0x8F4C
#endif
#ifndef GL_DOUBLE_MAT4x2
#define GL_DOUBLE_MAT4x2 0x8F4D
#endif
#ifndef GL_DOUBLE_MAT4x3
#define GL_DOUBLE_MAT4x3 0x8F4E
#endif
#ifndef GL_TEXTURE_1D
#define GL_TEXTURE_1D 0x0DE0
#endif
#ifndef GL_TEXTURE_1D_ARRAY
#define GL_TEXTURE_1D_ARRAY 0x8C18
#endif
#ifndef GL_TEXTURE_RECTANGLE
#define GL_TEXTURE_RECTANGLE 0x84F5
#endif
#ifndef GL_TEXTURE_CUBE_MAP_ARRAY
#define GL_TEXTURE_CUBE_MAP_ARRAY 0x9009
#endif
#ifndef GL_TEXTURE_2D_MULTISAMPLE
#define GL_TEXTURE_2D_MULTISAMPLE 0x9100
#endif
#ifndef GL_TEXTURE_2D_MULTISAMPLE_ARRAY
#define GL_TEXTURE_2D_MULTISAMPLE_ARRAY 0x9102
#endif
#ifndef GL_SAMPLER_1D
#define GL_SAMPLER_1D 0x8B5D
#endif
#ifndef GL_SAMPLER_1D_SHADOW
#define GL_SAMPLER_1D_SHADOW 0x8B61
#endif
#ifndef GL_SAMPLER_2D_SHADOW
#define GL_SAMPLER_2D_SHADOW 0x8B62
#endif
#ifndef GL_SAMPLER_2D_RECT
#define GL_SAMPLER_2D_RECT 0x8B63
#endif
#ifndef GL_SAMPLER_2D_RECT_SHADOW
#define GL_SAMPLER_2D_RECT_SHADOW 0x8B64
#endif
#ifndef GL_SAMPLER_1D_ARRAY
#define GL_SAMPLER_1D_ARRAY 0x8DC0
#endif
#ifndef GL_SAMPLER_1D_ARRAY_SHADOW
#define GL_SAMPLER_1D_ARRAY_SHADOW 0x8DC3
#endif
#ifndef GL_SAMPLER_2D_ARRAY_SHADOW
#define GL_SAMPLER_2D_ARRAY_SHADOW 0x8DC4
#endif
#ifndef GL_SAMPLER_CUBE_SHADOW
#define GL_SAMPLER_CUBE_SHADOW 0x8DC5
#endif
#ifndef GL_INT_SAMPLER_1D
#define GL_INT_SAMPLER_1D 0x8DC9
#endif
#ifndef GL_INT_SAMPLER_3D
#define GL_INT_SAMPLER_3D 0x8DCB
#endif
#ifndef GL_INT_SAMPLER_CUBE
#define GL_INT_SAMPLER_CUBE 0x8DCC
#endif
#ifndef GL_INT_SAMPLER_1D_ARRAY
#define GL_INT_SAMPLER_1D_ARRAY 0x8DCE
#endif
#ifndef GL_INT_SAMPLER_2D_ARRAY
#define GL_INT_SAMPLER_2D_ARRAY 0x8DCF
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_1D
#define GL_UNSIGNED_INT_SAMPLER_1D 0x8DD1
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_3D
#define GL_UNSIGNED_INT_SAMPLER_3D 0x8DD3
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_CUBE
#define GL_UNSIGNED_INT_SAMPLER_CUBE 0x8DD4
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_1D_ARRAY
#define GL_UNSIGNED_INT_SAMPLER_1D_ARRAY 0x8DD6
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_2D_ARRAY
#define GL_UNSIGNED_INT_SAMPLER_2D_ARRAY 0x8DD7
#endif
#ifndef GL_SAMPLER_CUBE_MAP_ARRAY
#define GL_SAMPLER_CUBE_MAP_ARRAY 0x900C
#endif
#ifndef GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW
#define GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW 0x900D
#endif
#ifndef GL_INT_SAMPLER_CUBE_MAP_ARRAY
#define GL_INT_SAMPLER_CUBE_MAP_ARRAY 0x900E
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY
#define GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY 0x900F
#endif
#ifndef GL_SAMPLER_2D_MULTISAMPLE
#define GL_SAMPLER_2D_MULTISAMPLE 0x9108
#endif
#ifndef GL_INT_SAMPLER_2D_MULTISAMPLE
#define GL_INT_SAMPLER_2D_MULTISAMPLE 0x9109
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE
#define GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE 0x910A
#endif
#ifndef GL_SAMPLER_2D_MULTISAMPLE_ARRAY
#define GL_SAMPLER_2D_MULTISAMPLE_ARRAY 0x910B
#endif
#ifndef GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY
#define GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY 0x910C
#endif
#ifndef GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY
#define GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY 0x910D
#endif
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif
#ifndef GL_DRAW_FRAMEBUFFER_BINDING
#define GL_DRAW_FRAMEBUFFER_BINDING 0x8CA6
#endif
#ifndef GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE
#define GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE 0x8CD0
#endif
#ifndef GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME
#define GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME 0x8CD1
#endif
#ifndef GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL
#define GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL 0x8CD2
#endif
#ifndef GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE
#define GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE 0x8CD3
#endif
#ifndef GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER
#define GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER 0x8CD4
#endif
#ifndef GL_DRAW_BUFFER0
#define GL_DRAW_BUFFER0 0x8825
#endif
#ifndef GL_VERTEX_ARRAY_BINDING
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER_BINDING
#define GL_ELEMENT_ARRAY_BUFFER_BINDING 0x8895
#endif
#ifndef GL_VERTEX_ATTRIB_ARRAY_INTEGER
#define GL_VERTEX_ATTRIB_ARRAY_INTEGER 0x88FD
#endif
#ifndef GL_VERTEX_ATTRIB_ARRAY_DIVISOR
#define GL_VERTEX_ATTRIB_ARRAY_DIVISOR 0x88FE
#endif
#ifndef GL_CULL_FACE_MODE
#define GL_CULL_FACE_MODE 0x0B45
#endif
#ifndef GL_FRONT_FACE
#define GL_FRONT_FACE 0x0B46
#endif
#ifndef GL_DEPTH_FUNC
#define GL_DEPTH_FUNC 0x0B74
#endif
#ifndef GL_BLEND_SRC_RGB
#define GL_BLEND_SRC_RGB 0x80C9
#endif
#ifndef GL_BLEND_DST_RGB
#define GL_BLEND_DST_RGB 0x80C8
#endif
#ifndef GL_BLEND_SRC_ALPHA
#define GL_BLEND_SRC_ALPHA 0x80CB
#endif
#ifndef GL_BLEND_DST_ALPHA
#define GL_BLEND_DST_ALPHA 0x80CA
#endif
#ifndef GL_BLEND_EQUATION_RGB
#define GL_BLEND_EQUATION_RGB 0x8009
#endif
#ifndef GL_BLEND_EQUATION_ALPHA
#define GL_BLEND_EQUATION_ALPHA 0x883D
#endif
#ifndef GL_PATCH_VERTICES
#define GL_PATCH_VERTICES 0x8E72
#endif
#ifndef GL_PATCHES
#define GL_PATCHES 0x000E
#endif
#ifndef GL_CURRENT_VERTEX_ATTRIB
#define GL_CURRENT_VERTEX_ATTRIB 0x8626
#endif
#ifndef GL_TRANSFORM_FEEDBACK
#define GL_TRANSFORM_FEEDBACK 0x8E22
#endif
#ifndef GL_TRANSFORM_FEEDBACK_BUFFER
#define GL_TRANSFORM_FEEDBACK_BUFFER 0x8C8E
#endif
#ifndef GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN
#define GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN 0x8C88
#endif
#ifndef GL_QUERY_RESULT
#define GL_QUERY_RESULT 0x8866
#endif
#ifndef GL_RASTERIZER_DISCARD
#define GL_RASTERIZER_DISCARD 0x8C89
#endif
#ifndef GL_READ_WRITE
#define GL_READ_WRITE 0x88BA
#endif
#ifndef GL_SHADER_IMAGE_ACCESS_BARRIER_BIT
#define GL_SHADER_IMAGE_ACCESS_BARRIER_BIT 0x00000020
#endif
#ifndef GL_TEXTURE_FETCH_BARRIER_BIT
#define GL_TEXTURE_FETCH_BARRIER_BIT 0x00000008
#endif
#ifndef GL_TEXTURE_INTERNAL_FORMAT
#define GL_TEXTURE_INTERNAL_FORMAT 0x1003
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_RG8
#define GL_RG8 0x822B
#endif
#ifndef GL_R8
#define GL_R8 0x8229
#endif
#ifndef GL_RGB8
#define GL_RGB8 0x8051
#endif
#ifndef GL_SRGB8
#define GL_SRGB8 0x8C41
#endif
#ifndef GL_SRGB_ALPHA
#define GL_SRGB_ALPHA 0x8C42
#endif
#ifndef GL_SRGB8_ALPHA8
#define GL_SRGB8_ALPHA8 0x8C43
#endif
#ifndef GL_RG
#define GL_RG 0x8227
#endif

#ifndef APIENTRY
#define APIENTRY
#endif

struct GL43DoubleUniformProcs {
	typedef void(APIENTRY *PFN_UniformDv)(GLint location, GLsizei count, const GLdouble *value);
	typedef void(APIENTRY *PFN_UniformMatrixDv)(GLint location, GLsizei count, GLboolean transpose, const GLdouble *value);

	bool loaded = false;
	PFN_UniformDv u1dv = nullptr;
	PFN_UniformDv u2dv = nullptr;
	PFN_UniformDv u3dv = nullptr;
	PFN_UniformDv u4dv = nullptr;
	PFN_UniformMatrixDv m2dv = nullptr;
	PFN_UniformMatrixDv m3dv = nullptr;
	PFN_UniformMatrixDv m4dv = nullptr;
	PFN_UniformMatrixDv m2x3dv = nullptr;
	PFN_UniformMatrixDv m2x4dv = nullptr;
	PFN_UniformMatrixDv m3x2dv = nullptr;
	PFN_UniformMatrixDv m3x4dv = nullptr;
	PFN_UniformMatrixDv m4x2dv = nullptr;
	PFN_UniformMatrixDv m4x3dv = nullptr;

	void ensure_loaded() {
		if (loaded) {
			return;
		}
		loaded = true;
#ifdef GLES_OVER_GL
#if defined(WINDOWS_ENABLED)
		auto gp = [](const char *n) -> void * { return (void *)wglGetProcAddress(n); };
#elif defined(X11_ENABLED)
		static void *s_lib_gl = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
		if (!s_lib_gl) s_lib_gl = dlopen("libGL.so", RTLD_LAZY | RTLD_LOCAL);
		typedef void *(*GLXGetProc)(const unsigned char *);
		static GLXGetProc s_glx = s_lib_gl ? (GLXGetProc)dlsym(s_lib_gl, "glXGetProcAddressARB") : nullptr;
		if (!s_glx && s_lib_gl) s_glx = (GLXGetProc)dlsym(s_lib_gl, "glXGetProcAddress");
		auto gp = [](const char *n) -> void * { return s_glx ? s_glx((const unsigned char *)n) : nullptr; };
#else
		auto gp = [](const char *) -> void * { return nullptr; };
#endif
		u1dv = (PFN_UniformDv)gp("glUniform1dv");
		u2dv = (PFN_UniformDv)gp("glUniform2dv");
		u3dv = (PFN_UniformDv)gp("glUniform3dv");
		u4dv = (PFN_UniformDv)gp("glUniform4dv");
		m2dv = (PFN_UniformMatrixDv)gp("glUniformMatrix2dv");
		m3dv = (PFN_UniformMatrixDv)gp("glUniformMatrix3dv");
		m4dv = (PFN_UniformMatrixDv)gp("glUniformMatrix4dv");
		m2x3dv = (PFN_UniformMatrixDv)gp("glUniformMatrix2x3dv");
		m2x4dv = (PFN_UniformMatrixDv)gp("glUniformMatrix2x4dv");
		m3x2dv = (PFN_UniformMatrixDv)gp("glUniformMatrix3x2dv");
		m3x4dv = (PFN_UniformMatrixDv)gp("glUniformMatrix3x4dv");
		m4x2dv = (PFN_UniformMatrixDv)gp("glUniformMatrix4x2dv");
		m4x3dv = (PFN_UniformMatrixDv)gp("glUniformMatrix4x3dv");
#endif
	}
};

static GL43DoubleUniformProcs s_double_uniform_procs;

struct GL43ImageProcs {
	typedef void(APIENTRY *PFN_BindImageTexture)(GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format);
	typedef void(APIENTRY *PFN_MemoryBarrier)(GLbitfield barriers);

	bool loaded = false;
	PFN_BindImageTexture bind_image_texture = nullptr;
	PFN_MemoryBarrier memory_barrier = nullptr;

	void ensure_loaded() {
		if (loaded) {
			return;
		}
		loaded = true;
#ifdef GLES_OVER_GL
#if defined(WINDOWS_ENABLED)
		auto gp = [](const char *n) -> void * { return (void *)wglGetProcAddress(n); };
#elif defined(X11_ENABLED)
		static void *s_lib_gl = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
		if (!s_lib_gl) s_lib_gl = dlopen("libGL.so", RTLD_LAZY | RTLD_LOCAL);
		typedef void *(*GLXGetProc)(const unsigned char *);
		static GLXGetProc s_glx = s_lib_gl ? (GLXGetProc)dlsym(s_lib_gl, "glXGetProcAddressARB") : nullptr;
		if (!s_glx && s_lib_gl) s_glx = (GLXGetProc)dlsym(s_lib_gl, "glXGetProcAddress");
		auto gp = [](const char *n) -> void * { return s_glx ? s_glx((const unsigned char *)n) : nullptr; };
#else
		auto gp = [](const char *) -> void * { return nullptr; };
#endif
		bind_image_texture = (PFN_BindImageTexture)gp("glBindImageTexture");
		memory_barrier = (PFN_MemoryBarrier)gp("glMemoryBarrier");
#endif
	}
};

static GL43ImageProcs s_image_procs;

#ifndef GL_RGBA16F
#define GL_RGBA16F 0x881A
#endif
#ifndef GL_RGBA32F
#define GL_RGBA32F 0x8814
#endif
#ifndef GL_RGB16F
#define GL_RGB16F 0x881B
#endif
#ifndef GL_RGB32F
#define GL_RGB32F 0x8815
#endif
#ifndef GL_RG32F
#define GL_RG32F 0x8230
#endif
#ifndef GL_RG16F
#define GL_RG16F 0x822F
#endif
#ifndef GL_R11F_G11F_B10F
#define GL_R11F_G11F_B10F 0x8C3A
#endif
#ifndef GL_R32F
#define GL_R32F 0x822E
#endif
#ifndef GL_R16F
#define GL_R16F 0x822D
#endif
#ifndef GL_RGBA16
#define GL_RGBA16 0x805B
#endif
#ifndef GL_RGB10_A2
#define GL_RGB10_A2 0x8059
#endif
#ifndef GL_RG16
#define GL_RG16 0x822C
#endif
#ifndef GL_R16
#define GL_R16 0x822A
#endif
#ifndef GL_RGBA16_SNORM
#define GL_RGBA16_SNORM 0x8F9B
#endif
#ifndef GL_RGBA8_SNORM
#define GL_RGBA8_SNORM 0x8F97
#endif
#ifndef GL_RG16_SNORM
#define GL_RG16_SNORM 0x8F99
#endif
#ifndef GL_RG8_SNORM
#define GL_RG8_SNORM 0x8F95
#endif
#ifndef GL_R16_SNORM
#define GL_R16_SNORM 0x8F98
#endif
#ifndef GL_R8_SNORM
#define GL_R8_SNORM 0x8F94
#endif
#ifndef GL_RGBA32UI
#define GL_RGBA32UI 0x8D70
#endif
#ifndef GL_RGBA16UI
#define GL_RGBA16UI 0x8D76
#endif
#ifndef GL_RGB10_A2UI
#define GL_RGB10_A2UI 0x906F
#endif
#ifndef GL_RGBA8UI
#define GL_RGBA8UI 0x8D7C
#endif
#ifndef GL_RG32UI
#define GL_RG32UI 0x823C
#endif
#ifndef GL_RG16UI
#define GL_RG16UI 0x823A
#endif
#ifndef GL_RG8UI
#define GL_RG8UI 0x8238
#endif
#ifndef GL_R32UI
#define GL_R32UI 0x8236
#endif
#ifndef GL_R16UI
#define GL_R16UI 0x8234
#endif
#ifndef GL_R8UI
#define GL_R8UI 0x8232
#endif
#ifndef GL_RGBA32I
#define GL_RGBA32I 0x8D82
#endif
#ifndef GL_RGBA16I
#define GL_RGBA16I 0x8D88
#endif
#ifndef GL_RGBA8I
#define GL_RGBA8I 0x8D8E
#endif
#ifndef GL_RG32I
#define GL_RG32I 0x823B
#endif
#ifndef GL_RG16I
#define GL_RG16I 0x8239
#endif
#ifndef GL_RG8I
#define GL_RG8I 0x8237
#endif
#ifndef GL_R32I
#define GL_R32I 0x8235
#endif
#ifndef GL_R16I
#define GL_R16I 0x8233
#endif
#ifndef GL_R8I
#define GL_R8I 0x8231
#endif
#ifndef GL_COMPRESSED_RGB_BPTC_SIGNED_FLOAT
#define GL_COMPRESSED_RGB_BPTC_SIGNED_FLOAT 0x8E8E
#endif
#ifndef GL_COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT
#define GL_COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT 0x8E8F
#endif
#ifndef GL_FRAMEBUFFER_SRGB
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#endif
#ifndef GL_SHADER_STORAGE_BUFFER
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#endif
#ifndef GL_SHADER_STORAGE_BARRIER_BIT
#define GL_SHADER_STORAGE_BARRIER_BIT 0x00002000
#endif
#ifndef GL_BUFFER_UPDATE_BARRIER_BIT
#define GL_BUFFER_UPDATE_BARRIER_BIT 0x00000200
#endif
#ifndef GL_WRITE_ONLY
#define GL_WRITE_ONLY 0x88B9
#endif
#ifndef GL_TEXTURE_3D
#define GL_TEXTURE_3D 0x806F
#endif
#ifndef GL_TEXTURE_2D_ARRAY
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#endif
#ifndef GL_TEXTURE_CUBE_MAP
#define GL_TEXTURE_CUBE_MAP 0x8513
#endif
#ifndef GL_MAX_IMAGE_UNITS
#define GL_MAX_IMAGE_UNITS 0x8F38
#endif
#ifndef GL_MAX_TEXTURE_IMAGE_UNITS
#define GL_MAX_TEXTURE_IMAGE_UNITS 0x8872
#endif

struct RawComputeMaterialState {
	struct AutoSSBO {
		GLuint buffer = 0;
		int size_bytes = 0;
		uint32_t data_hash = 0;
	};
	const RasterizerStorageGLES3::Shader *shader_ptr = nullptr;
	uint32_t shader_version = 0;
	uint64_t dispatch_count = 0;
	Map<StringName, AutoSSBO> auto_ssbos;
};

static Map<uintptr_t, RawComputeMaterialState> s_raw_compute_material_states;

static GLenum _sanitize_raw_image_format(GLenum p_fmt, bool p_compressed) {
	if (p_compressed) {
		return 0;
	}
	switch (p_fmt) {
		case GL_RGBA:
		case GL_SRGB_ALPHA:
		case GL_SRGB8_ALPHA8:
			return GL_RGBA8;
		case GL_RG:
			return GL_RG8;
		case GL_RED:
			return GL_R8;
		case GL_RGBA32F:
		case GL_RGBA16F:
		case GL_RG32F:
		case GL_RG16F:
		case GL_R11F_G11F_B10F:
		case GL_R32F:
		case GL_R16F:
		case GL_RGBA16:
		case GL_RGB10_A2:
		case GL_RGBA8:
		case GL_RG16:
		case GL_RG8:
		case GL_R16:
		case GL_R8:
		case GL_RGBA16_SNORM:
		case GL_RGBA8_SNORM:
		case GL_RG16_SNORM:
		case GL_RG8_SNORM:
		case GL_R16_SNORM:
		case GL_R8_SNORM:
		case GL_RGBA32UI:
		case GL_RGBA16UI:
		case GL_RGB10_A2UI:
		case GL_RGBA8UI:
		case GL_RG32UI:
		case GL_RG16UI:
		case GL_RG8UI:
		case GL_R32UI:
		case GL_R16UI:
		case GL_R8UI:
		case GL_RGBA32I:
		case GL_RGBA16I:
		case GL_RGBA8I:
		case GL_RG32I:
		case GL_RG16I:
		case GL_RG8I:
		case GL_R32I:
		case GL_R16I:
		case GL_R8I:
			return p_fmt;
		default:
			return 0;
	}
}

struct RawImageConvertCache {
	struct Entry {
		GLuint src_tex = 0;
		GLuint dst_tex = 0;
		GLenum dst_fmt = 0;
		uint32_t src_version = 0;
		int width = 0;
		int height = 0;
		uint64_t last_frame = 0;
	};

	GLuint fbo = 0;
	GLuint vao = 0;
	GLuint program = 0;
	GLint src_loc = -1;
	Map<uint32_t, Entry> entries;

	bool ensure_program() {
		if (program != 0) {
			return true;
		}
		const char *vs_src =
#ifdef GLES_OVER_GL
				"#version 330 core\n"
#else
				"#version 300 es\n"
#endif
				"void main() {\n"
				"    vec2 pos = vec2((gl_VertexID == 1) ? 3.0 : -1.0, (gl_VertexID == 2) ? 3.0 : -1.0);\n"
				"    gl_Position = vec4(pos, 0.0, 1.0);\n"
				"}\n";
		const char *fs_src =
#ifdef GLES_OVER_GL
				"#version 330 core\n"
#else
				"#version 300 es\nprecision highp float;\n"
#endif
				"out vec4 frag_color;\n"
				"uniform sampler2D u_src;\n"
				"void main() {\n"
				"    frag_color = texelFetch(u_src, ivec2(gl_FragCoord.xy), 0);\n"
				"}\n";

		auto compile = [](GLenum t, const char *s) -> GLuint {
			GLuint sh = glCreateShader(t);
			glShaderSource(sh, 1, &s, nullptr);
			glCompileShader(sh);
			GLint ok = 0;
			glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
			if (!ok) {
				glDeleteShader(sh);
				return 0;
			}
			return sh;
		};
		GLuint vs = compile(GL_VERTEX_SHADER, vs_src);
		GLuint fs = compile(GL_FRAGMENT_SHADER, fs_src);
		if (!vs || !fs) {
			if (vs) glDeleteShader(vs);
			if (fs) glDeleteShader(fs);
			return false;
		}
		program = glCreateProgram();
		glAttachShader(program, vs);
		glAttachShader(program, fs);
		glLinkProgram(program);
		glDeleteShader(vs);
		glDeleteShader(fs);
		GLint ok = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &ok);
		if (!ok) {
			glDeleteProgram(program);
			program = 0;
			return false;
		}
		src_loc = glGetUniformLocation(program, "u_src");
		glGenFramebuffers(1, &fbo);
		glGenVertexArrays(1, &vao);
		return true;
	}

	GLuint get_converted_rgba(uint32_t p_rid_id, GLuint p_src_tex, GLenum p_src_fmt, int p_w, int p_h, uint32_t p_version, bool p_dynamic, uint64_t p_frame, GLenum &r_out_fmt) {
		if (!ensure_program() || p_src_tex == 0 || p_w <= 0 || p_h <= 0) {
			return 0;
		}

		GLenum dst_fmt = GL_RGBA8;
		GLenum data_type = GL_UNSIGNED_BYTE;
		if (p_src_fmt == GL_RGB32F) {
			dst_fmt = GL_RGBA32F;
			data_type = GL_FLOAT;
		} else if (p_src_fmt == GL_RGB16F || p_src_fmt == GL_COMPRESSED_RGB_BPTC_SIGNED_FLOAT || p_src_fmt == GL_COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT) {
			dst_fmt = GL_RGBA16F;
			data_type = GL_HALF_FLOAT;
		}
		r_out_fmt = dst_fmt;

		Entry *e = &entries[p_rid_id];

		bool need_realloc = (e->dst_tex == 0 || e->width != p_w || e->height != p_h || e->dst_fmt != dst_fmt);
		bool need_blit = need_realloc || (e->src_tex != p_src_tex) || (e->src_version != p_version) || (p_dynamic && e->last_frame != p_frame);

		if (!need_blit) {
			e->last_frame = p_frame;
			return e->dst_tex;
		}

		GLint prev_fbo = 0;
		GLint prev_vp[4] = { 0, 0, 0, 0 };
		GLint prev_vao = 0;
		GLint prev_prog = 0;
		GLint prev_active_tex = GL_TEXTURE0;
		GLboolean prev_blend = glIsEnabled(GL_BLEND);
		GLboolean prev_depth = glIsEnabled(GL_DEPTH_TEST);
		GLboolean prev_cull = glIsEnabled(GL_CULL_FACE);
		GLboolean prev_scissor = glIsEnabled(GL_SCISSOR_TEST);
		GLboolean prev_srgb = glIsEnabled(GL_FRAMEBUFFER_SRGB);
		GLboolean prev_depth_mask = GL_TRUE;
		GLboolean prev_color_mask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };

		glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
		glGetIntegerv(GL_VIEWPORT, prev_vp);
		glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prev_vao);
		glGetIntegerv(GL_CURRENT_PROGRAM, &prev_prog);
		glGetIntegerv(GL_ACTIVE_TEXTURE, &prev_active_tex);
		glGetBooleanv(GL_DEPTH_WRITEMASK, &prev_depth_mask);
		glGetBooleanv(GL_COLOR_WRITEMASK, prev_color_mask);

		if (need_realloc) {
			if (e->dst_tex == 0) {
				glGenTextures(1, &e->dst_tex);
			}
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, e->dst_tex);
			glTexImage2D(GL_TEXTURE_2D, 0, dst_fmt, p_w, p_h, 0, GL_RGBA, data_type, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		}

		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, e->dst_tex, 0);
		GLenum db = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &db);
		glViewport(0, 0, p_w, p_h);

		glDisable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_CULL_FACE);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_FRAMEBUFFER_SRGB);
		glDepthMask(GL_FALSE);
		glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

		glUseProgram(program);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, p_src_tex);
		if (src_loc >= 0) {
			glUniform1i(src_loc, 0);
		}
		glBindVertexArray(vao);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glBindTexture(GL_TEXTURE_2D, 0);

		glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);
		glViewport(prev_vp[0], prev_vp[1], prev_vp[2], prev_vp[3]);
		glBindVertexArray((GLuint)prev_vao);
		glUseProgram((GLuint)prev_prog);
		glActiveTexture((GLenum)prev_active_tex);
		glDepthMask(prev_depth_mask);
		glColorMask(prev_color_mask[0], prev_color_mask[1], prev_color_mask[2], prev_color_mask[3]);
		if (prev_blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
		if (prev_depth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
		if (prev_cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
		if (prev_scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
		if (prev_srgb) glEnable(GL_FRAMEBUFFER_SRGB); else glDisable(GL_FRAMEBUFFER_SRGB);

		e->src_tex = p_src_tex;
		e->dst_fmt = dst_fmt;
		e->src_version = p_version;
		e->width = p_w;
		e->height = p_h;
		e->last_frame = p_frame;
		return e->dst_tex;
	}

	void cleanup() {
		for (Map<uint32_t, Entry>::Element *E = entries.front(); E; E = E->next()) {
			if (E->get().dst_tex) {
				glDeleteTextures(1, &E->get().dst_tex);
			}
		}
		entries.clear();
		if (fbo) { glDeleteFramebuffers(1, &fbo); fbo = 0; }
		if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
		if (program) { glDeleteProgram(program); program = 0; }
		src_loc = -1;
	}
};

static RawImageConvertCache s_raw_image_convert_cache;

struct RawGL43GraphicsBridge {
	struct AttribSnap {
		GLint enabled = 0;
		GLint vbo = 0;
		GLint size = 4;
		GLint type = GL_FLOAT;
		GLint normalized = 0;
		GLint is_int = 0;
		GLint stride = 0;
		GLint divisor = 0;
		void *ptr = nullptr;
		GLfloat current_val[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	};
	struct FBOAttachSnap {
		GLint type = GL_NONE;
		GLint name = 0;
		GLint level = 0;
		GLint layer = 0;
		GLint face = 0;
	};

	GLuint fbo = 0;
	GLuint vao = 0;

	GLint src_fbo = 0;
	GLint src_vao = 0;
	GLint ibo = 0;
	GLint viewport[4] = { 0, 0, 0, 0 };
	GLboolean scissor_test = GL_FALSE;
	GLint scissor_box[4] = { 0, 0, 0, 0 };
	GLboolean depth_test = GL_FALSE;
	GLboolean depth_mask = GL_TRUE;
	GLint depth_func = GL_LESS;
	GLboolean cull_face = GL_FALSE;
	GLint cull_mode = GL_BACK;
	GLint front_face = GL_CCW;
	GLboolean blend = GL_FALSE;
	GLint blend_src_rgb = GL_ONE, blend_dst_rgb = GL_ZERO;
	GLint blend_src_a = GL_ONE, blend_dst_a = GL_ZERO;
	GLint blend_eq_rgb = GL_FUNC_ADD, blend_eq_a = GL_FUNC_ADD;
	GLboolean color_mask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };

	FBOAttachSnap color_attach[7];
	FBOAttachSnap depth_attach;
	GLenum draw_buffers[7] = {};
	int num_draw_buffers = 0;
	AttribSnap attribs[16];

	void capture_main_context() {
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &src_fbo);
		glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &src_vao);
		glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &ibo);
		glGetIntegerv(GL_VIEWPORT, viewport);
		scissor_test = glIsEnabled(GL_SCISSOR_TEST);
		if (scissor_test) glGetIntegerv(GL_SCISSOR_BOX, scissor_box);
		depth_test = glIsEnabled(GL_DEPTH_TEST);
		glGetBooleanv(GL_DEPTH_WRITEMASK, &depth_mask);
		glGetIntegerv(GL_DEPTH_FUNC, &depth_func);
		cull_face = glIsEnabled(GL_CULL_FACE);
		glGetIntegerv(GL_CULL_FACE_MODE, &cull_mode);
		glGetIntegerv(GL_FRONT_FACE, &front_face);
		blend = glIsEnabled(GL_BLEND);
		glGetIntegerv(GL_BLEND_SRC_RGB, &blend_src_rgb);
		glGetIntegerv(GL_BLEND_DST_RGB, &blend_dst_rgb);
		glGetIntegerv(GL_BLEND_SRC_ALPHA, &blend_src_a);
		glGetIntegerv(GL_BLEND_DST_ALPHA, &blend_dst_a);
		glGetIntegerv(GL_BLEND_EQUATION_RGB, &blend_eq_rgb);
		glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &blend_eq_a);
		glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);

		auto snap_attach = [](GLenum p_att, FBOAttachSnap &r_out) {
			r_out = FBOAttachSnap();
			glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, p_att, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &r_out.type);
			if (r_out.type != GL_NONE) {
				glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, p_att, GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &r_out.name);
				if (r_out.type == GL_TEXTURE) {
					glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, p_att, GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LEVEL, &r_out.level);
					glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, p_att, GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_CUBE_MAP_FACE, &r_out.face);
					glGetFramebufferAttachmentParameteriv(GL_DRAW_FRAMEBUFFER, p_att, GL_FRAMEBUFFER_ATTACHMENT_TEXTURE_LAYER, &r_out.layer);
				}
			}
		};

		num_draw_buffers = 0;
		for (int i = 0; i < 7; i++) {
			snap_attach(GL_COLOR_ATTACHMENT0 + i, color_attach[i]);
			GLint db = GL_NONE;
			glGetIntegerv(GL_DRAW_BUFFER0 + i, &db);
			draw_buffers[i] = (GLenum)db;
			if (db != GL_NONE) {
				num_draw_buffers = i + 1;
			}
		}
		snap_attach(GL_DEPTH_ATTACHMENT, depth_attach);

		for (int i = 0; i < 16; i++) {
			AttribSnap &a = attribs[i];
			glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &a.enabled);
			if (a.enabled) {
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &a.vbo);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_SIZE, &a.size);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_TYPE, &a.type);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &a.normalized);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_INTEGER, &a.is_int);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &a.stride);
				glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_DIVISOR, &a.divisor);
				glGetVertexAttribPointerv(i, GL_VERTEX_ATTRIB_ARRAY_POINTER, &a.ptr);
			} else {
				glGetVertexAttribfv(i, GL_CURRENT_VERTEX_ATTRIB, a.current_val);
			}
		}
	}

	bool apply_on_gl43(bool p_bind_vao = true) {
		if (src_fbo == 0) {
			return false;
		}
		if (fbo == 0) glGenFramebuffers(1, &fbo);
		if (vao == 0) glGenVertexArrays(1, &vao);

		glBindFramebuffer(GL_FRAMEBUFFER, fbo);
		auto bind_attach = [](GLenum p_att, const FBOAttachSnap &s) {
			if (s.type == GL_RENDERBUFFER && s.name != 0) {
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, p_att, GL_RENDERBUFFER, (GLuint)s.name);
			} else if (s.type == GL_TEXTURE && s.name != 0) {
				if (s.layer > 0) {
					glFramebufferTextureLayer(GL_FRAMEBUFFER, p_att, (GLuint)s.name, s.level, s.layer);
				} else {
					GLenum target = (s.face != 0) ? (GLenum)s.face : GL_TEXTURE_2D;
					glFramebufferTexture2D(GL_FRAMEBUFFER, p_att, target, (GLuint)s.name, s.level);
				}
			} else {
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, p_att, GL_RENDERBUFFER, 0);
			}
		};

		for (int i = 0; i < 7; i++) {
			bind_attach(GL_COLOR_ATTACHMENT0 + i, color_attach[i]);
		}
		bind_attach(GL_DEPTH_ATTACHMENT, depth_attach);

		if (num_draw_buffers > 0) {
			glDrawBuffers(num_draw_buffers, draw_buffers);
		} else {
			glDrawBuffers(0, nullptr);
		}

		glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
		if (scissor_test) {
			glEnable(GL_SCISSOR_TEST);
			glScissor(scissor_box[0], scissor_box[1], scissor_box[2], scissor_box[3]);
		} else {
			glDisable(GL_SCISSOR_TEST);
		}
		if (depth_test) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
		glDepthMask(depth_mask);
		glDepthFunc((GLenum)depth_func);
		if (cull_face) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
		glCullFace((GLenum)cull_mode);
		glFrontFace((GLenum)front_face);
		if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
		glBlendFuncSeparate((GLenum)blend_src_rgb, (GLenum)blend_dst_rgb, (GLenum)blend_src_a, (GLenum)blend_dst_a);
		glBlendEquationSeparate((GLenum)blend_eq_rgb, (GLenum)blend_eq_a);
		glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
		glDisable(GL_FRAMEBUFFER_SRGB);

		if (p_bind_vao) {
			glBindVertexArray(vao);
			for (int i = 0; i < 16; i++) {
				const AttribSnap &a = attribs[i];
				if (a.enabled && a.vbo != 0) {
					glBindBuffer(GL_ARRAY_BUFFER, (GLuint)a.vbo);
					glEnableVertexAttribArray((GLuint)i);
					if (a.is_int) {
						glVertexAttribIPointer((GLuint)i, a.size, (GLenum)a.type, a.stride, a.ptr);
					} else {
						glVertexAttribPointer((GLuint)i, a.size, (GLenum)a.type, (GLboolean)a.normalized, a.stride, a.ptr);
					}
					glVertexAttribDivisor((GLuint)i, (GLuint)a.divisor);
				} else {
					glDisableVertexAttribArray((GLuint)i);
					glVertexAttrib4fv((GLuint)i, a.current_val);
				}
			}
			glBindBuffer(GL_ARRAY_BUFFER, 0);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)ibo);
		}
		return true;
	}

	void cleanup() {
		if (fbo) { glDeleteFramebuffers(1, &fbo); fbo = 0; }
		if (vao) { glDeleteVertexArrays(1, &vao); vao = 0; }
	}
};

static RawGL43GraphicsBridge s_raw_gl43_bridge;

struct TessFeedbackKey {
	uintptr_t inst = 0;
	uintptr_t geom = 0;
	bool operator<(const TessFeedbackKey &p_o) const {
		if (inst != p_o.inst) return inst < p_o.inst;
		return geom < p_o.geom;
	}
};

struct TessFeedbackRecord {
	GLuint tf_id = 0;
	GLuint tf_vbo = 0;
	GLuint gl43_vao = 0;
	GLuint main_vao = 0;
	GLuint query_id = 0;
	uint32_t vbo_bytes = 0;
	uintptr_t source_material = 0;
	uint32_t source_version = 0;
	uint64_t last_frame = 0;
	GLenum tf_prim = GL_TRIANGLES;
	uint32_t stride = 0;
	Vector<RasterizerStorageGLES3::Shader::RawTFAttr> attribs;
	bool has_captured = false;
	bool query_pending = false;
	bool main_vao_dirty = true;
	bool gl43_vao_dirty = true;
	GLsizei captured_vertices = 0;

	static int verts_per_prim(GLenum p_prim) {
		if (p_prim == GL_POINTS) return 1;
		if (p_prim == GL_LINES) return 2;
		return 3;
	}

	void configure_vao_attributes() const {
		for (int i = 0; i < 6; i++) {
			glDisableVertexAttribArray((GLuint)i);
		}
		glVertexAttrib4f(VS::ARRAY_NORMAL, 0.0f, 1.0f, 0.0f, 0.0f);
		glVertexAttrib4f(VS::ARRAY_TANGENT, 1.0f, 0.0f, 0.0f, 1.0f);
		glVertexAttrib4f(VS::ARRAY_COLOR, 1.0f, 1.0f, 1.0f, 1.0f);
		glVertexAttrib4f(VS::ARRAY_TEX_UV, 0.0f, 0.0f, 0.0f, 1.0f);
		glVertexAttrib4f(VS::ARRAY_TEX_UV2, 0.0f, 0.0f, 0.0f, 1.0f);

		glBindBuffer(GL_ARRAY_BUFFER, tf_vbo);
		for (int i = 0; i < attribs.size(); i++) {
			const RasterizerStorageGLES3::Shader::RawTFAttr &a = attribs[i];
			glEnableVertexAttribArray(a.attrib_index);
			glVertexAttribPointer(a.attrib_index, a.components, GL_FLOAT, GL_FALSE, (GLsizei)stride, CAST_INT_TO_UCHAR_PTR(a.offset));
		}
		glBindBuffer(GL_ARRAY_BUFFER, 0);
	}

	void bind_gl43_vao() {
		if (gl43_vao == 0) {
			glGenVertexArrays(1, &gl43_vao);
			gl43_vao_dirty = true;
		}
		glBindVertexArray(gl43_vao);
		if (gl43_vao_dirty) {
			configure_vao_attributes();
			gl43_vao_dirty = false;
		}
	}

	void bind_main_vao() {
		if (main_vao == 0) {
			glGenVertexArrays(1, &main_vao);
			main_vao_dirty = true;
		}
		glBindVertexArray(main_vao);
		if (main_vao_dirty) {
			configure_vao_attributes();
			main_vao_dirty = false;
		}
	}

	GLsizei resolve_vertex_count() {
		if (query_pending && query_id != 0) {
			SharedGL43Context::ScopedScope gl43;
			if (gl43.is_active()) {
				GLuint prims = 0;
				glGetQueryObjectuiv(query_id, GL_QUERY_RESULT, &prims);
				captured_vertices = (GLsizei)prims * verts_per_prim(tf_prim);
			}
			query_pending = false;
		}
		return captured_vertices;
	}
};

static Map<TessFeedbackKey, TessFeedbackRecord> s_tess_feedback_cache;

static TessFeedbackRecord *_find_active_tess_feedback(const RasterizerScene::InstanceBase *p_inst, const RasterizerStorageGLES3::Geometry *p_geom, uintptr_t p_mat, uint64_t p_frame) {
	TessFeedbackKey key;
	key.inst = (uintptr_t)p_inst;
	key.geom = (uintptr_t)p_geom;
	Map<TessFeedbackKey, TessFeedbackRecord>::Element *E = s_tess_feedback_cache.find(key);
	if (!E) return nullptr;
	TessFeedbackRecord &rec = E->get();
	if (!rec.has_captured || rec.source_material == p_mat || rec.tf_vbo == 0 || rec.last_frame + 1 < p_frame) {
		return nullptr;
	}
	return &rec;
}

extern std::atomic<int> vs_force_sync_shader_compile;

namespace {
struct ScopedForceSyncShaderCompile {
	bool active;
	explicit ScopedForceSyncShaderCompile(bool p_enable) :
			active(p_enable) {
		if (active) {
			vs_force_sync_shader_compile.fetch_add(1, std::memory_order_relaxed);
		}
	}
	~ScopedForceSyncShaderCompile() {
		if (active) {
			vs_force_sync_shader_compile.fetch_sub(1, std::memory_order_relaxed);
		}
	}
};
} // namespace


#ifndef GLES_OVER_GL
#define glClearDepth glClearDepthf
#endif

const GLenum RasterizerSceneGLES3::_cube_side_enum[6] = {

	GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
	GL_TEXTURE_CUBE_MAP_POSITIVE_X,
	GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
	GL_TEXTURE_CUBE_MAP_POSITIVE_Y,
	GL_TEXTURE_CUBE_MAP_NEGATIVE_Z,
	GL_TEXTURE_CUBE_MAP_POSITIVE_Z,

};

void RasterizerSceneGLES3::store_transform(const Transform &p_mtx, float *p_array) {
	p_array[0] = p_mtx.basis.elements[0][0];
	p_array[1] = p_mtx.basis.elements[1][0];
	p_array[2] = p_mtx.basis.elements[2][0];
	p_array[3] = 0;
	p_array[4] = p_mtx.basis.elements[0][1];
	p_array[5] = p_mtx.basis.elements[1][1];
	p_array[6] = p_mtx.basis.elements[2][1];
	p_array[7] = 0;
	p_array[8] = p_mtx.basis.elements[0][2];
	p_array[9] = p_mtx.basis.elements[1][2];
	p_array[10] = p_mtx.basis.elements[2][2];
	p_array[11] = 0;
	p_array[12] = p_mtx.origin.x;
	p_array[13] = p_mtx.origin.y;
	p_array[14] = p_mtx.origin.z;
	p_array[15] = 1;
}

void RasterizerSceneGLES3::store_camera(const CameraMatrix &p_mtx, float *p_array) {
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) {
			p_array[i * 4 + j] = p_mtx.matrix[i][j];
		}
	}
}

void RasterizerSceneGLES3::_configure_shadow_depth_texture(GLuint p_depth_tex, GLenum p_compare_func) {
	if (!p_depth_tex) {
		return;
	}
	glBindTexture(GL_TEXTURE_2D, p_depth_tex);
	if (shadow_filter_mode == SHADOW_FILTER_PCSS) {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
	} else {
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, p_compare_func);
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void RasterizerSceneGLES3::_update_shadow_map_filter_modes() {
	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	if (directional_shadow.depth) {
		_configure_shadow_depth_texture(directional_shadow.depth, GL_LESS);
	}
	List<RID> atlases;
	shadow_atlas_owner.get_owned_list(&atlases);
	for (List<RID>::Element *E = atlases.front(); E; E = E->next()) {
		ShadowAtlas *sa = shadow_atlas_owner.getornull(E->get());
		if (sa && sa->depth) {
			_configure_shadow_depth_texture(sa->depth, GL_LESS);
		}
	}
	glBindTexture(GL_TEXTURE_2D, 0);
}

void RasterizerSceneGLES3::directional_shadow_create() {
	if (directional_shadow.fbo) {
		// Erase existing directional shadow texture to recreate it.
		glDeleteTextures(1, &directional_shadow.depth);
		glDeleteFramebuffers(1, &directional_shadow.fbo);

		directional_shadow.depth = 0;
		directional_shadow.fbo = 0;
	}

	directional_shadow.light_count = 0;

	directional_shadow.size = directional_shadow_size;
	directional_shadow.use_16_bits = directional_shadow_16_bits;
	glGenFramebuffers(1, &directional_shadow.fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, directional_shadow.fbo);
	glGenTextures(1, &directional_shadow.depth);
	glBindTexture(GL_TEXTURE_2D, directional_shadow.depth);
	glTexImage2D(GL_TEXTURE_2D, 0, directional_shadow.use_16_bits ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24, directional_shadow.size, directional_shadow.size, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
	_configure_shadow_depth_texture(directional_shadow.depth, GL_LESS);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, directional_shadow.depth, 0);
	GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		ERR_PRINT("Directional shadow framebuffer status invalid");
	}
}

/* SHADOW ATLAS API */

RID RasterizerSceneGLES3::shadow_atlas_create() {
	ShadowAtlas *shadow_atlas = memnew(ShadowAtlas);
	shadow_atlas->fbo = 0;
	shadow_atlas->depth = 0;
	shadow_atlas->size = 0;
	shadow_atlas->use_16_bits = true;
	shadow_atlas->smallest_subdiv = 0;

	for (int i = 0; i < 4; i++) {
		shadow_atlas->size_order[i] = i;
	}

	return shadow_atlas_owner.make_rid(shadow_atlas);
}

void RasterizerSceneGLES3::shadow_atlas_set_size(RID p_atlas, int p_size, bool p_16_bits) {
	ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_atlas);
	ERR_FAIL_COND(!shadow_atlas);
	ERR_FAIL_COND(p_size < 0);

	p_size = next_power_of_2(p_size);

	if (p_size == shadow_atlas->size && p_16_bits == shadow_atlas->use_16_bits) {
		return;
	}

	// erasing atlas
	if (shadow_atlas->fbo) {
		glDeleteTextures(1, &shadow_atlas->depth);
		glDeleteFramebuffers(1, &shadow_atlas->fbo);

		shadow_atlas->depth = 0;
		shadow_atlas->fbo = 0;
	}
	for (int i = 0; i < 4; i++) {
		//clear subdivisions
		shadow_atlas->quadrants[i].shadows.resize(0);
		shadow_atlas->quadrants[i].shadows.resize(1 << shadow_atlas->quadrants[i].subdivision);
	}

	//erase shadow atlas reference from lights
	for (Map<RID, uint32_t>::Element *E = shadow_atlas->shadow_owners.front(); E; E = E->next()) {
		LightInstance *li = light_instance_owner.getornull(E->key());
		ERR_CONTINUE(!li);
		li->shadow_atlases.erase(p_atlas);
	}

	//clear owners
	shadow_atlas->shadow_owners.clear();

	shadow_atlas->size = p_size;
	shadow_atlas->use_16_bits = p_16_bits;

	if (shadow_atlas->size) {
		glGenFramebuffers(1, &shadow_atlas->fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, shadow_atlas->fbo);

		// Create a texture for storing the depth
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glGenTextures(1, &shadow_atlas->depth);
		glBindTexture(GL_TEXTURE_2D, shadow_atlas->depth);
		glTexImage2D(GL_TEXTURE_2D, 0, shadow_atlas->use_16_bits ? GL_DEPTH_COMPONENT16 : GL_DEPTH_COMPONENT24, shadow_atlas->size, shadow_atlas->size, 0,
				GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);

		_configure_shadow_depth_texture(shadow_atlas->depth, GL_LESS);

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
				GL_TEXTURE_2D, shadow_atlas->depth, 0);

		glViewport(0, 0, shadow_atlas->size, shadow_atlas->size);
		glClearDepth(0.0f);
		glClear(GL_DEPTH_BUFFER_BIT);

		glBindFramebuffer(GL_FRAMEBUFFER, 0);
	}
}

void RasterizerSceneGLES3::shadow_atlas_set_quadrant_subdivision(RID p_atlas, int p_quadrant, int p_subdivision) {
	ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_atlas);
	ERR_FAIL_COND(!shadow_atlas);
	ERR_FAIL_INDEX(p_quadrant, 4);
	ERR_FAIL_INDEX(p_subdivision, 16384);

	uint32_t subdiv = next_power_of_2(p_subdivision);
	if (subdiv & 0xaaaaaaaa) { //sqrt(subdiv) must be integer
		subdiv <<= 1;
	}

	subdiv = int(Math::sqrt((float)subdiv));

	//obtain the number that will be x*x

	if (shadow_atlas->quadrants[p_quadrant].subdivision == subdiv) {
		return;
	}

	//erase all data from quadrant
	for (int i = 0; i < shadow_atlas->quadrants[p_quadrant].shadows.size(); i++) {
		if (shadow_atlas->quadrants[p_quadrant].shadows[i].owner.is_valid()) {
			shadow_atlas->shadow_owners.erase(shadow_atlas->quadrants[p_quadrant].shadows[i].owner);
			LightInstance *li = light_instance_owner.getornull(shadow_atlas->quadrants[p_quadrant].shadows[i].owner);
			ERR_CONTINUE(!li);
			li->shadow_atlases.erase(p_atlas);
		}
	}

	shadow_atlas->quadrants[p_quadrant].shadows.resize(0);
	shadow_atlas->quadrants[p_quadrant].shadows.resize(subdiv * subdiv);
	shadow_atlas->quadrants[p_quadrant].subdivision = subdiv;

	//cache the smallest subdiv (for faster allocation in light update)

	shadow_atlas->smallest_subdiv = 1 << 30;

	for (int i = 0; i < 4; i++) {
		if (shadow_atlas->quadrants[i].subdivision) {
			shadow_atlas->smallest_subdiv = MIN(shadow_atlas->smallest_subdiv, shadow_atlas->quadrants[i].subdivision);
		}
	}

	if (shadow_atlas->smallest_subdiv == 1 << 30) {
		shadow_atlas->smallest_subdiv = 0;
	}

	//resort the size orders, simple bublesort for 4 elements..

	int swaps = 0;
	do {
		swaps = 0;

		for (int i = 0; i < 3; i++) {
			if (shadow_atlas->quadrants[shadow_atlas->size_order[i]].subdivision < shadow_atlas->quadrants[shadow_atlas->size_order[i + 1]].subdivision) {
				SWAP(shadow_atlas->size_order[i], shadow_atlas->size_order[i + 1]);
				swaps++;
			}
		}
	} while (swaps > 0);
}

bool RasterizerSceneGLES3::_shadow_atlas_find_shadow(ShadowAtlas *shadow_atlas, int *p_in_quadrants, int p_quadrant_count, int p_current_subdiv, uint64_t p_tick, int &r_quadrant, int &r_shadow) {
	for (int i = p_quadrant_count - 1; i >= 0; i--) {
		int qidx = p_in_quadrants[i];

		if (shadow_atlas->quadrants[qidx].subdivision == (uint32_t)p_current_subdiv) {
			return false;
		}

		//look for an empty space
		int sc = shadow_atlas->quadrants[qidx].shadows.size();
		ShadowAtlas::Quadrant::Shadow *sarr = shadow_atlas->quadrants[qidx].shadows.ptrw();

		int found_free_idx = -1; //found a free one
		int found_used_idx = -1; //found existing one, must steal it
		uint64_t min_pass = 0; // pass of the existing one, try to use the least recently used one (LRU fashion)

		for (int j = 0; j < sc; j++) {
			if (!sarr[j].owner.is_valid()) {
				found_free_idx = j;
				break;
			}

			LightInstance *sli = light_instance_owner.getornull(sarr[j].owner);
			ERR_CONTINUE(!sli);

			if (sli->last_scene_pass != scene_pass) {
				//was just allocated, don't kill it so soon, wait a bit..
				if (p_tick - sarr[j].alloc_tick < shadow_atlas_realloc_tolerance_msec) {
					continue;
				}

				if (found_used_idx == -1 || sli->last_scene_pass < min_pass) {
					found_used_idx = j;
					min_pass = sli->last_scene_pass;
				}
			}
		}

		if (found_free_idx == -1 && found_used_idx == -1) {
			continue; //nothing found
		}

		if (found_free_idx == -1 && found_used_idx != -1) {
			found_free_idx = found_used_idx;
		}

		r_quadrant = qidx;
		r_shadow = found_free_idx;

		return true;
	}

	return false;
}

bool RasterizerSceneGLES3::shadow_atlas_update_light(RID p_atlas, RID p_light_intance, float p_coverage, uint64_t p_light_version) {
	ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_atlas);
	ERR_FAIL_COND_V(!shadow_atlas, false);

	LightInstance *li = light_instance_owner.getornull(p_light_intance);
	ERR_FAIL_COND_V(!li, false);

	if (shadow_atlas->size == 0 || shadow_atlas->smallest_subdiv == 0) {
		return false;
	}

	uint32_t quad_size = shadow_atlas->size >> 1;
	int desired_fit = MIN(quad_size / shadow_atlas->smallest_subdiv, next_power_of_2(quad_size * p_coverage));

	int valid_quadrants[4];
	int valid_quadrant_count = 0;
	int best_size = -1; //best size found
	int best_subdiv = -1; //subdiv for the best size

	//find the quadrants this fits into, and the best possible size it can fit into
	for (int i = 0; i < 4; i++) {
		int q = shadow_atlas->size_order[i];
		int sd = shadow_atlas->quadrants[q].subdivision;
		if (sd == 0) {
			continue; //unused
		}

		int max_fit = quad_size / sd;

		if (best_size != -1 && max_fit > best_size) {
			break; //too large
		}

		valid_quadrants[valid_quadrant_count++] = q;
		best_subdiv = sd;

		if (max_fit >= desired_fit) {
			best_size = max_fit;
		}
	}

	ERR_FAIL_COND_V(valid_quadrant_count == 0, false);

	uint64_t tick = OS::get_singleton()->get_ticks_msec();

	//see if it already exists

	if (shadow_atlas->shadow_owners.has(p_light_intance)) {
		//it does!
		uint32_t key = shadow_atlas->shadow_owners[p_light_intance];
		uint32_t q = (key >> ShadowAtlas::QUADRANT_SHIFT) & 0x3;
		uint32_t s = key & ShadowAtlas::SHADOW_INDEX_MASK;

		bool should_realloc = shadow_atlas->quadrants[q].subdivision != (uint32_t)best_subdiv && (shadow_atlas->quadrants[q].shadows[s].alloc_tick - tick > shadow_atlas_realloc_tolerance_msec);
		bool should_redraw = shadow_atlas->quadrants[q].shadows[s].version != p_light_version;

		if (!should_realloc) {
			shadow_atlas->quadrants[q].shadows.write[s].version = p_light_version;
			//already existing, see if it should redraw or it's just OK
			return should_redraw;
		}

		int new_quadrant, new_shadow;

		//find a better place
		if (_shadow_atlas_find_shadow(shadow_atlas, valid_quadrants, valid_quadrant_count, shadow_atlas->quadrants[q].subdivision, tick, new_quadrant, new_shadow)) {
			//found a better place!
			ShadowAtlas::Quadrant::Shadow *sh = &shadow_atlas->quadrants[new_quadrant].shadows.write[new_shadow];
			if (sh->owner.is_valid()) {
				//is taken, but is invalid, erasing it
				shadow_atlas->shadow_owners.erase(sh->owner);
				LightInstance *sli = light_instance_owner.get(sh->owner);
				sli->shadow_atlases.erase(p_atlas);
			}

			//erase previous
			shadow_atlas->quadrants[q].shadows.write[s].version = 0;
			shadow_atlas->quadrants[q].shadows.write[s].owner = RID();

			sh->owner = p_light_intance;
			sh->alloc_tick = tick;
			sh->version = p_light_version;
			li->shadow_atlases.insert(p_atlas);

			//make new key
			key = new_quadrant << ShadowAtlas::QUADRANT_SHIFT;
			key |= new_shadow;
			//update it in map
			shadow_atlas->shadow_owners[p_light_intance] = key;
			//make it dirty, as it should redraw anyway
			return true;
		}

		//no better place for this shadow found, keep current

		//already existing, see if it should redraw or it's just OK

		shadow_atlas->quadrants[q].shadows.write[s].version = p_light_version;

		return should_redraw;
	}

	int new_quadrant, new_shadow;

	//find a better place
	if (_shadow_atlas_find_shadow(shadow_atlas, valid_quadrants, valid_quadrant_count, -1, tick, new_quadrant, new_shadow)) {
		//found a better place!
		ShadowAtlas::Quadrant::Shadow *sh = &shadow_atlas->quadrants[new_quadrant].shadows.write[new_shadow];
		if (sh->owner.is_valid()) {
			//is taken, but is invalid, erasing it
			shadow_atlas->shadow_owners.erase(sh->owner);
			LightInstance *sli = light_instance_owner.get(sh->owner);
			sli->shadow_atlases.erase(p_atlas);
		}

		sh->owner = p_light_intance;
		sh->alloc_tick = tick;
		sh->version = p_light_version;
		li->shadow_atlases.insert(p_atlas);

		//make new key
		uint32_t key = new_quadrant << ShadowAtlas::QUADRANT_SHIFT;
		key |= new_shadow;
		//update it in map
		shadow_atlas->shadow_owners[p_light_intance] = key;
		//make it dirty, as it should redraw anyway

		return true;
	}

	//no place to allocate this light, apologies

	return false;
}

void RasterizerSceneGLES3::set_directional_shadow_count(int p_count) {
	directional_shadow.light_count = p_count;
	directional_shadow.current_light = 0;
}

int RasterizerSceneGLES3::get_directional_light_shadow_size(RID p_light_intance) {
	ERR_FAIL_COND_V(directional_shadow.light_count == 0, 0);

	int shadow_size;

	if (directional_shadow.light_count == 1) {
		shadow_size = directional_shadow.size;
	} else {
		shadow_size = directional_shadow.size / 2; //more than 4 not supported anyway
	}

	LightInstance *light_instance = light_instance_owner.getornull(p_light_intance);
	ERR_FAIL_COND_V(!light_instance, 0);

	switch (light_instance->light_ptr->directional_shadow_mode) {
		case VS::LIGHT_DIRECTIONAL_SHADOW_ORTHOGONAL:
			break; //none
		case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_2_SPLITS:
		case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_3_SPLITS:
		case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_4_SPLITS:
			shadow_size /= 2;
			break;
	}

	return shadow_size;
}
//////////////////////////////////////////////////////

RID RasterizerSceneGLES3::reflection_atlas_create() {
	ReflectionAtlas *reflection_atlas = memnew(ReflectionAtlas);
	reflection_atlas->subdiv = 0;
	reflection_atlas->color = 0;
	reflection_atlas->size = 0;
	for (int i = 0; i < 6; i++) {
		reflection_atlas->fbo[i] = 0;
	}

	return reflection_atlas_owner.make_rid(reflection_atlas);
}

void RasterizerSceneGLES3::reflection_atlas_set_size(RID p_ref_atlas, int p_size) {
	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(p_ref_atlas);
	ERR_FAIL_COND(!reflection_atlas);

	int size = next_power_of_2(p_size);

	if (size == reflection_atlas->size) {
		return;
	}
	if (reflection_atlas->size) {
		for (int i = 0; i < 6; i++) {
			glDeleteFramebuffers(1, &reflection_atlas->fbo[i]);
			reflection_atlas->fbo[i] = 0;
		}
		glDeleteTextures(1, &reflection_atlas->color);
		reflection_atlas->color = 0;
	}

	reflection_atlas->size = size;

	for (int i = 0; i < reflection_atlas->reflections.size(); i++) {
		//erase probes reference to this
		if (reflection_atlas->reflections[i].owner.is_valid()) {
			ReflectionProbeInstance *reflection_probe_instance = reflection_probe_instance_owner.getornull(reflection_atlas->reflections[i].owner);
			reflection_atlas->reflections.write[i].owner = RID();

			ERR_CONTINUE(!reflection_probe_instance);
			reflection_probe_instance->reflection_atlas_index = -1;
			reflection_probe_instance->atlas = RID();
			reflection_probe_instance->render_step = -1;
		}
	}

	if (reflection_atlas->size) {
		bool use_float = true;

		GLenum internal_format = use_float ? GL_RGBA16F : GL_RGB10_A2;
		GLenum format = GL_RGBA;
		GLenum type = use_float ? GL_HALF_FLOAT : GL_UNSIGNED_INT_2_10_10_10_REV;

		// Create a texture for storing the color
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glGenTextures(1, &reflection_atlas->color);
		glBindTexture(GL_TEXTURE_2D, reflection_atlas->color);

		int mmsize = reflection_atlas->size;
		glTexStorage2DCustom(GL_TEXTURE_2D, 6, internal_format, mmsize, mmsize, format, type);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);

		for (int i = 0; i < 6; i++) {
			glGenFramebuffers(1, &reflection_atlas->fbo[i]);
			glBindFramebuffer(GL_FRAMEBUFFER, reflection_atlas->fbo[i]);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, reflection_atlas->color, i);

			GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
			ERR_CONTINUE(status != GL_FRAMEBUFFER_COMPLETE);

			glDisable(GL_SCISSOR_TEST);
			glViewport(0, 0, mmsize, mmsize);
			glClearColor(0, 0, 0, 0);
			glClear(GL_COLOR_BUFFER_BIT); //it needs to be cleared, to avoid generating garbage

			mmsize >>= 1;
		}
	}
}

void RasterizerSceneGLES3::reflection_atlas_set_subdivision(RID p_ref_atlas, int p_subdiv) {
	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(p_ref_atlas);
	ERR_FAIL_COND(!reflection_atlas);

	int subdiv = next_power_of_2(p_subdiv);
	if (subdiv & 0xaaaaaaaa) { //sqrt(subdiv) must be integer
		subdiv <<= 1;
	}

	subdiv = int(Math::sqrt((float)subdiv));

	if (reflection_atlas->subdiv == subdiv) {
		return;
	}

	if (subdiv) {
		for (int i = 0; i < reflection_atlas->reflections.size(); i++) {
			//erase probes reference to this
			if (reflection_atlas->reflections[i].owner.is_valid()) {
				ReflectionProbeInstance *reflection_probe_instance = reflection_probe_instance_owner.getornull(reflection_atlas->reflections[i].owner);
				reflection_atlas->reflections.write[i].owner = RID();

				ERR_CONTINUE(!reflection_probe_instance);
				reflection_probe_instance->reflection_atlas_index = -1;
				reflection_probe_instance->atlas = RID();
				reflection_probe_instance->render_step = -1;
			}
		}
	}

	reflection_atlas->subdiv = subdiv;

	reflection_atlas->reflections.resize(subdiv * subdiv);
}

////////////////////////////////////////////////////

RID RasterizerSceneGLES3::reflection_probe_instance_create(RID p_probe) {
	RasterizerStorageGLES3::ReflectionProbe *probe = storage->reflection_probe_owner.getornull(p_probe);
	ERR_FAIL_COND_V(!probe, RID());

	ReflectionProbeInstance *rpi = memnew(ReflectionProbeInstance);

	rpi->probe_ptr = probe;
	rpi->self = reflection_probe_instance_owner.make_rid(rpi);
	rpi->probe = p_probe;
	rpi->reflection_atlas_index = -1;
	rpi->render_step = -1;
	rpi->last_pass = 0;

	return rpi->self;
}

void RasterizerSceneGLES3::reflection_probe_instance_set_transform(RID p_instance, const Transform &p_transform) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND(!rpi);
	rpi->transform = p_transform;
}

void RasterizerSceneGLES3::reflection_probe_release_atlas_index(RID p_instance) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND(!rpi);
	if (rpi->reflection_atlas_index == -1) {
		return;
	}

	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(rpi->atlas);
	ERR_FAIL_COND(!reflection_atlas);

	ERR_FAIL_INDEX(rpi->reflection_atlas_index, reflection_atlas->reflections.size());

	ERR_FAIL_COND(reflection_atlas->reflections[rpi->reflection_atlas_index].owner != rpi->self);

	reflection_atlas->reflections.write[rpi->reflection_atlas_index].owner = RID();

	rpi->reflection_atlas_index = -1;
	rpi->atlas = RID();
	rpi->render_step = -1;
}

bool RasterizerSceneGLES3::reflection_probe_instance_needs_redraw(RID p_instance) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND_V(!rpi, false);

	return rpi->reflection_atlas_index == -1 || rpi->probe_ptr->update_mode == VS::REFLECTION_PROBE_UPDATE_ALWAYS;
}

bool RasterizerSceneGLES3::reflection_probe_instance_has_reflection(RID p_instance) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND_V(!rpi, false);

	return rpi->reflection_atlas_index != -1;
}

bool RasterizerSceneGLES3::reflection_probe_instance_begin_render(RID p_instance, RID p_reflection_atlas) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND_V(!rpi, false);

	rpi->render_step = 0;

	if (rpi->reflection_atlas_index != -1) {
		return true; //got one already
	}

	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(p_reflection_atlas);
	ERR_FAIL_COND_V(!reflection_atlas, false);

	if (reflection_atlas->size == 0 || reflection_atlas->subdiv == 0) {
		return false;
	}

	int best_free = -1;
	int best_used = -1;
	uint64_t best_used_frame = 0;

	for (int i = 0; i < reflection_atlas->reflections.size(); i++) {
		if (reflection_atlas->reflections[i].owner == RID()) {
			best_free = i;
			break;
		}

		if (rpi->render_step < 0 && reflection_atlas->reflections[i].last_frame < storage->frame.count &&
				(best_used == -1 || reflection_atlas->reflections[i].last_frame < best_used_frame)) {
			best_used = i;
			best_used_frame = reflection_atlas->reflections[i].last_frame;
		}
	}

	if (best_free == -1 && best_used == -1) {
		return false; // sorry, can not do. Try again next frame.
	}

	if (best_free == -1) {
		//find best from what is used
		best_free = best_used;

		ReflectionProbeInstance *victim_rpi = reflection_probe_instance_owner.getornull(reflection_atlas->reflections[best_free].owner);
		ERR_FAIL_COND_V(!victim_rpi, false);
		victim_rpi->atlas = RID();
		victim_rpi->reflection_atlas_index = -1;
	}

	reflection_atlas->reflections.write[best_free].owner = p_instance;
	reflection_atlas->reflections.write[best_free].last_frame = storage->frame.count;

	rpi->reflection_atlas_index = best_free;
	rpi->atlas = p_reflection_atlas;
	rpi->render_step = 0;

	return true;
}

bool RasterizerSceneGLES3::reflection_probe_instance_postprocess_step(RID p_instance) {
	ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_instance);
	ERR_FAIL_COND_V(!rpi, true);

	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(rpi->atlas);
	ERR_FAIL_COND_V(!reflection_atlas, false);

	ERR_FAIL_COND_V(rpi->render_step >= 6, true);

	glBindFramebuffer(GL_FRAMEBUFFER, reflection_atlas->fbo[rpi->render_step]);
	state.cube_to_dp_shader.bind();

	int target_size = reflection_atlas->size / reflection_atlas->subdiv;

	int cubemap_index = reflection_cubemaps.size() - 1;

	for (int i = reflection_cubemaps.size() - 1; i >= 0; i--) {
		//find appropriate cubemap to render to
		if (reflection_cubemaps[i].size > target_size * 2) {
			break;
		}

		cubemap_index = i;
	}

	glDisable(GL_BLEND);
	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_CUBE_MAP, reflection_cubemaps[cubemap_index].cubemap);
	glDisable(GL_CULL_FACE);

	storage->shaders.cubemap_filter.set_conditional(CubemapFilterShaderGLES3::USE_DUAL_PARABOLOID, true);
	storage->shaders.cubemap_filter.bind();

	int cell_size = reflection_atlas->size / reflection_atlas->subdiv;
	for (int i = 0; i < rpi->render_step; i++) {
		cell_size >>= 1; //mipmaps!
	}
	int x = (rpi->reflection_atlas_index % reflection_atlas->subdiv) * cell_size;
	int y = (rpi->reflection_atlas_index / reflection_atlas->subdiv) * cell_size;
	int width = cell_size;
	int height = cell_size;

	storage->shaders.cubemap_filter.set_conditional(CubemapFilterShaderGLES3::USE_DIRECT_WRITE, rpi->render_step == 0);
	storage->shaders.cubemap_filter.set_conditional(CubemapFilterShaderGLES3::LOW_QUALITY, rpi->probe_ptr->update_mode == VS::REFLECTION_PROBE_UPDATE_ALWAYS);
	for (int i = 0; i < 2; i++) {
		storage->shaders.cubemap_filter.set_uniform(CubemapFilterShaderGLES3::Z_FLIP, i == 0);
		storage->shaders.cubemap_filter.set_uniform(CubemapFilterShaderGLES3::ROUGHNESS, rpi->render_step / 5.0);

		uint32_t local_width = width, local_height = height;
		uint32_t local_x = x, local_y = y;

		local_height /= 2;
		local_y += i * local_height;

		glViewport(local_x, local_y, local_width, local_height);

		_copy_screen();
	}
	storage->shaders.cubemap_filter.set_conditional(CubemapFilterShaderGLES3::USE_DIRECT_WRITE, false);
	storage->shaders.cubemap_filter.set_conditional(CubemapFilterShaderGLES3::LOW_QUALITY, false);

	rpi->render_step++;

	return rpi->render_step == 6;
}

/* ENVIRONMENT API */

extern bool godot_env_get_glow_streaks(uint32_t p_env_id, bool &r_enabled, int &r_mode, float &r_intensity, float &r_length, float &r_angle, float &r_chromatic, float &r_threshold, Color &r_color);
extern bool godot_env_get_lens_flare(uint32_t p_env_id, bool &r_enabled, float &r_intensity, float &r_threshold, int &r_ghosts, float &r_dispersal, float &r_halo_width, float &r_halo_intensity, float &r_chromatic, Color &r_color);

RID RasterizerSceneGLES3::environment_create() {
	Environment *env = memnew(Environment);
	RID rid = environment_owner.make_rid(env);
	env->self_id = rid.get_id();
	return rid;
}

void RasterizerSceneGLES3::environment_set_background(RID p_env, VS::EnvironmentBG p_bg) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);
	env->bg_mode = p_bg;
}

void RasterizerSceneGLES3::environment_set_sky(RID p_env, RID p_sky) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->sky = p_sky;
}

void RasterizerSceneGLES3::environment_set_sky_custom_fov(RID p_env, float p_scale) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->sky_custom_fov = p_scale;
}

void RasterizerSceneGLES3::environment_set_sky_orientation(RID p_env, const Basis &p_orientation) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->sky_orientation = p_orientation;
}

void RasterizerSceneGLES3::environment_set_bg_color(RID p_env, const Color &p_color) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->bg_color = p_color;
}
void RasterizerSceneGLES3::environment_set_bg_energy(RID p_env, float p_energy) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->bg_energy = p_energy;
}

void RasterizerSceneGLES3::environment_set_canvas_max_layer(RID p_env, int p_max_layer) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->canvas_max_layer = p_max_layer;
}
void RasterizerSceneGLES3::environment_set_ambient_light(RID p_env, const Color &p_color, float p_energy, float p_sky_contribution) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->ambient_color = p_color;
	env->ambient_energy = p_energy;
	env->ambient_sky_contribution = p_sky_contribution;
}
void RasterizerSceneGLES3::environment_set_camera_feed_id(RID p_env, int p_camera_feed_id) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->camera_feed_id = p_camera_feed_id;
}

void RasterizerSceneGLES3::environment_set_dof_blur_far(RID p_env, bool p_enable, float p_distance, float p_transition, float p_amount, VS::EnvironmentDOFBlurQuality p_quality) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->dof_blur_far_enabled = p_enable;
	env->dof_blur_far_distance = p_distance;
	env->dof_blur_far_transition = p_transition;
	env->dof_blur_far_amount = p_amount;
	env->dof_blur_far_quality = p_quality;
}

void RasterizerSceneGLES3::environment_set_dof_blur_near(RID p_env, bool p_enable, float p_distance, float p_transition, float p_amount, VS::EnvironmentDOFBlurQuality p_quality) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->dof_blur_near_enabled = p_enable;
	env->dof_blur_near_distance = p_distance;
	env->dof_blur_near_transition = p_transition;
	env->dof_blur_near_amount = p_amount;
	env->dof_blur_near_quality = p_quality;
}

void RasterizerSceneGLES3::environment_set_glow(RID p_env, bool p_enable, int p_level_flags, float p_intensity, float p_strength, float p_bloom_threshold, VS::EnvironmentGlowBlendMode p_blend_mode, float p_hdr_bleed_threshold, float p_hdr_bleed_scale, float p_hdr_luminance_cap, bool p_bicubic_upscale, bool p_high_quality) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->glow_enabled = p_enable;
	env->glow_levels = p_level_flags;
	env->glow_intensity = p_intensity;
	env->glow_strength = p_strength;
	env->glow_bloom = p_bloom_threshold;
	env->glow_blend_mode = p_blend_mode;
	env->glow_hdr_bleed_threshold = p_hdr_bleed_threshold;
	env->glow_hdr_bleed_scale = p_hdr_bleed_scale;
	env->glow_hdr_luminance_cap = p_hdr_luminance_cap;
	env->glow_bicubic_upscale = p_bicubic_upscale;
	env->glow_high_quality = p_high_quality;
}

void RasterizerSceneGLES3::environment_set_glow_map(RID p_env, float p_glow_map_strength, RID p_glow_map) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->glow_map_strength = p_glow_map_strength;
	env->glow_map = p_glow_map;
}

void RasterizerSceneGLES3::environment_set_fog(RID p_env, bool p_enable, float p_begin, float p_end, RID p_gradient_texture) {
}

void RasterizerSceneGLES3::environment_set_ssr(RID p_env, bool p_enable, int p_max_steps, float p_fade_in, float p_fade_out, float p_depth_tolerance, bool p_roughness) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->ssr_enabled = p_enable;
	env->ssr_max_steps = p_max_steps;
	env->ssr_fade_in = p_fade_in;
	env->ssr_fade_out = p_fade_out;
	env->ssr_depth_tolerance = p_depth_tolerance;
	env->ssr_roughness = p_roughness;
}

void RasterizerSceneGLES3::environment_set_ssao(RID p_env, bool p_enable, float p_radius, float p_intensity, float p_radius2, float p_intensity2, float p_bias, float p_light_affect, float p_ao_channel_affect, const Color &p_color, VS::EnvironmentSSAOQuality p_quality, VS::EnvironmentSSAOType p_type, VS::EnvironmentSSAOBlur p_blur, float p_bilateral_sharpness) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->ssao_enabled = p_enable;
	env->ssao_radius = p_radius;
	env->ssao_intensity = p_intensity;
	env->ssao_radius2 = p_radius2;
	env->ssao_intensity2 = p_intensity2;
	env->ssao_bias = p_bias;
	env->ssao_light_affect = p_light_affect;
	env->ssao_ao_channel_affect = p_ao_channel_affect;
	env->ssao_color = p_color;
	env->ssao_filter = p_blur;
	env->ssao_quality = p_quality;
	env->ssao_type = p_type;
	env->ssao_bilateral_sharpness = p_bilateral_sharpness;

	//GTAO specific flags
	env->ssao_thickness_attenuation = true;
	env->ssao_distance_attenuation = true;
}

void RasterizerSceneGLES3::environment_set_tonemap(RID p_env, VS::EnvironmentToneMapper p_tone_mapper, float p_exposure, float p_white, bool p_auto_exposure, float p_min_luminance, float p_max_luminance, float p_auto_exp_speed, float p_auto_exp_scale) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->tone_mapper = p_tone_mapper;
	env->tone_mapper_exposure = p_exposure;
	env->tone_mapper_exposure_white = p_white;
	env->auto_exposure = p_auto_exposure;
	env->auto_exposure_speed = p_auto_exp_speed;
	env->auto_exposure_min = p_min_luminance;
	env->auto_exposure_max = p_max_luminance;
	env->auto_exposure_grey = p_auto_exp_scale;
}

void RasterizerSceneGLES3::environment_set_adjustment(RID p_env, bool p_enable, float p_brightness, float p_contrast, float p_saturation, RID p_ramp) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->adjustments_enabled = p_enable;
	env->adjustments_brightness = p_brightness;
	env->adjustments_contrast = p_contrast;
	env->adjustments_saturation = p_saturation;
	env->color_correction = p_ramp;
}

void RasterizerSceneGLES3::environment_set_fog(RID p_env, bool p_enable, const Color &p_color, const Color &p_sun_color, float p_sun_amount) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->fog_enabled = p_enable;
	env->fog_color = p_color;
	env->fog_sun_color = p_sun_color;
	env->fog_sun_amount = p_sun_amount;
}

void RasterizerSceneGLES3::environment_set_fog_depth(RID p_env, bool p_enable, float p_depth_begin, float p_depth_end, float p_depth_curve, bool p_transmit, float p_transmit_curve) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->fog_depth_enabled = p_enable;
	env->fog_depth_begin = p_depth_begin;
	env->fog_depth_end = p_depth_end;
	env->fog_depth_curve = p_depth_curve;
	env->fog_transmit_enabled = p_transmit;
	env->fog_transmit_curve = p_transmit_curve;
}

void RasterizerSceneGLES3::environment_set_fog_height(RID p_env, bool p_enable, float p_min_height, float p_max_height, float p_height_curve) {
	Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND(!env);

	env->fog_height_enabled = p_enable;
	env->fog_height_min = p_min_height;
	env->fog_height_max = p_max_height;
	env->fog_height_curve = p_height_curve;
}

bool RasterizerSceneGLES3::is_environment(RID p_env) {
	return environment_owner.owns(p_env);
}

VS::EnvironmentBG RasterizerSceneGLES3::environment_get_background(RID p_env) {
	const Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND_V(!env, VS::ENV_BG_MAX);

	return env->bg_mode;
}

int RasterizerSceneGLES3::environment_get_canvas_max_layer(RID p_env) {
	const Environment *env = environment_owner.getornull(p_env);
	ERR_FAIL_COND_V(!env, -1);

	return env->canvas_max_layer;
}

RID RasterizerSceneGLES3::light_instance_create(RID p_light) {
	LightInstance *light_instance = memnew(LightInstance);

	light_instance->last_pass = 0;
	light_instance->last_scene_pass = 0;
	light_instance->last_scene_shadow_pass = 0;

	light_instance->light = p_light;
	light_instance->light_ptr = storage->light_owner.getornull(p_light);

	if (!light_instance->light_ptr) {
		memdelete(light_instance);
		ERR_FAIL_V_MSG(RID(), "Condition ' !light_instance->light_ptr ' is true.");
	}

	light_instance->self = light_instance_owner.make_rid(light_instance);

	return light_instance->self;
}

void RasterizerSceneGLES3::light_instance_set_transform(RID p_light_instance, const Transform &p_transform) {
	LightInstance *light_instance = light_instance_owner.getornull(p_light_instance);
	ERR_FAIL_COND(!light_instance);

	light_instance->transform = p_transform;
}

void RasterizerSceneGLES3::light_instance_set_shadow_transform(RID p_light_instance, const CameraMatrix &p_projection, const Transform &p_transform, float p_far, float p_split, int p_pass, float p_bias_scale) {
	LightInstance *light_instance = light_instance_owner.getornull(p_light_instance);
	ERR_FAIL_COND(!light_instance);

	if (light_instance->light_ptr->type != VS::LIGHT_DIRECTIONAL) {
		p_pass = 0;
	}

	ERR_FAIL_INDEX(p_pass, 4);

	light_instance->shadow_transform[p_pass].camera = p_projection;
	light_instance->shadow_transform[p_pass].transform = p_transform;
	light_instance->shadow_transform[p_pass].farplane = p_far;
	light_instance->shadow_transform[p_pass].split = p_split;
	light_instance->shadow_transform[p_pass].bias_scale = p_bias_scale;
}

void RasterizerSceneGLES3::light_instance_mark_visible(RID p_light_instance) {
	LightInstance *light_instance = light_instance_owner.getornull(p_light_instance);
	ERR_FAIL_COND(!light_instance);

	light_instance->last_scene_pass = scene_pass;
}

//////////////////////

RID RasterizerSceneGLES3::gi_probe_instance_create() {
	GIProbeInstance *gipi = memnew(GIProbeInstance);

	return gi_probe_instance_owner.make_rid(gipi);
}

void RasterizerSceneGLES3::gi_probe_instance_set_light_data(RID p_probe, RID p_base, RID p_data) {
	GIProbeInstance *gipi = gi_probe_instance_owner.getornull(p_probe);
	ERR_FAIL_COND(!gipi);
	gipi->data = p_data;
	gipi->probe = storage->gi_probe_owner.getornull(p_base);
	if (p_data.is_valid()) {
		RasterizerStorageGLES3::GIProbeData *gipd = storage->gi_probe_data_owner.getornull(p_data);
		ERR_FAIL_COND(!gipd);

		gipi->tex_cache = gipd->tex_id;
		gipi->cell_size_cache.x = 1.0 / gipd->width;
		gipi->cell_size_cache.y = 1.0 / gipd->height;
		gipi->cell_size_cache.z = 1.0 / gipd->depth;
	}
}
void RasterizerSceneGLES3::gi_probe_instance_set_transform_to_data(RID p_probe, const Transform &p_xform) {
	GIProbeInstance *gipi = gi_probe_instance_owner.getornull(p_probe);
	ERR_FAIL_COND(!gipi);
	gipi->transform_to_data = p_xform;
}

void RasterizerSceneGLES3::gi_probe_instance_set_bounds(RID p_probe, const Vector3 &p_bounds) {
	GIProbeInstance *gipi = gi_probe_instance_owner.getornull(p_probe);
	ERR_FAIL_COND(!gipi);
	gipi->bounds = p_bounds;
}

////////////////////////////
////////////////////////////
////////////////////////////

bool RasterizerSceneGLES3::_setup_material(RasterizerStorageGLES3::Material *p_material, bool p_depth_pass, bool p_alpha_pass) {
	/* this is handled outside
	if (p_material->shader->spatial.cull_mode == RasterizerStorageGLES3::Shader::Spatial::CULL_MODE_DISABLED) {
		glDisable(GL_CULL_FACE);
	} else {
		glEnable(GL_CULL_FACE);
	} */

	if (state.current_line_width != p_material->line_width) {
		//glLineWidth(MAX(p_material->line_width,1.0));
		state.current_line_width = p_material->line_width;
	}

	if (state.current_depth_test != (!p_material->shader->spatial.no_depth_test)) {
		if (p_material->shader->spatial.no_depth_test) {
			glDisable(GL_DEPTH_TEST);

		} else {
			glEnable(GL_DEPTH_TEST);
		}

		state.current_depth_test = !p_material->shader->spatial.no_depth_test;
	}

	if (state.current_depth_draw != p_material->shader->spatial.depth_draw_mode) {
		switch (p_material->shader->spatial.depth_draw_mode) {
			case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALPHA_PREPASS: {
				glDepthMask(p_depth_pass);
				// If some transparent objects write to depth, we need to re-copy depth texture when we need it
				if (p_alpha_pass && !state.used_depth_prepass) {
					state.prepared_depth_texture = false;
				}
			} break;
			case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_OPAQUE: {
				glDepthMask(!p_alpha_pass);
			} break;
			case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALWAYS: {
				glDepthMask(GL_TRUE);
				// If some transparent objects write to depth, we need to re-copy depth texture when we need it
				if (p_alpha_pass) {
					state.prepared_depth_texture = false;
				}
			} break;
			case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_NEVER: {
				glDepthMask(GL_FALSE);
			} break;
		}

		state.current_depth_draw = p_material->shader->spatial.depth_draw_mode;
	}

	//material parameters

	state.scene_shader.set_custom_shader(p_material->shader->custom_code_id);
	bool rebind = state.scene_shader.bind();
	if (!ShaderGLES3::get_active()) {
		return false;
	}

	if (p_material->ubo_id) {
		glBindBufferBase(GL_UNIFORM_BUFFER, 1, p_material->ubo_id);
	}

	int tc = p_material->textures.size();
	RID *textures = p_material->textures.ptrw();
	ShaderLanguage::ShaderNode::Uniform::Hint *texture_hints = p_material->shader->texture_hints.ptrw();
	const ShaderLanguage::DataType *texture_types = p_material->shader->texture_types.ptr();

	state.current_main_tex = 0;

	for (int i = 0; i < tc; i++) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + i);

		GLenum target = GL_TEXTURE_2D;
		GLuint tex = 0;

		RasterizerStorageGLES3::Texture *t = storage->texture_owner.getptr(textures[i]);

		if (t) {
			if (t->redraw_if_visible) { //must check before proxy because this is often used with proxies
				VisualServerRaster::redraw_request(false);
			}

			t = t->get_ptr(); //resolve for proxies

#ifdef TOOLS_ENABLED
			if (t->detect_3d) {
				t->detect_3d(t->detect_3d_ud);
			}
#endif

#ifdef TOOLS_ENABLED
			if (t->detect_normal && texture_hints[i] == ShaderLanguage::ShaderNode::Uniform::HINT_NORMAL) {
				t->detect_normal(t->detect_normal_ud);
			}
#endif
			if (t->render_target) {
				t->render_target->used_in_frame = true;
			}

			target = t->target;
			tex = t->tex_id;
		} else {
			switch (texture_types[i]) {
				case ShaderLanguage::TYPE_ISAMPLER2D:
				case ShaderLanguage::TYPE_USAMPLER2D:
				case ShaderLanguage::TYPE_SAMPLER2D: {
					target = GL_TEXTURE_2D;

					switch (texture_hints[i]) {
						case ShaderLanguage::ShaderNode::Uniform::HINT_BLACK_ALBEDO:
						case ShaderLanguage::ShaderNode::Uniform::HINT_BLACK: {
							tex = storage->resources.black_tex;
						} break;
						case ShaderLanguage::ShaderNode::Uniform::HINT_TRANSPARENT: {
							tex = storage->resources.transparent_tex;
						} break;
						case ShaderLanguage::ShaderNode::Uniform::HINT_ANISO: {
							tex = storage->resources.aniso_tex;
						} break;
						case ShaderLanguage::ShaderNode::Uniform::HINT_NORMAL: {
							tex = storage->resources.normal_tex;

						} break;
						default: {
							tex = storage->resources.white_tex;
						} break;
					}

				} break;

				case ShaderLanguage::TYPE_SAMPLERCUBE: {
					// TODO
				} break;

				case ShaderLanguage::TYPE_ISAMPLER3D:
				case ShaderLanguage::TYPE_USAMPLER3D:
				case ShaderLanguage::TYPE_SAMPLER3D: {
					target = GL_TEXTURE_3D;
					tex = storage->resources.white_tex_3d;

					//switch (texture_hints[i]) {
					// TODO
					//}

				} break;

				case ShaderLanguage::TYPE_ISAMPLER2DARRAY:
				case ShaderLanguage::TYPE_USAMPLER2DARRAY:
				case ShaderLanguage::TYPE_SAMPLER2DARRAY: {
					target = GL_TEXTURE_2D_ARRAY;
					tex = storage->resources.white_tex_array;

					//switch (texture_hints[i]) {
					// TODO
					//}

				} break;

				default: {
				}
			}
		}

		glBindTexture(target, tex);

		if (t && storage->config.srgb_decode_supported) {
			//if SRGB decode extension is present, simply switch the texture to whatever is needed
			bool must_srgb = false;

			if (t->srgb && (texture_hints[i] == ShaderLanguage::ShaderNode::Uniform::HINT_ALBEDO || texture_hints[i] == ShaderLanguage::ShaderNode::Uniform::HINT_BLACK_ALBEDO)) {
				must_srgb = true;
			}

			if (t->using_srgb != must_srgb) {
				if (must_srgb) {
					glTexParameteri(t->target, _TEXTURE_SRGB_DECODE_EXT, _DECODE_EXT);
#ifdef TOOLS_ENABLED
					if (t->detect_srgb) {
						t->detect_srgb(t->detect_srgb_ud);
					}
#endif

				} else {
					glTexParameteri(t->target, _TEXTURE_SRGB_DECODE_EXT, _SKIP_DECODE_EXT);
				}
				t->using_srgb = must_srgb;
			}
		}

		if (i == 0) {
			state.current_main_tex = tex;
		}
	}

	return rebind;
}

struct RasterizerGLES3Particle {
	float color[4];
	float velocity_active[4];
	float custom[4];
	float xform_1[4];
	float xform_2[4];
	float xform_3[4];
};

struct RasterizerGLES3ParticleSort {
	Vector3 z_dir;
	bool operator()(const RasterizerGLES3Particle &p_a, const RasterizerGLES3Particle &p_b) const {
		return z_dir.dot(Vector3(p_a.xform_1[3], p_a.xform_2[3], p_a.xform_3[3])) < z_dir.dot(Vector3(p_b.xform_1[3], p_b.xform_2[3], p_b.xform_3[3]));
	}
};

void RasterizerSceneGLES3::_setup_geometry(RenderList::Element *e, const Transform &p_view_transform) {
	switch (e->instance->base_type) {
		case VS::INSTANCE_MESH: {
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);

			if (s->blend_shapes.size() && e->instance->blend_values.size()) {
				//blend shapes, use transform feedback
				storage->mesh_render_blend_shapes(s, e->instance->blend_values.read().ptr());
				//rebind shader
				state.scene_shader.bind();
#ifdef DEBUG_ENABLED
			} else if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
				glBindVertexArray(s->array_wireframe_id); // everything is so easy nowadays
#endif
			} else {
				glBindVertexArray(s->array_id); // everything is so easy nowadays
			}

		} break;

		case VS::INSTANCE_MULTIMESH: {
			RasterizerStorageGLES3::MultiMesh *multi_mesh = static_cast<RasterizerStorageGLES3::MultiMesh *>(e->owner);
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);
#ifdef DEBUG_ENABLED
			if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->instancing_array_wireframe_id) {
				glBindVertexArray(s->instancing_array_wireframe_id); // use the instancing array ID
			} else
#endif
			{
				glBindVertexArray(s->instancing_array_id); // use the instancing array ID
			}

			glBindBuffer(GL_ARRAY_BUFFER, multi_mesh->buffer); //modify the buffer

			int stride = (multi_mesh->xform_floats + multi_mesh->color_floats + multi_mesh->custom_data_floats) * 4;
			glEnableVertexAttribArray(8);
			glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, nullptr);
			glVertexAttribDivisor(8, 1);
			glEnableVertexAttribArray(9);
			glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(4 * 4));
			glVertexAttribDivisor(9, 1);

			int color_ofs;

			if (multi_mesh->transform_format == VS::MULTIMESH_TRANSFORM_3D) {
				glEnableVertexAttribArray(10);
				glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(8 * 4));
				glVertexAttribDivisor(10, 1);
				color_ofs = 12 * 4;
			} else {
				glDisableVertexAttribArray(10);
				glVertexAttrib4f(10, 0, 0, 1, 0);
				color_ofs = 8 * 4;
			}

			int custom_data_ofs = color_ofs;

			switch (multi_mesh->color_format) {
				case VS::MULTIMESH_COLOR_MAX:
				case VS::MULTIMESH_COLOR_NONE: {
					glDisableVertexAttribArray(11);
					glVertexAttrib4f(11, 1, 1, 1, 1);
				} break;
				case VS::MULTIMESH_COLOR_8BIT: {
					glEnableVertexAttribArray(11);
					glVertexAttribPointer(11, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, CAST_INT_TO_UCHAR_PTR(color_ofs));
					glVertexAttribDivisor(11, 1);
					custom_data_ofs += 4;

				} break;
				case VS::MULTIMESH_COLOR_FLOAT: {
					glEnableVertexAttribArray(11);
					glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(color_ofs));
					glVertexAttribDivisor(11, 1);
					custom_data_ofs += 4 * 4;
				} break;
			}

			switch (multi_mesh->custom_data_format) {
				case VS::MULTIMESH_CUSTOM_DATA_MAX:
				case VS::MULTIMESH_CUSTOM_DATA_NONE: {
					glDisableVertexAttribArray(12);
					glVertexAttrib4f(12, 1, 1, 1, 1);
				} break;
				case VS::MULTIMESH_CUSTOM_DATA_8BIT: {
					glEnableVertexAttribArray(12);
					glVertexAttribPointer(12, 4, GL_UNSIGNED_BYTE, GL_TRUE, stride, CAST_INT_TO_UCHAR_PTR(custom_data_ofs));
					glVertexAttribDivisor(12, 1);

				} break;
				case VS::MULTIMESH_CUSTOM_DATA_FLOAT: {
					glEnableVertexAttribArray(12);
					glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(custom_data_ofs));
					glVertexAttribDivisor(12, 1);
				} break;
			}

		} break;
		case VS::INSTANCE_PARTICLES: {
			RasterizerStorageGLES3::Particles *particles = static_cast<RasterizerStorageGLES3::Particles *>(e->owner);
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);

			if (particles->draw_order == VS::PARTICLES_DRAW_ORDER_VIEW_DEPTH && particles->particle_valid_histories[1]) {
				glBindBuffer(GL_ARRAY_BUFFER, particles->particle_buffer_histories[1]); //modify the buffer, this was used 2 frames ago so it should be good enough for flushing
				RasterizerGLES3Particle *particle_array;
#ifndef __EMSCRIPTEN__
				particle_array = static_cast<RasterizerGLES3Particle *>(glMapBufferRange(GL_ARRAY_BUFFER, 0, particles->amount * 24 * sizeof(float), GL_MAP_READ_BIT | GL_MAP_WRITE_BIT));
#else
				PoolVector<RasterizerGLES3Particle> particle_vector;
				particle_vector.resize(particles->amount);
				PoolVector<RasterizerGLES3Particle>::Write particle_writer = particle_vector.write();
				particle_array = particle_writer.ptr();
				glGetBufferSubData(GL_ARRAY_BUFFER, 0, particles->amount * sizeof(RasterizerGLES3Particle), particle_array);
#endif

				SortArray<RasterizerGLES3Particle, RasterizerGLES3ParticleSort> sorter;

				if (particles->use_local_coords) {
					sorter.compare.z_dir = e->instance->transform.affine_inverse().xform(p_view_transform.basis.get_axis(2)).normalized();
				} else {
					sorter.compare.z_dir = p_view_transform.basis.get_axis(2).normalized();
				}

				sorter.sort(particle_array, particles->amount);

#ifndef __EMSCRIPTEN__
				glUnmapBuffer(GL_ARRAY_BUFFER);
#else
				particle_writer.release();
				particle_array = NULL;
				{
					PoolVector<RasterizerGLES3Particle>::Read r = particle_vector.read();
					glBufferSubData(GL_ARRAY_BUFFER, 0, particles->amount * sizeof(RasterizerGLES3Particle), r.ptr());
				}
				particle_vector = PoolVector<RasterizerGLES3Particle>();
#endif
#ifdef DEBUG_ENABLED
				if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->instancing_array_wireframe_id) {
					glBindVertexArray(s->instancing_array_wireframe_id); // use the wireframe instancing array ID
				} else
#endif
				{

					glBindVertexArray(s->instancing_array_id); // use the instancing array ID
				}
				glBindBuffer(GL_ARRAY_BUFFER, particles->particle_buffer_histories[1]); //modify the buffer

			} else {
#ifdef DEBUG_ENABLED
				if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->instancing_array_wireframe_id) {
					glBindVertexArray(s->instancing_array_wireframe_id); // use the wireframe instancing array ID
				} else
#endif
				{
					glBindVertexArray(s->instancing_array_id); // use the instancing array ID
				}
				glBindBuffer(GL_ARRAY_BUFFER, particles->particle_buffers[0]); //modify the buffer
			}

			int stride = sizeof(float) * 4 * 6;

			//transform

			if (particles->draw_order != VS::PARTICLES_DRAW_ORDER_LIFETIME) {
				glEnableVertexAttribArray(8); //xform x
				glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 3));
				glVertexAttribDivisor(8, 1);
				glEnableVertexAttribArray(9); //xform y
				glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 4));
				glVertexAttribDivisor(9, 1);
				glEnableVertexAttribArray(10); //xform z
				glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 5));
				glVertexAttribDivisor(10, 1);
				glEnableVertexAttribArray(11); //color
				glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, nullptr);
				glVertexAttribDivisor(11, 1);
				glEnableVertexAttribArray(12); //custom
				glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 2));
				glVertexAttribDivisor(12, 1);
			}

		} break;
		default: {
		}
	}
}

const GLenum RasterizerSceneGLES3::gl_primitive[] = {
	GL_POINTS,
	GL_LINES,
	GL_LINE_STRIP,
	GL_LINE_LOOP,
	GL_TRIANGLES,
	GL_TRIANGLE_STRIP,
	GL_TRIANGLE_FAN
};

void RasterizerSceneGLES3::_render_geometry(RenderList::Element *e) {
	switch (e->instance->base_type) {
		case VS::INSTANCE_MESH: {
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);

#ifdef DEBUG_ENABLED

			if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
				glDrawElements(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr);
				storage->info.render.vertices_count += s->index_array_len;
			} else
#endif
					if (s->index_array_len > 0) {

				glDrawElements(gl_primitive[s->primitive], s->index_array_len, (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr);

				storage->info.render.vertices_count += s->index_array_len;

			} else {
				glDrawArrays(gl_primitive[s->primitive], 0, s->array_len);

				storage->info.render.vertices_count += s->array_len;
			}

		} break;
		case VS::INSTANCE_MULTIMESH: {
			RasterizerStorageGLES3::MultiMesh *multi_mesh = static_cast<RasterizerStorageGLES3::MultiMesh *>(e->owner);
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);

			int amount = MIN(multi_mesh->size, multi_mesh->visible_instances);

			if (amount == -1) {
				amount = multi_mesh->size;
			}

			if (!amount) {
				return;
			}
#ifdef DEBUG_ENABLED

			if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
				glDrawElementsInstanced(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr, amount);
				storage->info.render.vertices_count += s->index_array_len * amount;
			} else
#endif
					if (s->index_array_len > 0) {

				glDrawElementsInstanced(gl_primitive[s->primitive], s->index_array_len, (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr, amount);

				storage->info.render.vertices_count += s->index_array_len * amount;

			} else {
				glDrawArraysInstanced(gl_primitive[s->primitive], 0, s->array_len, amount);

				storage->info.render.vertices_count += s->array_len * amount;
			}

		} break;
		case VS::INSTANCE_IMMEDIATE: {
			bool restore_tex = false;
			const RasterizerStorageGLES3::Immediate *im = static_cast<const RasterizerStorageGLES3::Immediate *>(e->geometry);

			if (im->building) {
				return;
			}

			glBindBuffer(GL_ARRAY_BUFFER, state.immediate_buffer);
			glBindVertexArray(state.immediate_array);

			for (const List<RasterizerStorageGLES3::Immediate::Chunk>::Element *E = im->chunks.front(); E; E = E->next()) {
				const RasterizerStorageGLES3::Immediate::Chunk &c = E->get();
				if (c.vertices.empty()) {
					continue;
				}

				int vertices = c.vertices.size();
				uint32_t buf_ofs = 0;

				storage->info.render.vertices_count += vertices;

				if (c.texture.is_valid() && storage->texture_owner.owns(c.texture)) {
					RasterizerStorageGLES3::Texture *t = storage->texture_owner.get(c.texture);

					if (t->redraw_if_visible) {
						VisualServerRaster::redraw_request(false);
					}
					t = t->get_ptr(); //resolve for proxies

#ifdef TOOLS_ENABLED
					if (t->detect_3d) {
						t->detect_3d(t->detect_3d_ud);
					}
#endif

					if (t->render_target) {
						t->render_target->used_in_frame = true;
					}

					WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
					glBindTexture(t->target, t->tex_id);
					restore_tex = true;

				} else if (restore_tex) {
					WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
					glBindTexture(GL_TEXTURE_2D, state.current_main_tex);
					restore_tex = false;
				}

				if (!c.normals.empty()) {
					glEnableVertexAttribArray(VS::ARRAY_NORMAL);
					glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Vector3) * vertices, c.normals.ptr());
					glVertexAttribPointer(VS::ARRAY_NORMAL, 3, GL_FLOAT, false, sizeof(Vector3), CAST_INT_TO_UCHAR_PTR(buf_ofs));
					buf_ofs += sizeof(Vector3) * vertices;

				} else {
					glDisableVertexAttribArray(VS::ARRAY_NORMAL);
				}

				if (!c.tangents.empty()) {
					glEnableVertexAttribArray(VS::ARRAY_TANGENT);
					glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Plane) * vertices, c.tangents.ptr());
					glVertexAttribPointer(VS::ARRAY_TANGENT, 4, GL_FLOAT, false, sizeof(Plane), CAST_INT_TO_UCHAR_PTR(buf_ofs));
					buf_ofs += sizeof(Plane) * vertices;

				} else {
					glDisableVertexAttribArray(VS::ARRAY_TANGENT);
				}

				if (!c.colors.empty()) {
					glEnableVertexAttribArray(VS::ARRAY_COLOR);
					glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Color) * vertices, c.colors.ptr());
					glVertexAttribPointer(VS::ARRAY_COLOR, 4, GL_FLOAT, false, sizeof(Color), CAST_INT_TO_UCHAR_PTR(buf_ofs));
					buf_ofs += sizeof(Color) * vertices;

				} else {
					glDisableVertexAttribArray(VS::ARRAY_COLOR);
					glVertexAttrib4f(VS::ARRAY_COLOR, 1, 1, 1, 1);
				}

				if (!c.uvs.empty()) {
					glEnableVertexAttribArray(VS::ARRAY_TEX_UV);
					glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Vector2) * vertices, c.uvs.ptr());
					glVertexAttribPointer(VS::ARRAY_TEX_UV, 2, GL_FLOAT, false, sizeof(Vector2), CAST_INT_TO_UCHAR_PTR(buf_ofs));
					buf_ofs += sizeof(Vector2) * vertices;

				} else {
					glDisableVertexAttribArray(VS::ARRAY_TEX_UV);
				}

				if (!c.uvs2.empty()) {
					glEnableVertexAttribArray(VS::ARRAY_TEX_UV2);
					glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Vector2) * vertices, c.uvs2.ptr());
					glVertexAttribPointer(VS::ARRAY_TEX_UV2, 2, GL_FLOAT, false, sizeof(Vector2), CAST_INT_TO_UCHAR_PTR(buf_ofs));
					buf_ofs += sizeof(Vector2) * vertices;

				} else {
					glDisableVertexAttribArray(VS::ARRAY_TEX_UV2);
				}

				glEnableVertexAttribArray(VS::ARRAY_VERTEX);
				glBufferSubData(GL_ARRAY_BUFFER, buf_ofs, sizeof(Vector3) * vertices, c.vertices.ptr());
				glVertexAttribPointer(VS::ARRAY_VERTEX, 3, GL_FLOAT, false, sizeof(Vector3), CAST_INT_TO_UCHAR_PTR(buf_ofs));
				glDrawArrays(gl_primitive[c.primitive], 0, c.vertices.size());
			}

			if (restore_tex) {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, state.current_main_tex);
				restore_tex = false;
			}
		} break;
		case VS::INSTANCE_PARTICLES: {
			RasterizerStorageGLES3::Particles *particles = static_cast<RasterizerStorageGLES3::Particles *>(e->owner);
			RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);

			if (!particles->use_local_coords) { //not using local coordinates? then clear transform..
				state.scene_shader.set_uniform(SceneShaderGLES3::WORLD_TRANSFORM, Transform());
			}

			int amount = particles->amount;

			if (particles->draw_order == VS::PARTICLES_DRAW_ORDER_LIFETIME) {
				//split

				int stride = sizeof(float) * 4 * 6;
				int split = int(Math::ceil(particles->phase * particles->amount));

				if (amount - split > 0) {
					glEnableVertexAttribArray(8); //xform x
					glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 3));
					glVertexAttribDivisor(8, 1);
					glEnableVertexAttribArray(9); //xform y
					glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 4));
					glVertexAttribDivisor(9, 1);
					glEnableVertexAttribArray(10); //xform z
					glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 5));
					glVertexAttribDivisor(10, 1);
					glEnableVertexAttribArray(11); //color
					glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + 0));
					glVertexAttribDivisor(11, 1);
					glEnableVertexAttribArray(12); //custom
					glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 2));
					glVertexAttribDivisor(12, 1);
#ifdef DEBUG_ENABLED

					if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
						glDrawElementsInstanced(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr, amount - split);
						storage->info.render.vertices_count += s->index_array_len * (amount - split);
					} else
#endif
							if (s->index_array_len > 0) {

						glDrawElementsInstanced(gl_primitive[s->primitive], s->index_array_len, (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr, amount - split);

						storage->info.render.vertices_count += s->index_array_len * (amount - split);

					} else {
						glDrawArraysInstanced(gl_primitive[s->primitive], 0, s->array_len, amount - split);

						storage->info.render.vertices_count += s->array_len * (amount - split);
					}
				}

				if (split > 0) {
					glEnableVertexAttribArray(8); //xform x
					glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 3));
					glVertexAttribDivisor(8, 1);
					glEnableVertexAttribArray(9); //xform y
					glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 4));
					glVertexAttribDivisor(9, 1);
					glEnableVertexAttribArray(10); //xform z
					glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 5));
					glVertexAttribDivisor(10, 1);
					glEnableVertexAttribArray(11); //color
					glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, nullptr);
					glVertexAttribDivisor(11, 1);
					glEnableVertexAttribArray(12); //custom
					glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 2));
					glVertexAttribDivisor(12, 1);
#ifdef DEBUG_ENABLED

					if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
						glDrawElementsInstanced(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr, split);
						storage->info.render.vertices_count += s->index_array_len * split;
					} else
#endif
							if (s->index_array_len > 0) {

						glDrawElementsInstanced(gl_primitive[s->primitive], s->index_array_len, (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr, split);

						storage->info.render.vertices_count += s->index_array_len * split;

					} else {
						glDrawArraysInstanced(gl_primitive[s->primitive], 0, s->array_len, split);

						storage->info.render.vertices_count += s->array_len * split;
					}
				}

			} else {
#ifdef DEBUG_ENABLED

				if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
					glDrawElementsInstanced(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr, amount);
					storage->info.render.vertices_count += s->index_array_len * amount;
				} else
#endif

						if (s->index_array_len > 0) {

					glDrawElementsInstanced(gl_primitive[s->primitive], s->index_array_len, (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT, nullptr, amount);

					storage->info.render.vertices_count += s->index_array_len * amount;

				} else {
					glDrawArraysInstanced(gl_primitive[s->primitive], 0, s->array_len, amount);

					storage->info.render.vertices_count += s->array_len * amount;
				}
			}

		} break;
		default: {
		}
	}
}

void RasterizerSceneGLES3::_setup_light(RenderList::Element *e, const Transform &p_view_transform) {
	int maxobj = state.max_forward_lights_per_object;
	int *omni_indices = (int *)alloca(maxobj * sizeof(int));
	int omni_count = 0;
	int *spot_indices = (int *)alloca(maxobj * sizeof(int));
	int spot_count = 0;
	int reflection_indices[16];
	int reflection_count = 0;

	int lc = e->instance->light_instances.size();
	if (lc) {
		const RID *lights = e->instance->light_instances.ptr();

		for (int i = 0; i < lc; i++) {
			LightInstance *li = light_instance_owner.getornull(lights[i]);
			if (!li || li->last_pass != render_pass) {
				continue; // Not visible
			}

			if (e->instance->baked_light && li->light_ptr->bake_mode == VS::LightBakeMode::LIGHT_BAKE_ALL) {
				continue; // This light is already included in the lightmap
			}

			if (li && li->light_ptr->type == VS::LIGHT_OMNI) {
				if (omni_count < maxobj && e->instance->layer_mask & li->light_ptr->cull_mask) {
					omni_indices[omni_count++] = li->light_index;
				}
			}

			if (li && li->light_ptr->type == VS::LIGHT_SPOT) {
				if (spot_count < maxobj && e->instance->layer_mask & li->light_ptr->cull_mask) {
					spot_indices[spot_count++] = li->light_index;
				}
			}
		}
	}

	state.scene_shader.set_uniform(SceneShaderGLES3::OMNI_LIGHT_COUNT, omni_count);

	if (omni_count) {
		glUniform1iv(state.scene_shader.get_uniform(SceneShaderGLES3::OMNI_LIGHT_INDICES), omni_count, omni_indices);
	}

	state.scene_shader.set_uniform(SceneShaderGLES3::SPOT_LIGHT_COUNT, spot_count);
	if (spot_count) {
		glUniform1iv(state.scene_shader.get_uniform(SceneShaderGLES3::SPOT_LIGHT_INDICES), spot_count, spot_indices);
	}

	int rc = e->instance->reflection_probe_instances.size();

	if (rc) {
		const RID *reflections = e->instance->reflection_probe_instances.ptr();

		for (int i = 0; i < rc; i++) {
			ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getptr(reflections[i]);
			if (rpi->last_pass != render_pass) { //not visible
				continue;
			}

			if (reflection_count < maxobj) {
				reflection_indices[reflection_count++] = rpi->reflection_index;
			}
		}
	}

	state.scene_shader.set_uniform(SceneShaderGLES3::REFLECTION_COUNT, reflection_count);
	if (reflection_count) {
		glUniform1iv(state.scene_shader.get_uniform(SceneShaderGLES3::REFLECTION_INDICES), reflection_count, reflection_indices);
	}

	int gi_probe_count = e->instance->gi_probe_instances.size();
	if (gi_probe_count) {
		const RID *ridp = e->instance->gi_probe_instances.ptr();

		GIProbeInstance *gipi = gi_probe_instance_owner.getptr(ridp[0]);

		float bias_scale = e->instance->baked_light ? 1 : 0;
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 10);
		glBindTexture(GL_TEXTURE_3D, gipi->tex_cache);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_XFORM1, gipi->transform_to_data * p_view_transform);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_BOUNDS1, gipi->bounds);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_MULTIPLIER1, gipi->probe ? gipi->probe->dynamic_range * gipi->probe->energy : 0.0);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_BIAS1, gipi->probe ? gipi->probe->bias * bias_scale : 0.0);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_NORMAL_BIAS1, gipi->probe ? gipi->probe->normal_bias * bias_scale : 0.0);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_BLEND_AMBIENT1, gipi->probe ? !gipi->probe->interior : false);
		state.scene_shader.set_uniform(SceneShaderGLES3::GI_PROBE_CELL_SIZE1, gipi->cell_size_cache);
	} else if (!e->instance->lightmap_capture_data.empty()) {
		glUniform4fv(state.scene_shader.get_uniform_location(SceneShaderGLES3::LIGHTMAP_CAPTURES), 12, (const GLfloat *)e->instance->lightmap_capture_data.ptr());

	} else if (e->instance->lightmap.is_valid()) {
		RasterizerStorageGLES3::Texture *lightmap = storage->texture_owner.getornull(e->instance->lightmap);
		RasterizerStorageGLES3::LightmapCapture *capture = storage->lightmap_capture_data_owner.getornull(e->instance->lightmap_capture->base);

		if (lightmap && capture) {
			if (e->instance->lightmap_slice == -1) {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 10);
				glBindTexture(GL_TEXTURE_2D, lightmap->tex_id);
			} else {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 11);
				glBindTexture(GL_TEXTURE_2D_ARRAY, lightmap->tex_id);
				state.scene_shader.set_uniform(SceneShaderGLES3::LIGHTMAP_LAYER, e->instance->lightmap_slice);
			}
			const Rect2 &uvr = e->instance->lightmap_uv_rect;
			state.scene_shader.set_uniform(SceneShaderGLES3::LIGHTMAP_UV_RECT, Color(uvr.get_position().x, uvr.get_position().y, uvr.get_size().x, uvr.get_size().y));
			if (storage->config.use_lightmap_filter_bicubic) {
				state.scene_shader.set_uniform(SceneShaderGLES3::LIGHTMAP_TEXTURE_SIZE, Vector2(lightmap->width, lightmap->height));
			}
			state.scene_shader.set_uniform(SceneShaderGLES3::LIGHTMAP_ENERGY, capture->energy);
		}
	}
}

void RasterizerSceneGLES3::_set_cull(bool p_front, bool p_disabled, bool p_reverse_cull) {
	bool front = p_front;
	if (p_reverse_cull) {
		front = !front;
	}

	if (p_disabled != state.cull_disabled) {
		if (p_disabled) {
			glDisable(GL_CULL_FACE);
		} else {
			glEnable(GL_CULL_FACE);
		}

		state.cull_disabled = p_disabled;
	}

	if (front != state.cull_front) {
		glCullFace(front ? GL_FRONT : GL_BACK);
		state.cull_front = front;
	}
}

void RasterizerSceneGLES3::_render_list(RenderList::Element **p_elements, int p_element_count, const Transform &p_view_transform, const CameraMatrix &p_projection, RasterizerStorageGLES3::Sky *p_sky, bool p_reverse_cull, bool p_alpha_pass, bool p_shadow, bool p_directional_add, bool p_directional_shadows) {
	glBindBufferBase(GL_UNIFORM_BUFFER, 0, state.scene_ubo); //bind globals ubo

	bool use_radiance_map = false;
	if (!p_shadow && !p_directional_add) {
		glBindBufferBase(GL_UNIFORM_BUFFER, 2, state.env_radiance_ubo); //bind environment radiance info

		if (p_sky != nullptr) {
			if (storage->config.use_texture_array_environment) {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 3);
				glBindTexture(GL_TEXTURE_2D_ARRAY, p_sky->radiance);
			} else {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 2);
				glBindTexture(GL_TEXTURE_2D, p_sky->radiance);
			}
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 7);
			glBindTexture(GL_TEXTURE_2D, p_sky->irradiance);
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, true);
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP_ARRAY, storage->config.use_texture_array_environment);
			use_radiance_map = true;
		} else {
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, false);
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP_ARRAY, false);
		}
	} else {
		state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, false);
		state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP_ARRAY, false);
	}

	state.cull_front = false;
	state.cull_disabled = false;
	glCullFace(GL_BACK);
	glEnable(GL_CULL_FACE);

	state.current_depth_test = true;
	glEnable(GL_DEPTH_TEST);

	state.current_blend_mode = -1;
	state.current_line_width = -1;
	state.current_depth_draw = -1;

	RasterizerStorageGLES3::Material *prev_material = nullptr;
	RasterizerStorageGLES3::Geometry *prev_geometry = nullptr;
	RasterizerStorageGLES3::GeometryOwner *prev_owner = nullptr;
	VS::InstanceType prev_base_type = VS::INSTANCE_MAX;

	int current_blend_mode = -1;

	uint32_t prev_shading = 0xFFFFFFFF;
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADELESS, true); //by default unshaded (easier to set)
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_LOW, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_HIGH, false);

	RasterizerStorageGLES3::Skeleton *prev_skeleton = nullptr;
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_SKELETON, false);

	bool first = true;
	bool prev_use_instancing = false;
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_INSTANCING, false);
	bool prev_octahedral_compression = false;
	state.scene_shader.set_conditional(SceneShaderGLES3::ENABLE_OCTAHEDRAL_COMPRESSION, false);

	storage->info.render.draw_call_count += p_element_count;
	bool prev_opaque_prepass = false;
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_OPAQUE_PREPASS, false);

	const AABB *instance_aabb = nullptr;

	bool allow_blob_shadows = VSG::scene->are_blob_shadows_active() && !p_shadow;

	for (int i = 0; i < p_element_count; i++) {
		RenderList::Element *e = p_elements[i];
		RasterizerStorageGLES3::Material *material = e->material;

		if (material && material->shader && material->shader->is_raw_glsl) {
			RasterizerStorageGLES3::Shader *rshader = material->shader;
			if (!rshader->valid || (rshader->raw_program == 0 && rshader->raw_compute_program == 0) || p_directional_add) {
				if (ShaderGLES3::get_active()) {
					ShaderGLES3::get_active()->unbind();
				}
				prev_material = nullptr;
				prev_geometry = nullptr;
				prev_owner = nullptr;
				prev_base_type = VS::INSTANCE_MAX;
				prev_shading = 0xFFFFFFFF;
				prev_skeleton = nullptr;
				prev_use_instancing = false;
				prev_octahedral_compression = false;
				prev_opaque_prepass = false;
				first = true;
				continue;
			}

			auto upload_cm = [](GLint p_loc, const CameraMatrix &p_cm) {
				float m[16];
				for (int c = 0; c < 4; c++) {
					for (int r = 0; r < 4; r++) {
						m[c * 4 + r] = (float)p_cm.matrix[c][r];
					}
				}
				glUniformMatrix4fv(p_loc, 1, GL_FALSE, m);
			};
			auto upload_xf = [](GLint p_loc, const Transform &p_t) {
				float m[16] = {
					(float)p_t.basis.elements[0][0], (float)p_t.basis.elements[1][0], (float)p_t.basis.elements[2][0], 0.0f,
					(float)p_t.basis.elements[0][1], (float)p_t.basis.elements[1][1], (float)p_t.basis.elements[2][1], 0.0f,
					(float)p_t.basis.elements[0][2], (float)p_t.basis.elements[1][2], (float)p_t.basis.elements[2][2], 0.0f,
					(float)p_t.origin.x, (float)p_t.origin.y, (float)p_t.origin.z, 1.0f
				};
				glUniformMatrix4fv(p_loc, 1, GL_FALSE, m);
			};
			auto upload_mat3 = [](GLint p_loc, const Basis &p_b) {
				float nm[9] = {
					(float)p_b.elements[0][0], (float)p_b.elements[1][0], (float)p_b.elements[2][0],
					(float)p_b.elements[0][1], (float)p_b.elements[1][1], (float)p_b.elements[2][1],
					(float)p_b.elements[0][2], (float)p_b.elements[1][2], (float)p_b.elements[2][2]
				};
				glUniformMatrix3fv(p_loc, 1, GL_FALSE, nm);
			};

			static uint64_t s_raw_last_frame = 0;
			static uint64_t s_raw_last_usec = 0;
			static float s_raw_delta_time = 0.0f;
			if (storage->frame.count != s_raw_last_frame) {
				uint64_t now = OS::get_singleton()->get_ticks_usec();
				s_raw_delta_time = (s_raw_last_usec != 0 && now >= s_raw_last_usec) ? (float)((now - s_raw_last_usec) / 1000000.0) : 0.0f;
				s_raw_last_usec = now;
				s_raw_last_frame = storage->frame.count;
			}

			Transform view_xf = p_view_transform.affine_inverse();
			const Transform &model_xf = e->instance->transform;

			int tc_mat = material->textures.size();
			const RID *mtex_mat = material->textures.ptr();
			auto resolve_raw_tex_ex = [&](int p_slot, GLenum p_default_target, GLuint &r_tex, GLenum &r_target, GLenum &r_int_fmt, bool &r_compressed, uint32_t &r_rid_id, uint32_t &r_version, int &r_w, int &r_h, int &r_d, bool &r_dynamic) {
				r_tex = 0;
				r_target = p_default_target;
				r_int_fmt = 0;
				r_compressed = false;
				r_rid_id = 0;
				r_version = 0;
				r_w = 0;
				r_h = 0;
				r_d = 1;
				r_dynamic = false;
				if (p_slot >= 0 && p_slot < tc_mat && mtex_mat[p_slot].is_valid()) {
					RID tid = mtex_mat[p_slot];
					if (storage->texture_owner.owns(tid)) {
						RasterizerStorageGLES3::Texture *t = storage->texture_owner.getornull(tid);
						if (t) {
							t = t->get_ptr();
							if (t->render_target) {
								t->render_target->used_in_frame = true;
								r_dynamic = true;
							}
							r_target = t->target;
							r_tex = t->tex_id;
							r_int_fmt = t->gl_internal_format_cache;
							r_compressed = t->compressed;
							r_rid_id = tid.get_id();
							r_version = t->version;
							r_w = t->width;
							r_h = t->height;
							r_d = MAX(1, t->depth);
						}
					} else if (GL43Server::get_singleton()) {
						uint32_t gl_tex = 0, gl_target = 0, gl_fmt = 0;
						if (GL43Server::get_singleton()->resolve_own_texture(tid, gl_tex, gl_target, gl_fmt, &r_w, &r_h, &r_d)) {
							r_tex = (GLuint)gl_tex;
							r_target = (GLenum)gl_target;
							r_int_fmt = (GLenum)gl_fmt;
							r_rid_id = tid.get_id();
						}
					}
				}
			};

			auto extract_floats_shared = [](const Variant &p_v, int p_count, double *r_out, bool p_linear_color) {
				for (int k = 0; k < p_count; k++) r_out[k] = 0.0;
				switch (p_v.get_type()) {
					case Variant::BOOL: r_out[0] = bool(p_v) ? 1.0 : 0.0; break;
					case Variant::INT: r_out[0] = (double)(int64_t)p_v; break;
					case Variant::REAL: r_out[0] = (double)p_v; break;
					case Variant::VECTOR2: { Vector2 v = p_v; if (p_count > 0) r_out[0] = v.x; if (p_count > 1) r_out[1] = v.y; } break;
					case Variant::VECTOR3: { Vector3 v = p_v; if (p_count > 0) r_out[0] = v.x; if (p_count > 1) r_out[1] = v.y; if (p_count > 2) r_out[2] = v.z; if (p_count > 3) r_out[3] = 1.0; } break;
					case Variant::COLOR: { Color c = p_v; if (p_linear_color) c = c.to_linear(); if (p_count > 0) r_out[0] = c.r; if (p_count > 1) r_out[1] = c.g; if (p_count > 2) r_out[2] = c.b; if (p_count > 3) r_out[3] = c.a; } break;
					case Variant::QUAT: { Quat q = p_v; if (p_count > 0) r_out[0] = q.x; if (p_count > 1) r_out[1] = q.y; if (p_count > 2) r_out[2] = q.z; if (p_count > 3) r_out[3] = q.w; } break;
					case Variant::RECT2: { Rect2 rc = p_v; if (p_count > 0) r_out[0] = rc.position.x; if (p_count > 1) r_out[1] = rc.position.y; if (p_count > 2) r_out[2] = rc.size.x; if (p_count > 3) r_out[3] = rc.size.y; } break;
					case Variant::PLANE: { Plane p = p_v; if (p_count > 0) r_out[0] = p.normal.x; if (p_count > 1) r_out[1] = p.normal.y; if (p_count > 2) r_out[2] = p.normal.z; if (p_count > 3) r_out[3] = p.d; } break;
					case Variant::POOL_INT_ARRAY: { PoolIntArray pa = p_v; int cnt = MIN(pa.size(), p_count); PoolIntArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k]; } break;
					case Variant::POOL_REAL_ARRAY: { PoolRealArray pa = p_v; int cnt = MIN(pa.size(), p_count); PoolRealArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k]; } break;
					case Variant::ARRAY: { Array a = p_v; int cnt = MIN(a.size(), p_count); for (int k = 0; k < cnt; k++) r_out[k] = (double)a[k]; } break;
					default: break;
				}
			};
			auto extract_ints_shared = [](const Variant &p_v, int p_count, int32_t *r_out, bool p_as_bool) {
				for (int k = 0; k < p_count; k++) r_out[k] = 0;
				switch (p_v.get_type()) {
					case Variant::BOOL: { int32_t bv = bool(p_v) ? 1 : 0; if (p_as_bool) { for (int k = 0; k < p_count; k++) r_out[k] = bv; } else { r_out[0] = bv; } } break;
					case Variant::INT: { int64_t iv = (int64_t)p_v; if (p_as_bool && p_count > 1) { for (int k = 0; k < p_count; k++) r_out[k] = ((iv & (1LL << k)) != 0) ? 1 : 0; } else { r_out[0] = (int32_t)iv; } } break;
					case Variant::REAL: r_out[0] = (int32_t)(double)p_v; break;
					case Variant::VECTOR2: { Vector2 v = p_v; if (p_count > 0) r_out[0] = (int32_t)v.x; if (p_count > 1) r_out[1] = (int32_t)v.y; } break;
					case Variant::VECTOR3: { Vector3 v = p_v; if (p_count > 0) r_out[0] = (int32_t)v.x; if (p_count > 1) r_out[1] = (int32_t)v.y; if (p_count > 2) r_out[2] = (int32_t)v.z; } break;
					case Variant::RECT2: { Rect2 rc = p_v; if (p_count > 0) r_out[0] = (int32_t)rc.position.x; if (p_count > 1) r_out[1] = (int32_t)rc.position.y; if (p_count > 2) r_out[2] = (int32_t)rc.size.x; if (p_count > 3) r_out[3] = (int32_t)rc.size.y; } break;
					case Variant::PLANE: { Plane p = p_v; if (p_count > 0) r_out[0] = (int32_t)p.normal.x; if (p_count > 1) r_out[1] = (int32_t)p.normal.y; if (p_count > 2) r_out[2] = (int32_t)p.normal.z; if (p_count > 3) r_out[3] = (int32_t)p.d; } break;
					case Variant::QUAT: { Quat q = p_v; if (p_count > 0) r_out[0] = (int32_t)q.x; if (p_count > 1) r_out[1] = (int32_t)q.y; if (p_count > 2) r_out[2] = (int32_t)q.z; if (p_count > 3) r_out[3] = (int32_t)q.w; } break;
					case Variant::COLOR: { Color c = p_v; if (p_count > 0) r_out[0] = (int32_t)c.r; if (p_count > 1) r_out[1] = (int32_t)c.g; if (p_count > 2) r_out[2] = (int32_t)c.b; if (p_count > 3) r_out[3] = (int32_t)c.a; } break;
					case Variant::POOL_INT_ARRAY: { PoolIntArray pa = p_v; int cnt = MIN(pa.size(), p_count); PoolIntArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) r_out[k] = r[k]; } break;
					case Variant::ARRAY: { Array a = p_v; int cnt = MIN(a.size(), p_count); for (int k = 0; k < cnt; k++) r_out[k] = (int32_t)(int64_t)a[k]; } break;
					default: break;
				}
				if (p_as_bool) { for (int k = 0; k < p_count; k++) r_out[k] = (r_out[k] != 0) ? 1 : 0; }
			};
			auto extract_uints_shared = [](const Variant &p_v, int p_count, uint32_t *r_out) {
				for (int k = 0; k < p_count; k++) r_out[k] = 0;
				switch (p_v.get_type()) {
					case Variant::BOOL: r_out[0] = bool(p_v) ? 1u : 0u; break;
					case Variant::INT: r_out[0] = (uint32_t)(int64_t)p_v; break;
					case Variant::REAL: r_out[0] = (uint32_t)MAX(0.0, (double)p_v); break;
					case Variant::VECTOR2: { Vector2 v = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)v.x); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)v.y); } break;
					case Variant::VECTOR3: { Vector3 v = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)v.x); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)v.y); if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)v.z); } break;
					case Variant::RECT2: { Rect2 rc = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)rc.position.x); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)rc.position.y); if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)rc.size.x); if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)rc.size.y); } break;
					case Variant::PLANE: { Plane p = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)p.normal.x); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)p.normal.y); if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)p.normal.z); if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)p.d); } break;
					case Variant::QUAT: { Quat q = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)q.x); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)q.y); if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)q.z); if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)q.w); } break;
					case Variant::COLOR: { Color c = p_v; if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0f, c.r); if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0f, c.g); if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0f, c.b); if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0f, c.a); } break;
					case Variant::POOL_INT_ARRAY: { PoolIntArray pa = p_v; int cnt = MIN(pa.size(), p_count); PoolIntArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) r_out[k] = (uint32_t)r[k]; } break;
					case Variant::ARRAY: { Array a = p_v; int cnt = MIN(a.size(), p_count); for (int k = 0; k < cnt; k++) r_out[k] = (uint32_t)(int64_t)a[k]; } break;
					default: break;
				}
			};
			auto extract_matrix_shared = [](const Variant &p_v, int p_cols, int p_rows, double *r_out) {
				int total = p_cols * p_rows;
				for (int k = 0; k < total; k++) r_out[k] = 0.0;
				switch (p_v.get_type()) {
					case Variant::TRANSFORM2D: {
						Transform2D t = p_v;
						int max_c = MIN(3, p_cols), max_r = MIN(2, p_rows);
						for (int c = 0; c < max_c; c++) for (int r = 0; r < max_r; r++) r_out[c * p_rows + r] = t.elements[c][r];
						if (p_cols >= 3 && p_rows >= 3) r_out[2 * p_rows + 2] = 1.0;
					} break;
					case Variant::BASIS: {
						Basis b = p_v;
						int max_c = MIN(3, p_cols), max_r = MIN(3, p_rows);
						for (int c = 0; c < max_c; c++) for (int r = 0; r < max_r; r++) r_out[c * p_rows + r] = b.elements[r][c];
						if (p_cols == 4 && p_rows == 4) r_out[15] = 1.0;
					} break;
					case Variant::TRANSFORM: {
						Transform t = p_v;
						int max_c = MIN(3, p_cols), max_r = MIN(3, p_rows);
						for (int c = 0; c < max_c; c++) for (int r = 0; r < max_r; r++) r_out[c * p_rows + r] = t.basis.elements[r][c];
						if (p_cols >= 4) {
							for (int r = 0; r < max_r; r++) r_out[3 * p_rows + r] = t.origin[r];
							if (p_rows == 4) r_out[3 * 4 + 3] = 1.0;
						}
					} break;
					case Variant::POOL_REAL_ARRAY: { PoolRealArray pa = p_v; int cnt = MIN(pa.size(), total); PoolRealArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k]; } break;
					case Variant::ARRAY: { Array a = p_v; int cnt = MIN(a.size(), total); for (int k = 0; k < cnt; k++) r_out[k] = (double)a[k]; } break;
					default: break;
				}
			};
			auto upload_scalar_vec_mat_uniform = [&](const RasterizerStorageGLES3::Shader::RawUniform &ru, const Variant &val) {
				bool is_double_type = false, is_bool_type = false, is_int_type = false, is_uint_type = false;
				int vec_comps = 0, mat_cols = 0, mat_rows = 0;
				switch (ru.gl_type) {
					case GL_BOOL: is_bool_type = true; vec_comps = 1; break;
					case GL_BOOL_VEC2: is_bool_type = true; vec_comps = 2; break;
					case GL_BOOL_VEC3: is_bool_type = true; vec_comps = 3; break;
					case GL_BOOL_VEC4: is_bool_type = true; vec_comps = 4; break;
					case GL_INT: is_int_type = true; vec_comps = 1; break;
					case GL_INT_VEC2: is_int_type = true; vec_comps = 2; break;
					case GL_INT_VEC3: is_int_type = true; vec_comps = 3; break;
					case GL_INT_VEC4: is_int_type = true; vec_comps = 4; break;
					case GL_UNSIGNED_INT: is_uint_type = true; vec_comps = 1; break;
					case GL_UNSIGNED_INT_VEC2: is_uint_type = true; vec_comps = 2; break;
					case GL_UNSIGNED_INT_VEC3: is_uint_type = true; vec_comps = 3; break;
					case GL_UNSIGNED_INT_VEC4: is_uint_type = true; vec_comps = 4; break;
					case GL_DOUBLE: is_double_type = true;
					case GL_FLOAT: vec_comps = 1; break;
					case GL_DOUBLE_VEC2: is_double_type = true;
					case GL_FLOAT_VEC2: vec_comps = 2; break;
					case GL_DOUBLE_VEC3: is_double_type = true;
					case GL_FLOAT_VEC3: vec_comps = 3; break;
					case GL_DOUBLE_VEC4: is_double_type = true;
					case GL_FLOAT_VEC4: vec_comps = 4; break;
					case GL_DOUBLE_MAT2: is_double_type = true;
					case GL_FLOAT_MAT2: mat_cols = 2; mat_rows = 2; break;
					case GL_DOUBLE_MAT3: is_double_type = true;
					case GL_FLOAT_MAT3: mat_cols = 3; mat_rows = 3; break;
					case GL_DOUBLE_MAT4: is_double_type = true;
					case GL_FLOAT_MAT4: mat_cols = 4; mat_rows = 4; break;
					case GL_DOUBLE_MAT2x3: is_double_type = true;
					case GL_FLOAT_MAT2x3: mat_cols = 2; mat_rows = 3; break;
					case GL_DOUBLE_MAT2x4: is_double_type = true;
					case GL_FLOAT_MAT2x4: mat_cols = 2; mat_rows = 4; break;
					case GL_DOUBLE_MAT3x2: is_double_type = true;
					case GL_FLOAT_MAT3x2: mat_cols = 3; mat_rows = 2; break;
					case GL_DOUBLE_MAT3x4: is_double_type = true;
					case GL_FLOAT_MAT3x4: mat_cols = 3; mat_rows = 4; break;
					case GL_DOUBLE_MAT4x2: is_double_type = true;
					case GL_FLOAT_MAT4x2: mat_cols = 4; mat_rows = 2; break;
					case GL_DOUBLE_MAT4x3: is_double_type = true;
					case GL_FLOAT_MAT4x3: mat_cols = 4; mat_rows = 3; break;
					default: break;
				}
				if (is_double_type) s_double_uniform_procs.ensure_loaded();
				const int n = MAX(1, ru.array_size);

				if (mat_cols > 0 && mat_rows > 0) {
					int stride = mat_cols * mat_rows;
					Vector<double> dbuf;
					dbuf.resize(n * stride);
					double *ddst = dbuf.ptrw();
					memset(ddst, 0, sizeof(double) * dbuf.size());
					if (ru.array_size == 1) extract_matrix_shared(val, mat_cols, mat_rows, ddst);
					else if (val.get_type() == Variant::ARRAY) { Array arr = val; int cnt = MIN(arr.size(), n); for (int ai = 0; ai < cnt; ai++) extract_matrix_shared(arr[ai], mat_cols, mat_rows, ddst + ai * stride); }
					else if (val.get_type() == Variant::POOL_REAL_ARRAY) { PoolRealArray pa = val; int cnt = MIN(pa.size(), n * stride); PoolRealArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) ddst[k] = (double)r[k]; }

					if (is_double_type) {
						if (mat_cols == 2 && mat_rows == 2 && s_double_uniform_procs.m2dv) s_double_uniform_procs.m2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 3 && s_double_uniform_procs.m3dv) s_double_uniform_procs.m3dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 4 && s_double_uniform_procs.m4dv) s_double_uniform_procs.m4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 2 && mat_rows == 3 && s_double_uniform_procs.m2x3dv) s_double_uniform_procs.m2x3dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 2 && mat_rows == 4 && s_double_uniform_procs.m2x4dv) s_double_uniform_procs.m2x4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 2 && s_double_uniform_procs.m3x2dv) s_double_uniform_procs.m3x2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 4 && s_double_uniform_procs.m3x4dv) s_double_uniform_procs.m3x4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 2 && s_double_uniform_procs.m4x2dv) s_double_uniform_procs.m4x2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 3 && s_double_uniform_procs.m4x3dv) s_double_uniform_procs.m4x3dv(ru.location, n, GL_FALSE, ddst);
					} else {
						Vector<float> fbuf;
						fbuf.resize(n * stride);
						float *fdst = fbuf.ptrw();
						for (int k = 0; k < n * stride; k++) fdst[k] = (float)ddst[k];
						if (mat_cols == 2 && mat_rows == 2) glUniformMatrix2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 3) glUniformMatrix3fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 4) glUniformMatrix4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 2 && mat_rows == 3) glUniformMatrix2x3fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 2 && mat_rows == 4) glUniformMatrix2x4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 2) glUniformMatrix3x2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 4) glUniformMatrix3x4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 2) glUniformMatrix4x2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 3) glUniformMatrix4x3fv(ru.location, n, GL_FALSE, fdst);
					}
					return;
				}
				if (is_bool_type || is_int_type) {
					Vector<GLint> ibuf;
					ibuf.resize(n * vec_comps);
					GLint *idst = ibuf.ptrw();
					memset(idst, 0, sizeof(GLint) * ibuf.size());
					if (!ru.is_array) extract_ints_shared(val, vec_comps, idst, is_bool_type);
					else if (val.get_type() == Variant::ARRAY) { Array arr = val; int cnt = MIN(arr.size(), n); for (int ai = 0; ai < cnt; ai++) extract_ints_shared(arr[ai], vec_comps, idst + ai * vec_comps, is_bool_type); }
					else if (val.get_type() == Variant::POOL_INT_ARRAY) {
						PoolIntArray pa = val;
						if (is_bool_type && vec_comps > 1 && pa.size() <= n) {
							int cnt = MIN(pa.size(), n); PoolIntArray::Read r = pa.read();
							for (int ai = 0; ai < cnt; ai++) for (int c = 0; c < vec_comps; c++) idst[ai * vec_comps + c] = ((r[ai] & (1 << c)) != 0) ? 1 : 0;
						} else {
							int cnt = MIN(pa.size(), n * vec_comps); PoolIntArray::Read r = pa.read();
							for (int k = 0; k < cnt; k++) idst[k] = is_bool_type ? (r[k] != 0 ? 1 : 0) : r[k];
						}
					}
					if (vec_comps == 1) glUniform1iv(ru.location, n, idst);
					else if (vec_comps == 2) glUniform2iv(ru.location, n, idst);
					else if (vec_comps == 3) glUniform3iv(ru.location, n, idst);
					else if (vec_comps == 4) glUniform4iv(ru.location, n, idst);
					return;
				}
				if (is_uint_type) {
					Vector<GLuint> ubuf;
					ubuf.resize(n * vec_comps);
					GLuint *udst = ubuf.ptrw();
					memset(udst, 0, sizeof(GLuint) * ubuf.size());
					if (!ru.is_array) extract_uints_shared(val, vec_comps, udst);
					else if (val.get_type() == Variant::ARRAY) { Array arr = val; int cnt = MIN(arr.size(), n); for (int ai = 0; ai < cnt; ai++) extract_uints_shared(arr[ai], vec_comps, udst + ai * vec_comps); }
					else if (val.get_type() == Variant::POOL_INT_ARRAY) { PoolIntArray pa = val; int cnt = MIN(pa.size(), n * vec_comps); PoolIntArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) udst[k] = (GLuint)r[k]; }
					if (vec_comps == 1) glUniform1uiv(ru.location, n, udst);
					else if (vec_comps == 2) glUniform2uiv(ru.location, n, udst);
					else if (vec_comps == 3) glUniform3uiv(ru.location, n, udst);
					else if (vec_comps == 4) glUniform4uiv(ru.location, n, udst);
					return;
				}
				if (vec_comps > 0) {
					Vector<double> dbuf;
					dbuf.resize(n * vec_comps);
					double *ddst = dbuf.ptrw();
					memset(ddst, 0, sizeof(double) * dbuf.size());
					if (!ru.is_array) extract_floats_shared(val, vec_comps, ddst, true);
					else if (val.get_type() == Variant::ARRAY) { Array arr = val; int cnt = MIN(arr.size(), n); for (int ai = 0; ai < cnt; ai++) extract_floats_shared(arr[ai], vec_comps, ddst + ai * vec_comps, true); }
					else if (val.get_type() == Variant::POOL_REAL_ARRAY) { PoolRealArray pa = val; int cnt = MIN(pa.size(), n * vec_comps); PoolRealArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) ddst[k] = (double)r[k]; }
					else if (val.get_type() == Variant::POOL_VECTOR2_ARRAY && vec_comps == 2) { PoolVector2Array pa = val; int cnt = MIN(pa.size(), n); PoolVector2Array::Read r = pa.read(); for (int ai = 0; ai < cnt; ai++) { ddst[ai * 2 + 0] = r[ai].x; ddst[ai * 2 + 1] = r[ai].y; } }
					else if (val.get_type() == Variant::POOL_VECTOR3_ARRAY && vec_comps >= 3) { PoolVector3Array pa = val; int cnt = MIN(pa.size(), n); PoolVector3Array::Read r = pa.read(); for (int ai = 0; ai < cnt; ai++) { ddst[ai * vec_comps + 0] = r[ai].x; ddst[ai * vec_comps + 1] = r[ai].y; ddst[ai * vec_comps + 2] = r[ai].z; if (vec_comps == 4) ddst[ai * 4 + 3] = 1.0; } }
					else if (val.get_type() == Variant::POOL_COLOR_ARRAY && vec_comps >= 3) { PoolColorArray pa = val; int cnt = MIN(pa.size(), n); PoolColorArray::Read r = pa.read(); for (int ai = 0; ai < cnt; ai++) { Color c = r[ai].to_linear(); ddst[ai * vec_comps + 0] = c.r; ddst[ai * vec_comps + 1] = c.g; ddst[ai * vec_comps + 2] = c.b; if (vec_comps == 4) ddst[ai * 4 + 3] = c.a; } }

					if (is_double_type) {
						if (vec_comps == 1 && s_double_uniform_procs.u1dv) s_double_uniform_procs.u1dv(ru.location, n, ddst);
						else if (vec_comps == 2 && s_double_uniform_procs.u2dv) s_double_uniform_procs.u2dv(ru.location, n, ddst);
						else if (vec_comps == 3 && s_double_uniform_procs.u3dv) s_double_uniform_procs.u3dv(ru.location, n, ddst);
						else if (vec_comps == 4 && s_double_uniform_procs.u4dv) s_double_uniform_procs.u4dv(ru.location, n, ddst);
					} else {
						Vector<float> fbuf;
						fbuf.resize(n * vec_comps);
						float *fdst = fbuf.ptrw();
						for (int k = 0; k < n * vec_comps; k++) fdst[k] = (float)ddst[k];
						if (vec_comps == 1) glUniform1fv(ru.location, n, fdst);
						else if (vec_comps == 2) glUniform2fv(ru.location, n, fdst);
						else if (vec_comps == 3) glUniform3fv(ru.location, n, fdst);
						else if (vec_comps == 4) glUniform4fv(ru.location, n, fdst);
					}
				}
			};

			// Dispatch [compute] stage on SharedGL43Context (only in color pass, not shadow/depth-only passes)
			GLboolean cmask[4] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
			glGetBooleanv(GL_COLOR_WRITEMASK, cmask);
			bool is_depth_only_pass = (!cmask[0] && !cmask[1] && !cmask[2] && !cmask[3]);

			if (!is_depth_only_pass && rshader->raw_compute_program != 0 && rshader->raw_compute_valid) {
				RawComputeMaterialState &cstate = s_raw_compute_material_states[(uintptr_t)material];
				if (cstate.shader_ptr != rshader || cstate.shader_version != rshader->version) {
					cstate.shader_ptr = rshader;
					cstate.shader_version = rshader->version;
					cstate.dispatch_count = 0;
				}
				bool should_dispatch = (!rshader->raw_compute_once || cstate.dispatch_count == 0);

				if (should_dispatch) {
					const RasterizerStorageGLES3::Shader::RawComputeBuiltins &rcb = rshader->raw_compute_builtins;
					const RasterizerStorageGLES3::Shader::RawUniform *rcu_ptr = rshader->raw_compute_uniforms.ptr();
					int rcu_count = rshader->raw_compute_uniforms.size();

					struct ResolvedComputeImg {
						GLuint tex = 0;
						GLenum target = GL_TEXTURE_2D;
						GLenum img_fmt = GL_RGBA8;
					};
					Vector<ResolvedComputeImg> resolved_imgs;
					resolved_imgs.resize(rshader->raw_compute_image_count);
					int auto_img_w = 0, auto_img_h = 0, auto_img_d = 1;

					// Pre-resolve & convert any image* uniforms on the main GL 3.3 context before switching to GL 4.3
					for (int ui = 0; ui < rcu_count; ui++) {
						const RasterizerStorageGLES3::Shader::RawUniform &ru = rcu_ptr[ui];
						if (ru.img_unit < 0) {
							continue;
						}
						for (int k = 0; k < ru.array_size; k++) {
							int unit = ru.img_unit + k;
							GLuint tex = 0;
							GLenum target = GL_TEXTURE_2D;
							GLenum int_fmt = 0;
							bool compressed = false, dynamic = false;
							uint32_t rid_id = 0, version = 0;
							int tw = 0, th = 0, td = 1;
							resolve_raw_tex_ex(ru.tex_slot + k, GL_TEXTURE_2D, tex, target, int_fmt, compressed, rid_id, version, tw, th, td, dynamic);

#ifdef GLES_OVER_GL
							if (tex != 0 && int_fmt == 0) {
								GLint queried = 0;
								WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
								glBindTexture(target, tex);
								glGetTexLevelParameteriv(target, 0, GL_TEXTURE_INTERNAL_FORMAT, &queried);
								glBindTexture(target, 0);
								int_fmt = (GLenum)queried;
							}
#endif
							GLenum img_fmt = int_fmt ? _sanitize_raw_image_format(int_fmt, compressed) : GL_RGBA8;
							if (tex != 0 && img_fmt == 0 && target == GL_TEXTURE_2D && tw > 0 && th > 0) {
								GLenum conv_fmt = GL_RGBA8;
								GLuint conv_tex = s_raw_image_convert_cache.get_converted_rgba(rid_id, tex, int_fmt, tw, th, version, dynamic, storage->frame.count, conv_fmt);
								if (conv_tex != 0) {
									tex = conv_tex;
									img_fmt = conv_fmt;
								}
							}
							if (unit < resolved_imgs.size()) {
								resolved_imgs.write[unit] = { tex, target, img_fmt };
							}
							if (auto_img_w == 0 && tex != 0 && tw > 0 && th > 0) {
								auto_img_w = tw;
								auto_img_h = th;
								auto_img_d = MAX(1, td);
							}
						}
					}

					// Resolve built-in writable image formats on main context
					auto resolve_rt_image_tex = [&](GLint p_loc, RID p_rid, GLuint &r_tid, GLenum &r_fmt) {
						r_tid = 0;
						r_fmt = GL_RGBA8;
						if (p_loc < 0 || !p_rid.is_valid()) {
							return;
						}
						RasterizerStorageGLES3::Texture *bt = storage->texture_owner.getornull(p_rid);
						if (bt) bt = bt->get_ptr();
						if (!bt || bt->tex_id == 0) {
							return;
						}
						r_tid = bt->tex_id;
						GLenum fmt = bt->gl_internal_format_cache;
#ifdef GLES_OVER_GL
						if (fmt == 0) {
							GLint q = 0;
							WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
							glBindTexture(GL_TEXTURE_2D, r_tid);
							glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &q);
							glBindTexture(GL_TEXTURE_2D, 0);
							fmt = (GLenum)q;
						}
#endif
						r_fmt = fmt ? _sanitize_raw_image_format(fmt, false) : GL_RGBA8;
					};

					RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
					GLuint bi_scr_tex = 0, bi_diff_tex = 0, bi_spec_tex = 0, bi_norm_tex = 0, bi_sss_tex = 0, bi_cust_tex = 0, bi_sln_tex = 0;
					GLenum bi_scr_fmt = GL_RGBA8, bi_diff_fmt = GL_RGBA8, bi_spec_fmt = GL_RGBA8, bi_norm_fmt = GL_RGBA8, bi_sss_fmt = GL_RGBA8, bi_cust_fmt = GL_RGBA8, bi_sln_fmt = GL_RGBA8;
					if (rt) {
						if (rcb.screen_image >= 0 && rt->effects.mip_maps[0].sizes.size() > 0) {
							bi_scr_tex = rt->effects.mip_maps[0].color;
#ifdef GLES_OVER_GL
							if (bi_scr_tex != 0) {
								GLint q = 0;
								WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
								glBindTexture(GL_TEXTURE_2D, bi_scr_tex);
								glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_INTERNAL_FORMAT, &q);
								glBindTexture(GL_TEXTURE_2D, 0);
								bi_scr_fmt = q ? _sanitize_raw_image_format((GLenum)q, false) : GL_RGBA8;
							}
#endif
						}
						if (rt->buffers.active) {
							resolve_rt_image_tex(rcb.diffuse_image, rt->buffers.diffuse_texture, bi_diff_tex, bi_diff_fmt);
							resolve_rt_image_tex(rcb.specular_image, rt->buffers.specular_texture, bi_spec_tex, bi_spec_fmt);
							resolve_rt_image_tex(rcb.normal_image, rt->buffers.normal_texture, bi_norm_tex, bi_norm_fmt);
							resolve_rt_image_tex(rcb.sss_image, rt->buffers.sss_texture, bi_sss_tex, bi_sss_fmt);
							resolve_rt_image_tex(rcb.custom_image, rt->buffers.custom_texture, bi_cust_tex, bi_cust_fmt);
							resolve_rt_image_tex(rcb.sln_image, rt->buffers.sln_texture, bi_sln_tex, bi_sln_fmt);
						}
					}

					// Determine dispatch size & workgroup counts
					int lx = MAX(1, rshader->raw_compute_local_size[0]);
					int ly = MAX(1, rshader->raw_compute_local_size[1]);
					int lz = MAX(1, rshader->raw_compute_local_size[2]);
					int rt_w = rt ? MAX(1, rt->width) : 1;
					int rt_h = rt ? MAX(1, rt->height) : 1;

					int gx = 1, gy = 1, gz = 1;
					int disp_w = 1, disp_h = 1, disp_d = 1;

					const Map<StringName, Variant>::Element *V_groups = material->params.find("compute_groups");
					const Map<StringName, Variant>::Element *V_size = material->params.find("compute_size");
					if (V_groups && V_groups->get().get_type() == Variant::VECTOR3) {
						Vector3 vg = V_groups->get();
						gx = MAX(1, (int)vg.x);
						gy = MAX(1, (int)vg.y);
						gz = MAX(1, (int)vg.z);
						disp_w = gx * lx;
						disp_h = gy * ly;
						disp_d = gz * lz;
					} else if (V_size && V_size->get().get_type() == Variant::VECTOR3) {
						Vector3 vs = V_size->get();
						disp_w = MAX(1, (int)vs.x);
						disp_h = MAX(1, (int)vs.y);
						disp_d = MAX(1, (int)vs.z);
						gx = (disp_w + lx - 1) / lx;
						gy = (disp_h + ly - 1) / ly;
						gz = (disp_d + lz - 1) / lz;
					} else {
						switch (rshader->raw_compute_dispatch_mode) {
							case RasterizerStorageGLES3::Shader::COMPUTE_DISPATCH_GROUPS: {
								gx = MAX(1, rshader->raw_compute_dispatch_dims[0]);
								gy = MAX(1, rshader->raw_compute_dispatch_dims[1]);
								gz = MAX(1, rshader->raw_compute_dispatch_dims[2]);
								disp_w = gx * lx;
								disp_h = gy * ly;
								disp_d = gz * lz;
							} break;
							case RasterizerStorageGLES3::Shader::COMPUTE_DISPATCH_SIZE: {
								disp_w = MAX(1, rshader->raw_compute_dispatch_dims[0]);
								disp_h = MAX(1, rshader->raw_compute_dispatch_dims[1]);
								disp_d = MAX(1, rshader->raw_compute_dispatch_dims[2]);
								gx = (disp_w + lx - 1) / lx;
								gy = (disp_h + ly - 1) / ly;
								gz = (disp_d + lz - 1) / lz;
							} break;
							case RasterizerStorageGLES3::Shader::COMPUTE_DISPATCH_VIEWPORT: {
								disp_w = rt_w;
								disp_h = rt_h;
								disp_d = 1;
								gx = (disp_w + lx - 1) / lx;
								gy = (disp_h + ly - 1) / ly;
								gz = 1;
							} break;
							case RasterizerStorageGLES3::Shader::COMPUTE_DISPATCH_IMAGE:
							case RasterizerStorageGLES3::Shader::COMPUTE_DISPATCH_AUTO: {
								if (auto_img_w > 0 && auto_img_h > 0) {
									disp_w = auto_img_w;
									disp_h = auto_img_h;
									disp_d = auto_img_d;
								} else {
									disp_w = rt_w;
									disp_h = rt_h;
									disp_d = 1;
								}
								gx = (disp_w + lx - 1) / lx;
								gy = (disp_h + ly - 1) / ly;
								gz = (disp_d + lz - 1) / lz;
							} break;
						}
					}

					{
						SharedGL43Context::ScopedScope gl43;
						if (gl43.is_active()) {
							glUseProgram(rshader->raw_compute_program);

							auto upload_ivec3_typed = [](GLint p_loc, GLenum p_type, int p_x, int p_y, int p_z) {
								if (p_loc < 0) return;
								if (p_type == GL_UNSIGNED_INT_VEC3) {
									glUniform3ui(p_loc, (GLuint)p_x, (GLuint)p_y, (GLuint)p_z);
								} else if (p_type == GL_FLOAT_VEC3) {
									glUniform3f(p_loc, (GLfloat)p_x, (GLfloat)p_y, (GLfloat)p_z);
								} else {
									glUniform3i(p_loc, (GLint)p_x, (GLint)p_y, (GLint)p_z);
								}
							};

							// Compute-exclusive built-ins
							upload_ivec3_typed(rcb.dispatch_size, rcb.dispatch_size_type, disp_w, disp_h, disp_d);
							upload_ivec3_typed(rcb.workgroup_count, rcb.workgroup_count_type, gx, gy, gz);
							upload_ivec3_typed(rcb.local_size, rcb.local_size_type, lx, ly, lz);

							if (rcb.total_invocations >= 0) {
								uint64_t total_inv = (uint64_t)gx * (uint64_t)lx * (uint64_t)gy * (uint64_t)ly * (uint64_t)gz * (uint64_t)lz;
								if (rcb.total_invocations_type == GL_UNSIGNED_INT) {
									glUniform1ui(rcb.total_invocations, (GLuint)(total_inv & 0xFFFFFFFFULL));
								} else if (rcb.total_invocations_type == GL_FLOAT) {
									glUniform1f(rcb.total_invocations, (GLfloat)total_inv);
								} else {
									glUniform1i(rcb.total_invocations, (GLint)MIN(total_inv, (uint64_t)0x7FFFFFFFULL));
								}
							}
							if (rcb.compute_pixel_size >= 0) {
								glUniform2f(rcb.compute_pixel_size, 1.0f / MAX(1.0f, (float)disp_w), 1.0f / MAX(1.0f, (float)disp_h));
							}
							if (rcb.dispatch_count >= 0) {
								if (rcb.dispatch_count_is_uint) {
									glUniform1ui(rcb.dispatch_count, (GLuint)(cstate.dispatch_count & 0xFFFFFFFFULL));
								} else {
									glUniform1i(rcb.dispatch_count, (GLint)(cstate.dispatch_count & 0x7FFFFFFFULL));
								}
							}
							if (rcb.is_first_dispatch >= 0) {
								glUniform1i(rcb.is_first_dispatch, (cstate.dispatch_count == 0) ? 1 : 0);
							}
							if (rcb.random_seed >= 0) {
								uint32_t seed = (uint32_t)(storage->frame.count ^ (cstate.dispatch_count * 0x9e3779b9u));
								seed = (seed ^ 61u) ^ (seed >> 16);
								seed = seed + (seed << 3);
								seed = seed ^ (seed >> 4);
								seed = seed * 0x27d4eb2du;
								seed = seed ^ (seed >> 15);
								if (rcb.random_seed_type == GL_UNSIGNED_INT) {
									glUniform1ui(rcb.random_seed, (GLuint)seed);
								} else if (rcb.random_seed_type == GL_FLOAT) {
									glUniform1f(rcb.random_seed, (GLfloat)((double)seed / 4294967296.0));
								} else {
									glUniform1i(rcb.random_seed, (GLint)(seed & 0x7FFFFFFFu));
								}
							}

							// Shared scene/camera/time/render-state built-ins
							if (rcb.projection_matrix >= 0) upload_cm(rcb.projection_matrix, p_projection);
							if (rcb.inv_projection_matrix >= 0) upload_cm(rcb.inv_projection_matrix, p_projection.inverse());
							if (rcb.view_matrix >= 0) upload_xf(rcb.view_matrix, view_xf);
							if (rcb.camera_matrix >= 0) upload_xf(rcb.camera_matrix, p_view_transform);
							if (rcb.view_projection_matrix >= 0) upload_cm(rcb.view_projection_matrix, p_projection * CameraMatrix(view_xf));
							if (rcb.inv_view_projection_matrix >= 0) upload_cm(rcb.inv_view_projection_matrix, (p_projection * CameraMatrix(view_xf)).inverse());
							if (rcb.model_matrix >= 0) upload_xf(rcb.model_matrix, model_xf);
							if (rcb.inv_model_matrix >= 0) upload_xf(rcb.inv_model_matrix, model_xf.affine_inverse());
							if (rcb.modelview_matrix >= 0 || rcb.inv_modelview_matrix >= 0 || rcb.view_normal_matrix >= 0) {
								Transform mv_xf = view_xf * model_xf;
								if (rcb.modelview_matrix >= 0) upload_xf(rcb.modelview_matrix, mv_xf);
								if (rcb.inv_modelview_matrix >= 0) upload_xf(rcb.inv_modelview_matrix, mv_xf.affine_inverse());
								if (rcb.view_normal_matrix >= 0) upload_mat3(rcb.view_normal_matrix, mv_xf.basis.inverse().transposed());
							}
							if (rcb.mvp_matrix >= 0) upload_cm(rcb.mvp_matrix, p_projection * CameraMatrix(view_xf * model_xf));
							if (rcb.normal_matrix >= 0) upload_mat3(rcb.normal_matrix, model_xf.basis.inverse().transposed());

							if (rcb.camera_position >= 0) glUniform3f(rcb.camera_position, (float)p_view_transform.origin.x, (float)p_view_transform.origin.y, (float)p_view_transform.origin.z);
							if (rcb.camera_direction >= 0) {
								Vector3 fwd = -p_view_transform.basis.get_axis(2).normalized();
								glUniform3f(rcb.camera_direction, (float)fwd.x, (float)fwd.y, (float)fwd.z);
							}
							if (rcb.camera_up >= 0) {
								Vector3 up = p_view_transform.basis.get_axis(1).normalized();
								glUniform3f(rcb.camera_up, (float)up.x, (float)up.y, (float)up.z);
							}
							if (rcb.camera_right >= 0) {
								Vector3 right = p_view_transform.basis.get_axis(0).normalized();
								glUniform3f(rcb.camera_right, (float)right.x, (float)right.y, (float)right.z);
							}
							if (rcb.object_position >= 0) glUniform3f(rcb.object_position, (float)model_xf.origin.x, (float)model_xf.origin.y, (float)model_xf.origin.z);
							if (rcb.object_scale >= 0) {
								Vector3 sc = model_xf.basis.get_scale();
								glUniform3f(rcb.object_scale, (float)sc.x, (float)sc.y, (float)sc.z);
							}
							if (rcb.z_near >= 0) glUniform1f(rcb.z_near, p_projection.get_z_near());
							if (rcb.z_far >= 0) glUniform1f(rcb.z_far, p_projection.get_z_far());
							if (rcb.fov >= 0) glUniform1f(rcb.fov, p_projection.get_fov());
							if (rcb.aspect >= 0) glUniform1f(rcb.aspect, p_projection.get_aspect());
							if (rcb.is_orthogonal >= 0) glUniform1i(rcb.is_orthogonal, p_projection.is_orthogonal() ? 1 : 0);

							if (rcb.time >= 0) glUniform1f(rcb.time, storage->frame.time[0]);
							if (rcb.time_sin >= 0) glUniform1f(rcb.time_sin, Math::sin(storage->frame.time[0]));
							if (rcb.time_cos >= 0) glUniform1f(rcb.time_cos, Math::cos(storage->frame.time[0]));
							if (rcb.delta_time >= 0) glUniform1f(rcb.delta_time, s_raw_delta_time);
							if (rcb.frame_count >= 0) {
								if (rcb.frame_count_is_uint) glUniform1ui(rcb.frame_count, (GLuint)(storage->frame.count & 0xFFFFFFFFULL));
								else glUniform1i(rcb.frame_count, (GLint)(storage->frame.count & 0x7FFFFFFFULL));
							}
							if (rcb.layer_mask >= 0) {
								if (rcb.layer_mask_is_uint) glUniform1ui(rcb.layer_mask, (GLuint)e->instance->layer_mask);
								else glUniform1i(rcb.layer_mask, (GLint)e->instance->layer_mask);
							}
							if (rcb.is_alpha_pass >= 0) glUniform1i(rcb.is_alpha_pass, p_alpha_pass ? 1 : 0);
							if (rcb.is_reverse_cull >= 0) glUniform1i(rcb.is_reverse_cull, p_reverse_cull ? 1 : 0);
							if (rcb.is_mirror >= 0) glUniform1i(rcb.is_mirror, (e->sort_key & RenderList::SORT_KEY_MIRROR_FLAG) ? 1 : 0);

							GLint max_tex_units = 16;
							GLint max_img_units = 8;
							glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &max_tex_units);
							glGetIntegerv(GL_MAX_IMAGE_UNITS, &max_img_units);

							int builtin_tex_unit = rshader->raw_compute_sampler_count;
							int builtin_img_unit = rshader->raw_compute_image_count;
							int max_used_tex_unit = rshader->raw_compute_sampler_count;
							int max_used_img_unit = rshader->raw_compute_image_count;

							if (rt) {
								if (rcb.viewport_size >= 0) glUniform2f(rcb.viewport_size, (float)rt->width, (float)rt->height);
								if (rcb.screen_pixel_size >= 0) glUniform2f(rcb.screen_pixel_size, 1.0f / MAX(1.0f, (float)rt->width), 1.0f / MAX(1.0f, (float)rt->height));
								if (rcb.is_hdr >= 0) glUniform1i(rcb.is_hdr, rt->flags[RasterizerStorage::RENDER_TARGET_HDR] ? 1 : 0);
								if (rcb.output_is_srgb >= 0) glUniform1i(rcb.output_is_srgb, !rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR] ? 1 : 0);

								auto bind_comp_builtin_tex_id = [&](GLint p_loc, GLuint p_tex_id) {
									if (p_loc >= 0 && builtin_tex_unit < max_tex_units) {
										glActiveTexture(GL_TEXTURE0 + builtin_tex_unit);
										glBindTexture(GL_TEXTURE_2D, p_tex_id ? p_tex_id : storage->resources.white_tex);
										glUniform1i(p_loc, builtin_tex_unit);
										builtin_tex_unit++;
										max_used_tex_unit = MAX(max_used_tex_unit, builtin_tex_unit);
									}
								};
								auto bind_comp_builtin_tex_rid = [&](GLint p_loc, RID p_rid) {
									if (p_loc >= 0) {
										GLuint tid = 0;
										if (p_rid.is_valid()) {
											RasterizerStorageGLES3::Texture *bt = storage->texture_owner.getornull(p_rid);
											if (bt) bt = bt->get_ptr();
											if (bt) tid = bt->tex_id;
										}
										bind_comp_builtin_tex_id(p_loc, tid);
									}
								};

								GLuint scr_tex = (rt->effects.mip_maps[0].sizes.size() > 0) ? rt->effects.mip_maps[0].color : 0;
								bind_comp_builtin_tex_id(rcb.screen_texture, scr_tex);
								bind_comp_builtin_tex_id(rcb.depth_texture, rt->depth);
								bind_comp_builtin_tex_rid(rcb.diffuse_texture, rt->buffers.diffuse_texture);
								bind_comp_builtin_tex_rid(rcb.specular_texture, rt->buffers.specular_texture);
								bind_comp_builtin_tex_rid(rcb.normal_texture, rt->buffers.normal_texture);
								bind_comp_builtin_tex_rid(rcb.sss_texture, rt->buffers.sss_texture);
								bind_comp_builtin_tex_rid(rcb.custom_texture, rt->buffers.custom_texture);
								bind_comp_builtin_tex_rid(rcb.sln_texture, rt->buffers.sln_texture);

								auto bind_comp_builtin_img = [&](GLint p_loc, GLuint p_tid, GLenum p_fmt) {
									if (p_loc >= 0 && builtin_img_unit < max_img_units) {
										if (p_tid != 0 && p_fmt != 0) {
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)builtin_img_unit, p_tid, 0, false, 0, GL_READ_WRITE, p_fmt);
										} else {
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)builtin_img_unit, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
										}
										glUniform1i(p_loc, builtin_img_unit);
										builtin_img_unit++;
										max_used_img_unit = MAX(max_used_img_unit, builtin_img_unit);
									}
								};
								bind_comp_builtin_img(rcb.screen_image, bi_scr_tex, bi_scr_fmt);
								bind_comp_builtin_img(rcb.diffuse_image, bi_diff_tex, bi_diff_fmt);
								bind_comp_builtin_img(rcb.specular_image, bi_spec_tex, bi_spec_fmt);
								bind_comp_builtin_img(rcb.normal_image, bi_norm_tex, bi_norm_fmt);
								bind_comp_builtin_img(rcb.sss_image, bi_sss_tex, bi_sss_fmt);
								bind_comp_builtin_img(rcb.custom_image, bi_cust_tex, bi_cust_fmt);
								bind_comp_builtin_img(rcb.sln_image, bi_sln_tex, bi_sln_fmt);
							}

							// Bind user image* uniforms
							for (int ui = 0; ui < rcu_count; ui++) {
								const RasterizerStorageGLES3::Shader::RawUniform &ru = rcu_ptr[ui];
								if (ru.img_unit < 0) continue;
								if (ru.is_array) {
									Vector<GLint> units;
									units.resize(ru.array_size);
									GLint *uptr = units.ptrw();
									for (int k = 0; k < ru.array_size; k++) {
										int unit = ru.img_unit + k;
										uptr[k] = unit;
										if (unit < max_img_units && unit < resolved_imgs.size()) {
											const ResolvedComputeImg &ri = resolved_imgs[unit];
											if (ri.tex != 0 && ri.img_fmt != 0) {
												bool layered = (ri.target == GL_TEXTURE_3D || ri.target == GL_TEXTURE_2D_ARRAY || ri.target == GL_TEXTURE_CUBE_MAP || ri.target == GL_TEXTURE_CUBE_MAP_ARRAY);
												SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, ri.tex, 0, layered, 0, GL_READ_WRITE, ri.img_fmt);
											} else {
												SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
											}
										}
									}
									glUniform1iv(ru.location, ru.array_size, uptr);
								} else {
									int unit = ru.img_unit;
									if (unit < max_img_units && unit < resolved_imgs.size()) {
										const ResolvedComputeImg &ri = resolved_imgs[unit];
										if (ri.tex != 0 && ri.img_fmt != 0) {
											bool layered = (ri.target == GL_TEXTURE_3D || ri.target == GL_TEXTURE_2D_ARRAY || ri.target == GL_TEXTURE_CUBE_MAP || ri.target == GL_TEXTURE_CUBE_MAP_ARRAY);
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, ri.tex, 0, layered, 0, GL_READ_WRITE, ri.img_fmt);
										} else {
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
										}
									}
									glUniform1i(ru.location, unit);
								}
							}

							// Bind user sampler* and scalar/vector/matrix uniforms
							for (int ui = 0; ui < rcu_count; ui++) {
								const RasterizerStorageGLES3::Shader::RawUniform &ru = rcu_ptr[ui];
								if (ru.img_unit >= 0) continue;
								if (ru.tex_unit >= 0) {
									GLenum default_target = GL_TEXTURE_2D;
									switch (ru.gl_type) {
										case GL_SAMPLER_3D: case GL_INT_SAMPLER_3D: case GL_UNSIGNED_INT_SAMPLER_3D: default_target = GL_TEXTURE_3D; break;
										case GL_SAMPLER_CUBE: case GL_SAMPLER_CUBE_SHADOW: case GL_INT_SAMPLER_CUBE: case GL_UNSIGNED_INT_SAMPLER_CUBE: default_target = GL_TEXTURE_CUBE_MAP; break;
										case GL_SAMPLER_2D_ARRAY: case GL_SAMPLER_2D_ARRAY_SHADOW: case GL_INT_SAMPLER_2D_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
										case GL_SAMPLER_2D_MULTISAMPLE_ARRAY: case GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY: default_target = GL_TEXTURE_2D_ARRAY; break;
										case GL_SAMPLER_CUBE_MAP_ARRAY: case GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW: case GL_INT_SAMPLER_CUBE_MAP_ARRAY: case GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY: default_target = GL_TEXTURE_CUBE_MAP_ARRAY; break;
										case GL_SAMPLER_1D: case GL_SAMPLER_1D_SHADOW: case GL_INT_SAMPLER_1D: case GL_UNSIGNED_INT_SAMPLER_1D: default_target = GL_TEXTURE_1D; break;
										case GL_SAMPLER_1D_ARRAY: case GL_SAMPLER_1D_ARRAY_SHADOW: case GL_INT_SAMPLER_1D_ARRAY: case GL_UNSIGNED_INT_SAMPLER_1D_ARRAY: default_target = GL_TEXTURE_1D_ARRAY; break;
										case GL_SAMPLER_2D_RECT: case GL_SAMPLER_2D_RECT_SHADOW: default_target = GL_TEXTURE_RECTANGLE; break;
										case GL_SAMPLER_2D_MULTISAMPLE: case GL_INT_SAMPLER_2D_MULTISAMPLE: case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE: default_target = GL_TEXTURE_2D_MULTISAMPLE; break;
										default: default_target = GL_TEXTURE_2D; break;
									}
									if (ru.is_array) {
										Vector<GLint> units;
										units.resize(ru.array_size);
										GLint *uptr = units.ptrw();
										for (int k = 0; k < ru.array_size; k++) {
											int unit = ru.tex_unit + k;
											uptr[k] = unit;
											if (unit < max_tex_units) {
												glActiveTexture(GL_TEXTURE0 + unit);
												GLenum target = default_target;
												GLuint tex = 0;
												GLenum int_fmt = 0;
												bool d_comp = false, d_dyn = false;
												uint32_t d_id = 0, d_ver = 0;
												int d_w = 0, d_h = 0, d_d = 1;
												resolve_raw_tex_ex(ru.tex_slot + k, default_target, tex, target, int_fmt, d_comp, d_id, d_ver, d_w, d_h, d_d, d_dyn);
												if (tex == 0 && default_target == GL_TEXTURE_2D) tex = storage->resources.white_tex;
												glBindTexture(target, tex);
											}
										}
										glUniform1iv(ru.location, ru.array_size, uptr);
									} else {
										if (ru.tex_unit < max_tex_units) {
											glActiveTexture(GL_TEXTURE0 + ru.tex_unit);
											GLenum target = default_target;
											GLuint tex = 0;
											GLenum int_fmt = 0;
											bool d_comp = false, d_dyn = false;
											uint32_t d_id = 0, d_ver = 0;
											int d_w = 0, d_h = 0, d_d = 1;
											resolve_raw_tex_ex(ru.tex_slot, default_target, tex, target, int_fmt, d_comp, d_id, d_ver, d_w, d_h, d_d, d_dyn);
											if (tex == 0 && default_target == GL_TEXTURE_2D) tex = storage->resources.white_tex;
											glBindTexture(target, tex);
										}
										glUniform1i(ru.location, ru.tex_unit);
									}
									continue;
								}

								const Map<StringName, Variant>::Element *V = material->params.find(ru.name);
								const Variant &val = V ? V->get() : ru.default_value;
								if (val.get_type() == Variant::NIL) continue;
								upload_scalar_vec_mat_uniform(ru, val);
							}

							// Bind SSBOs: GL43Server RIDs passed by block name, or std430-packed Inspector member properties
							Vector<int> bound_ssbo_slots;
							for (int bi = 0; bi < rshader->raw_compute_ssbos.size(); bi++) {
								const RasterizerStorageGLES3::Shader::RawComputeSSBO &sb = rshader->raw_compute_ssbos[bi];
								const Map<StringName, Variant>::Element *BV = material->params.find(sb.name);
								if (BV && BV->get().get_type() == Variant::_RID) {
									if (GL43Server::get_singleton()) {
										uint32_t buf_id = 0, buf_target = 0;
										if (GL43Server::get_singleton()->resolve_own_buffer(BV->get(), buf_id, buf_target)) {
											glBindBufferBase(GL_SHADER_STORAGE_BUFFER, (GLuint)sb.binding, (GLuint)buf_id);
											bound_ssbo_slots.push_back(sb.binding);
										}
									}
									continue;
								}

								int req_size = MAX(4, sb.buffer_data_size);
								auto get_elem_count = [](const Variant &p_v) -> int {
									switch (p_v.get_type()) {
										case Variant::POOL_INT_ARRAY: return PoolIntArray(p_v).size();
										case Variant::POOL_REAL_ARRAY: return PoolRealArray(p_v).size();
										case Variant::POOL_VECTOR2_ARRAY: return PoolVector2Array(p_v).size();
										case Variant::POOL_VECTOR3_ARRAY: return PoolVector3Array(p_v).size();
										case Variant::POOL_COLOR_ARRAY: return PoolColorArray(p_v).size();
										case Variant::POOL_BYTE_ARRAY: return PoolByteArray(p_v).size();
										case Variant::ARRAY: return Array(p_v).size();
										default: return 0;
									}
								};

								for (int vi = 0; vi < sb.variables.size(); vi++) {
									const RasterizerStorageGLES3::Shader::RawComputeSSBO::Variable &sv = sb.variables[vi];
									if (!sv.is_array) {
										continue;
									}
									const Map<StringName, Variant>::Element *PV = material->params.find(sv.param_name);
									if (!PV) {
										continue;
									}
									int count = get_elem_count(PV->get());
									int stride = (sv.top_level_array_stride > 0) ? sv.top_level_array_stride : MAX(4, sv.array_stride);
									if (!sv.is_unsized_array) {
										count = MIN(count, sv.array_size);
									}
									req_size = MAX(req_size, sv.offset + count * stride);
								}

								Vector<uint8_t> buf;
								buf.resize(req_size);
								uint8_t *dst = buf.ptrw();
								memset(dst, 0, req_size);

								auto write_scalar_or_vec = [&](GLenum p_gl_type, int p_offset, int p_mat_stride, const Variant &p_val) {
									if (p_offset < 0 || p_offset + 4 > req_size) {
										return;
									}
									switch (p_gl_type) {
										case GL_BOOL:
										case GL_BOOL_VEC2:
										case GL_BOOL_VEC3:
										case GL_BOOL_VEC4: {
											int comps = (p_gl_type == GL_BOOL) ? 1 : (p_gl_type - GL_BOOL_VEC2 + 2);
											int32_t iv[4] = { 0, 0, 0, 0 };
											extract_ints_shared(p_val, comps, iv, true);
											int bytes_n = MIN(comps * 4, req_size - p_offset);
											memcpy(dst + p_offset, iv, bytes_n);
										} break;
										case GL_INT:
										case GL_INT_VEC2:
										case GL_INT_VEC3:
										case GL_INT_VEC4: {
											int comps = (p_gl_type == GL_INT) ? 1 : (p_gl_type - GL_INT_VEC2 + 2);
											int32_t iv[4] = { 0, 0, 0, 0 };
											extract_ints_shared(p_val, comps, iv, false);
											int bytes_n = MIN(comps * 4, req_size - p_offset);
											memcpy(dst + p_offset, iv, bytes_n);
										} break;
										case GL_UNSIGNED_INT:
										case GL_UNSIGNED_INT_VEC2:
										case GL_UNSIGNED_INT_VEC3:
										case GL_UNSIGNED_INT_VEC4: {
											int comps = (p_gl_type == GL_UNSIGNED_INT) ? 1 : (p_gl_type - GL_UNSIGNED_INT_VEC2 + 2);
											uint32_t uv[4] = { 0, 0, 0, 0 };
											extract_uints_shared(p_val, comps, uv);
											int bytes_n = MIN(comps * 4, req_size - p_offset);
											memcpy(dst + p_offset, uv, bytes_n);
										} break;
										case GL_FLOAT:
										case GL_FLOAT_VEC2:
										case GL_FLOAT_VEC3:
										case GL_FLOAT_VEC4:
										case GL_DOUBLE:
										case GL_DOUBLE_VEC2:
										case GL_DOUBLE_VEC3:
										case GL_DOUBLE_VEC4: {
											int comps = 1;
											if (p_gl_type == GL_FLOAT_VEC2 || p_gl_type == GL_DOUBLE_VEC2) comps = 2;
											else if (p_gl_type == GL_FLOAT_VEC3 || p_gl_type == GL_DOUBLE_VEC3) comps = 3;
											else if (p_gl_type == GL_FLOAT_VEC4 || p_gl_type == GL_DOUBLE_VEC4) comps = 4;
											double dv[4] = { 0, 0, 0, 0 };
											extract_floats_shared(p_val, comps, dv, true);
											float fv[4] = { (float)dv[0], (float)dv[1], (float)dv[2], (float)dv[3] };
											int bytes_n = MIN(comps * 4, req_size - p_offset);
											memcpy(dst + p_offset, fv, bytes_n);
										} break;
										case GL_FLOAT_MAT2:
										case GL_FLOAT_MAT3:
										case GL_FLOAT_MAT4:
										case GL_FLOAT_MAT3x2:
										case GL_FLOAT_MAT4x3: {
											int cols = 4, rows = 4;
											if (p_gl_type == GL_FLOAT_MAT2) { cols = 2; rows = 2; }
											else if (p_gl_type == GL_FLOAT_MAT3) { cols = 3; rows = 3; }
											else if (p_gl_type == GL_FLOAT_MAT3x2) { cols = 3; rows = 2; }
											else if (p_gl_type == GL_FLOAT_MAT4x3) { cols = 4; rows = 3; }
											double dm[16] = {};
											extract_matrix_shared(p_val, cols, rows, dm);
											int col_stride = (p_mat_stride > 0) ? p_mat_stride : 16;
											for (int c = 0; c < cols; c++) {
												int coff = p_offset + c * col_stride;
												if (coff >= req_size) break;
												float col_f[4] = { 0, 0, 0, 0 };
												for (int r = 0; r < rows; r++) col_f[r] = (float)dm[c * rows + r];
												int bytes_n = MIN(rows * 4, req_size - coff);
												memcpy(dst + coff, col_f, bytes_n);
											}
										} break;
										default:
											break;
									}
								};

								for (int vi = 0; vi < sb.variables.size(); vi++) {
									const RasterizerStorageGLES3::Shader::RawComputeSSBO::Variable &sv = sb.variables[vi];
									const Map<StringName, Variant>::Element *PV = material->params.find(sv.param_name);
									if (!PV) {
										continue;
									}
									const Variant &val = PV->get();
									if (!sv.is_array) {
										write_scalar_or_vec(sv.gl_type, sv.offset, sv.matrix_stride, val);
									} else {
										int stride = (sv.top_level_array_stride > 0) ? sv.top_level_array_stride : MAX(4, sv.array_stride);
										int count = get_elem_count(val);
										if (!sv.is_unsized_array) {
											count = MIN(count, sv.array_size);
										}

										if (val.get_type() == Variant::POOL_INT_ARRAY) {
											PoolIntArray pa = val;
											PoolIntArray::Read r = pa.read();
											for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, r[k]);
										} else if (val.get_type() == Variant::POOL_REAL_ARRAY) {
											PoolRealArray pa = val;
											PoolRealArray::Read r = pa.read();
											for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, r[k]);
										} else if (val.get_type() == Variant::POOL_VECTOR2_ARRAY) {
											PoolVector2Array pa = val;
											PoolVector2Array::Read r = pa.read();
											for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, r[k]);
										} else if (val.get_type() == Variant::POOL_VECTOR3_ARRAY) {
											PoolVector3Array pa = val;
											PoolVector3Array::Read r = pa.read();
											for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, r[k]);
										} else if (val.get_type() == Variant::POOL_COLOR_ARRAY) {
											PoolColorArray pa = val;
											PoolColorArray::Read r = pa.read();
											for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, r[k]);
										} else if (val.get_type() == Variant::ARRAY) {
											Array arr = val;
											if (sv.is_unsized_array && sv.top_level_array_stride > 0 && sv.array_size > 1) {
												int inner_stride = MAX(4, sv.array_stride);
												for (int k = 0; k < count; k++) {
													const Variant &elem = arr[k];
													if (elem.get_type() == Variant::ARRAY) {
														Array inner = elem;
														int inner_cnt = MIN(inner.size(), sv.array_size);
														for (int m = 0; m < inner_cnt; m++) {
															write_scalar_or_vec(sv.gl_type, sv.offset + k * stride + m * inner_stride, sv.matrix_stride, inner[m]);
														}
													} else if (elem.get_type() == Variant::POOL_REAL_ARRAY) {
														PoolRealArray inner = elem;
														int inner_cnt = MIN(inner.size(), sv.array_size);
														PoolRealArray::Read ir = inner.read();
														for (int m = 0; m < inner_cnt; m++) {
															write_scalar_or_vec(sv.gl_type, sv.offset + k * stride + m * inner_stride, sv.matrix_stride, ir[m]);
														}
													} else if (elem.get_type() == Variant::POOL_INT_ARRAY) {
														PoolIntArray inner = elem;
														int inner_cnt = MIN(inner.size(), sv.array_size);
														PoolIntArray::Read ir = inner.read();
														for (int m = 0; m < inner_cnt; m++) {
															write_scalar_or_vec(sv.gl_type, sv.offset + k * stride + m * inner_stride, sv.matrix_stride, ir[m]);
														}
													} else {
														write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, elem);
													}
												}
											} else {
												for (int k = 0; k < count; k++) write_scalar_or_vec(sv.gl_type, sv.offset + k * stride, sv.matrix_stride, arr[k]);
											}
										}
									}
								}

								uint32_t h = hash_djb2_buffer(buf.ptr(), buf.size());
								RawComputeMaterialState::AutoSSBO &assbo = cstate.auto_ssbos[sb.name];
								if (assbo.buffer == 0) {
									glGenBuffers(1, &assbo.buffer);
								}
								if (assbo.size_bytes != buf.size() || assbo.data_hash != h) {
									glBindBuffer(GL_SHADER_STORAGE_BUFFER, assbo.buffer);
									if (assbo.size_bytes == buf.size()) {
										glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, buf.size(), buf.ptr());
									} else {
										glBufferData(GL_SHADER_STORAGE_BUFFER, buf.size(), buf.ptr(), GL_DYNAMIC_DRAW);
										assbo.size_bytes = buf.size();
									}
									glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
									assbo.data_hash = h;
								}
								glBindBufferBase(GL_SHADER_STORAGE_BUFFER, (GLuint)sb.binding, assbo.buffer);
								bound_ssbo_slots.push_back(sb.binding);
							}

							SharedGL43Context::get_singleton()->dispatch_compute((uint32_t)gx, (uint32_t)gy, (uint32_t)gz);
							SharedGL43Context::get_singleton()->memory_barrier(
									GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);

							for (int bi = 0; bi < bound_ssbo_slots.size(); bi++) {
								glBindBufferBase(GL_SHADER_STORAGE_BUFFER, (GLuint)bound_ssbo_slots[bi], 0);
							}
							for (int iu = 0; iu < MIN(max_used_img_unit, (int)max_img_units); iu++) {
								SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)iu, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
							}
							for (int tu = 0; tu < MIN(max_used_tex_unit, (int)max_tex_units); tu++) {
								glActiveTexture(GL_TEXTURE0 + tu);
								glBindTexture(GL_TEXTURE_2D, 0);
								glBindTexture(GL_TEXTURE_3D, 0);
								glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
							}
							glActiveTexture(GL_TEXTURE0);
							glUseProgram(0);
							cstate.dispatch_count++;
						}
					}

					// If this is a compute-only shader that modified u_screen_image, copy it back into the active framebuffer
					if (rshader->raw_program == 0 && rcb.screen_image >= 0 && rt && rt->buffers.active && rt->effects.mip_maps[0].sizes.size() > 0) {
						glDisable(GL_BLEND);
						glDepthMask(GL_FALSE);
						glDisable(GL_DEPTH_TEST);
						glDisable(GL_CULL_FACE);
						state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, true);
						state.effect_blur_shader.bind();
						state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(0));
						glBindFramebuffer(GL_FRAMEBUFFER, rt->buffers.fbo);
						GLuint db = GL_COLOR_ATTACHMENT0;
						glDrawBuffers(1, &db);
						glViewport(0, 0, rt->width, rt->height);
						WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
						glBindTexture(GL_TEXTURE_2D, rt->effects.mip_maps[0].color);
						_copy_screen(true);
						state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, false);
						if (ShaderGLES3::get_active()) {
							ShaderGLES3::get_active()->unbind();
						}
						if (p_alpha_pass) {
							glEnable(GL_BLEND);
						}
						state.current_depth_test = false;
						state.current_depth_draw = -1;
						current_blend_mode = -1;
					}
				}
			}

			// Compute-only GLSLShader: nothing to rasterize
			if (rshader->raw_program == 0) {
				if (ShaderGLES3::get_active()) {
					ShaderGLES3::get_active()->unbind();
				}
				prev_material = nullptr;
				prev_geometry = nullptr;
				prev_owner = nullptr;
				prev_base_type = VS::INSTANCE_MAX;
				prev_shading = 0xFFFFFFFF;
				prev_skeleton = nullptr;
				prev_use_instancing = false;
				prev_octahedral_compression = false;
				prev_opaque_prepass = false;
				first = true;
				continue;
			}

			// Setup geometry first (blend shapes may bind scene_shader)
			_setup_geometry(e, p_view_transform);
			storage->info.render.surface_switch_count++;

			if (ShaderGLES3::get_active()) {
				ShaderGLES3::get_active()->unbind();
			}

			if (state.current_depth_test != (!material->shader->spatial.no_depth_test)) {
				if (material->shader->spatial.no_depth_test) {
					glDisable(GL_DEPTH_TEST);
				} else {
					glEnable(GL_DEPTH_TEST);
				}
				state.current_depth_test = !material->shader->spatial.no_depth_test;
			}

			if (state.current_depth_draw != material->shader->spatial.depth_draw_mode) {
				switch (material->shader->spatial.depth_draw_mode) {
					case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALPHA_PREPASS: {
						bool use_op = e->sort_key & RenderList::SORT_KEY_OPAQUE_PRE_PASS;
						glDepthMask(use_op);
					} break;
					case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_OPAQUE: {
						glDepthMask(!p_alpha_pass);
					} break;
					case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALWAYS: {
						glDepthMask(GL_TRUE);
					} break;
					case RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_NEVER: {
						glDepthMask(GL_FALSE);
					} break;
				}
				state.current_depth_draw = material->shader->spatial.depth_draw_mode;
			}

			if (p_alpha_pass) {
				int desired_blend_mode = material->shader->spatial.blend_mode;
				if (desired_blend_mode != current_blend_mode) {
					switch (desired_blend_mode) {
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_MIX: {
							glBlendEquation(GL_FUNC_ADD);
							if (storage->frame.current_rt && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
								glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
							} else {
								glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
							}
						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_ADD: {
							glBlendEquation(GL_FUNC_ADD);
							glBlendFunc(GL_SRC_ALPHA, GL_ONE);
						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_SUB: {
							glBlendEquation(GL_FUNC_REVERSE_SUBTRACT);
							glBlendFunc(GL_SRC_ALPHA, GL_ONE);
						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_MUL: {
							glBlendEquation(GL_FUNC_ADD);
							if (storage->frame.current_rt && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
								glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_DST_ALPHA, GL_ZERO);
							} else {
								glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_ZERO, GL_ONE);
							}
						} break;
					}
					current_blend_mode = desired_blend_mode;
				}
			}

			_set_cull(e->sort_key & RenderList::SORT_KEY_MIRROR_FLAG, e->sort_key & RenderList::SORT_KEY_CULL_DISABLED_FLAG, p_reverse_cull);

			if (rshader->raw_is_gl43) {
				// Pre-resolve & convert any image* uniforms on main GL 3.3 context before switching to GL 4.3
				struct ResolvedGfxImg {
					GLuint tex = 0;
					GLenum target = GL_TEXTURE_2D;
					GLenum img_fmt = GL_RGBA8;
				};
				Vector<ResolvedGfxImg> resolved_imgs;
				resolved_imgs.resize(rshader->raw_image_count);
				const RasterizerStorageGLES3::Shader::RawUniform *ru_ptr_43 = rshader->raw_uniforms.ptr();
				int ru_count_43 = rshader->raw_uniforms.size();
				for (int ui = 0; ui < ru_count_43; ui++) {
					const RasterizerStorageGLES3::Shader::RawUniform &ru = ru_ptr_43[ui];
					if (ru.img_unit < 0) continue;
					for (int k = 0; k < ru.array_size; k++) {
						int unit = ru.img_unit + k;
						GLuint tex = 0;
						GLenum target = GL_TEXTURE_2D, int_fmt = 0;
						bool compressed = false, dynamic = false;
						uint32_t rid_id = 0, version = 0;
						int tw = 0, th = 0, td = 1;
						resolve_raw_tex_ex(ru.tex_slot + k, GL_TEXTURE_2D, tex, target, int_fmt, compressed, rid_id, version, tw, th, td, dynamic);
#ifdef GLES_OVER_GL
						if (tex != 0 && int_fmt == 0) {
							GLint queried = 0;
							WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
							glBindTexture(target, tex);
							glGetTexLevelParameteriv(target, 0, GL_TEXTURE_INTERNAL_FORMAT, &queried);
							glBindTexture(target, 0);
							int_fmt = (GLenum)queried;
						}
#endif
						GLenum img_fmt = int_fmt ? _sanitize_raw_image_format(int_fmt, compressed) : GL_RGBA8;
						if (tex != 0 && img_fmt == 0 && target == GL_TEXTURE_2D && tw > 0 && th > 0) {
							GLenum conv_fmt = GL_RGBA8;
							GLuint conv_tex = s_raw_image_convert_cache.get_converted_rgba(rid_id, tex, int_fmt, tw, th, version, dynamic, storage->frame.count, conv_fmt);
							if (conv_tex != 0) {
								tex = conv_tex;
								img_fmt = conv_fmt;
							}
						}
						if (unit < resolved_imgs.size()) {
							resolved_imgs.write[unit] = { tex, target, img_fmt };
						}
					}
				}

				const bool capture_tf = !rshader->raw_tf_attribs.empty() && rshader->raw_tf_stride > 0;
				TessFeedbackRecord *consume_tf = capture_tf ? nullptr : _find_active_tess_feedback(e->instance, e->geometry, (uintptr_t)material, storage->frame.count);

				TessFeedbackRecord *capture_rec = nullptr;
				uint32_t needed_tf_bytes = 0;
				if (capture_tf) {
					TessFeedbackKey key;
					key.inst = (uintptr_t)e->instance;
					key.geom = (uintptr_t)e->geometry;
					capture_rec = &s_tess_feedback_cache[key];
					uint32_t prim_verts = 1;
					if (e->geometry->type == RasterizerStorageGLES3::Geometry::GEOMETRY_SURFACE) {
						const RasterizerStorageGLES3::Surface *cs = static_cast<const RasterizerStorageGLES3::Surface *>(e->geometry);
						prim_verts = (uint32_t)MAX(1, cs->index_array_len > 0 ? cs->index_array_len : cs->array_len);
					}
					uint32_t instances = 1;
					if (e->instance->base_type == VS::INSTANCE_MULTIMESH) {
						const RasterizerStorageGLES3::MultiMesh *mm = static_cast<const RasterizerStorageGLES3::MultiMesh *>(e->owner);
						int amt = MIN(mm->size, mm->visible_instances);
						instances = (uint32_t)MAX(1, amt == -1 ? mm->size : amt);
					} else if (e->instance->base_type == VS::INSTANCE_PARTICLES) {
						const RasterizerStorageGLES3::Particles *pt = static_cast<const RasterizerStorageGLES3::Particles *>(e->owner);
						instances = (uint32_t)MAX(1, pt->amount);
					}
					uint64_t est = (uint64_t)(prim_verts / MAX(1, rshader->raw_patch_vertices)) * instances * 256ULL * 3ULL * (uint64_t)rshader->raw_tf_stride;
					uint64_t cap = (uint64_t)rshader->raw_tf_max_mb * 1024ULL * 1024ULL;
					needed_tf_bytes = (uint32_t)CLAMP(est, 262144ULL, cap);
				}

				s_raw_gl43_bridge.capture_main_context();
				{
					SharedGL43Context::ScopedScope gl43;
					if (gl43.is_active() && s_raw_gl43_bridge.apply_on_gl43(consume_tf == nullptr)) {
						glUseProgram(rshader->raw_program);
						const RasterizerStorageGLES3::Shader::RawBuiltins &rb = rshader->raw_builtins;

						if (rb.projection_matrix >= 0) upload_cm(rb.projection_matrix, p_projection);
						if (rb.inv_projection_matrix >= 0) upload_cm(rb.inv_projection_matrix, p_projection.inverse());
						if (rb.view_matrix >= 0) upload_xf(rb.view_matrix, view_xf);
						if (rb.camera_matrix >= 0) upload_xf(rb.camera_matrix, p_view_transform);
						if (rb.view_projection_matrix >= 0) upload_cm(rb.view_projection_matrix, p_projection * CameraMatrix(view_xf));
						if (rb.inv_view_projection_matrix >= 0) upload_cm(rb.inv_view_projection_matrix, (p_projection * CameraMatrix(view_xf)).inverse());
						if (rb.model_matrix >= 0) upload_xf(rb.model_matrix, model_xf);
						if (rb.inv_model_matrix >= 0) upload_xf(rb.inv_model_matrix, model_xf.affine_inverse());
						if (rb.modelview_matrix >= 0 || rb.inv_modelview_matrix >= 0 || rb.view_normal_matrix >= 0) {
							Transform mv_xf = view_xf * model_xf;
							if (rb.modelview_matrix >= 0) upload_xf(rb.modelview_matrix, mv_xf);
							if (rb.inv_modelview_matrix >= 0) upload_xf(rb.inv_modelview_matrix, mv_xf.affine_inverse());
							if (rb.view_normal_matrix >= 0) upload_mat3(rb.view_normal_matrix, mv_xf.basis.inverse().transposed());
						}
						if (rb.mvp_matrix >= 0) upload_cm(rb.mvp_matrix, p_projection * CameraMatrix(view_xf * model_xf));
						if (rb.normal_matrix >= 0) upload_mat3(rb.normal_matrix, model_xf.basis.inverse().transposed());

						if (rb.camera_position >= 0) glUniform3f(rb.camera_position, (float)p_view_transform.origin.x, (float)p_view_transform.origin.y, (float)p_view_transform.origin.z);
						if (rb.camera_direction >= 0) {
							Vector3 fwd = -p_view_transform.basis.get_axis(2).normalized();
							glUniform3f(rb.camera_direction, (float)fwd.x, (float)fwd.y, (float)fwd.z);
						}
						if (rb.camera_up >= 0) {
							Vector3 up = p_view_transform.basis.get_axis(1).normalized();
							glUniform3f(rb.camera_up, (float)up.x, (float)up.y, (float)up.z);
						}
						if (rb.camera_right >= 0) {
							Vector3 right = p_view_transform.basis.get_axis(0).normalized();
							glUniform3f(rb.camera_right, (float)right.x, (float)right.y, (float)right.z);
						}
						if (rb.object_position >= 0) glUniform3f(rb.object_position, (float)model_xf.origin.x, (float)model_xf.origin.y, (float)model_xf.origin.z);
						if (rb.object_scale >= 0) {
							Vector3 sc = model_xf.basis.get_scale();
							glUniform3f(rb.object_scale, (float)sc.x, (float)sc.y, (float)sc.z);
						}
						if (rb.z_near >= 0) glUniform1f(rb.z_near, p_projection.get_z_near());
						if (rb.z_far >= 0) glUniform1f(rb.z_far, p_projection.get_z_far());
						if (rb.fov >= 0) glUniform1f(rb.fov, p_projection.get_fov());
						if (rb.aspect >= 0) glUniform1f(rb.aspect, p_projection.get_aspect());
						if (rb.is_orthogonal >= 0) glUniform1i(rb.is_orthogonal, p_projection.is_orthogonal() ? 1 : 0);

						if (rb.time >= 0) glUniform1f(rb.time, storage->frame.time[0]);
						if (rb.time_sin >= 0) glUniform1f(rb.time_sin, Math::sin(storage->frame.time[0]));
						if (rb.time_cos >= 0) glUniform1f(rb.time_cos, Math::cos(storage->frame.time[0]));
						if (rb.delta_time >= 0) glUniform1f(rb.delta_time, s_raw_delta_time);
						if (rb.frame_count >= 0) {
							if (rb.frame_count_is_uint) glUniform1ui(rb.frame_count, (GLuint)(storage->frame.count & 0xFFFFFFFFULL));
							else glUniform1i(rb.frame_count, (GLint)(storage->frame.count & 0x7FFFFFFFULL));
						}
						if (rb.layer_mask >= 0) {
							if (rb.layer_mask_is_uint) glUniform1ui(rb.layer_mask, (GLuint)e->instance->layer_mask);
							else glUniform1i(rb.layer_mask, (GLint)e->instance->layer_mask);
						}
						if (rb.is_alpha_pass >= 0) glUniform1i(rb.is_alpha_pass, p_alpha_pass ? 1 : 0);
						if (rb.is_reverse_cull >= 0) glUniform1i(rb.is_reverse_cull, p_reverse_cull ? 1 : 0);
						if (rb.is_mirror >= 0) glUniform1i(rb.is_mirror, (e->sort_key & RenderList::SORT_KEY_MIRROR_FLAG) ? 1 : 0);

						GLint max_tex_units = 16, max_img_units = 8;
						glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &max_tex_units);
						glGetIntegerv(GL_MAX_IMAGE_UNITS, &max_img_units);

						if (storage->frame.current_rt) {
							RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
							if (rb.viewport_size >= 0) glUniform2f(rb.viewport_size, (float)rt->width, (float)rt->height);
							if (rb.screen_pixel_size >= 0) glUniform2f(rb.screen_pixel_size, 1.0f / MAX(1.0f, (float)rt->width), 1.0f / MAX(1.0f, (float)rt->height));
							if (rb.is_hdr >= 0) glUniform1i(rb.is_hdr, rt->flags[RasterizerStorage::RENDER_TARGET_HDR] ? 1 : 0);
							if (rb.output_is_srgb >= 0) glUniform1i(rb.output_is_srgb, !rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR] ? 1 : 0);

							int builtin_tex_unit = rshader->raw_sampler_count;
							auto bind_gl43_builtin_id = [&](GLint p_loc, GLuint p_tex_id) {
								if (p_loc >= 0 && builtin_tex_unit < max_tex_units) {
									glActiveTexture(GL_TEXTURE0 + builtin_tex_unit);
									glBindTexture(GL_TEXTURE_2D, p_tex_id ? p_tex_id : storage->resources.white_tex);
									glUniform1i(p_loc, builtin_tex_unit++);
								}
							};
							auto bind_gl43_builtin_rid = [&](GLint p_loc, RID p_rid) {
								if (p_loc >= 0) {
									GLuint tid = 0;
									if (p_rid.is_valid()) {
										RasterizerStorageGLES3::Texture *bt = storage->texture_owner.getornull(p_rid);
										if (bt) bt = bt->get_ptr();
										if (bt) tid = bt->tex_id;
									}
									bind_gl43_builtin_id(p_loc, tid);
								}
							};
							GLuint scr_tex = (rt->effects.mip_maps[0].sizes.size() > 0) ? rt->effects.mip_maps[0].color : 0;
							bind_gl43_builtin_id(rb.screen_texture, scr_tex);
							bind_gl43_builtin_id(rb.depth_texture, rt->depth);
							bind_gl43_builtin_rid(rb.diffuse_texture, rt->buffers.diffuse_texture);
							bind_gl43_builtin_rid(rb.specular_texture, rt->buffers.specular_texture);
							bind_gl43_builtin_rid(rb.normal_texture, rt->buffers.normal_texture);
							bind_gl43_builtin_rid(rb.sss_texture, rt->buffers.sss_texture);
							bind_gl43_builtin_rid(rb.custom_texture, rt->buffers.custom_texture);
							bind_gl43_builtin_rid(rb.sln_texture, rt->buffers.sln_texture);
						}

						for (int ui = 0; ui < ru_count_43; ui++) {
							const RasterizerStorageGLES3::Shader::RawUniform &ru = ru_ptr_43[ui];
							if (ru.img_unit >= 0) {
								if (ru.is_array) {
									Vector<GLint> units;
									units.resize(ru.array_size);
									GLint *uptr = units.ptrw();
									for (int k = 0; k < ru.array_size; k++) {
										int unit = ru.img_unit + k;
										uptr[k] = unit;
										if (unit < max_img_units && unit < resolved_imgs.size()) {
											const ResolvedGfxImg &ri = resolved_imgs[unit];
											if (ri.tex != 0 && ri.img_fmt != 0) {
												bool layered = (ri.target == GL_TEXTURE_3D || ri.target == GL_TEXTURE_2D_ARRAY || ri.target == GL_TEXTURE_CUBE_MAP || ri.target == GL_TEXTURE_CUBE_MAP_ARRAY);
												SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, ri.tex, 0, layered, 0, GL_READ_WRITE, ri.img_fmt);
											} else {
												SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
											}
										}
									}
									glUniform1iv(ru.location, ru.array_size, uptr);
								} else {
									int unit = ru.img_unit;
									if (unit < max_img_units && unit < resolved_imgs.size()) {
										const ResolvedGfxImg &ri = resolved_imgs[unit];
										if (ri.tex != 0 && ri.img_fmt != 0) {
											bool layered = (ri.target == GL_TEXTURE_3D || ri.target == GL_TEXTURE_2D_ARRAY || ri.target == GL_TEXTURE_CUBE_MAP || ri.target == GL_TEXTURE_CUBE_MAP_ARRAY);
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, ri.tex, 0, layered, 0, GL_READ_WRITE, ri.img_fmt);
										} else {
											SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)unit, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
										}
									}
									glUniform1i(ru.location, unit);
								}
								continue;
							}

							if (ru.tex_unit >= 0) {
								GLenum default_target = GL_TEXTURE_2D;
								switch (ru.gl_type) {
									case GL_SAMPLER_3D: case GL_INT_SAMPLER_3D: case GL_UNSIGNED_INT_SAMPLER_3D: default_target = GL_TEXTURE_3D; break;
									case GL_SAMPLER_CUBE: case GL_SAMPLER_CUBE_SHADOW: case GL_INT_SAMPLER_CUBE: case GL_UNSIGNED_INT_SAMPLER_CUBE: default_target = GL_TEXTURE_CUBE_MAP; break;
									case GL_SAMPLER_2D_ARRAY: case GL_SAMPLER_2D_ARRAY_SHADOW: case GL_INT_SAMPLER_2D_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
									case GL_SAMPLER_2D_MULTISAMPLE_ARRAY: case GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY: case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY: default_target = GL_TEXTURE_2D_ARRAY; break;
									case GL_SAMPLER_CUBE_MAP_ARRAY: case GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW: case GL_INT_SAMPLER_CUBE_MAP_ARRAY: case GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY: default_target = GL_TEXTURE_CUBE_MAP_ARRAY; break;
									case GL_SAMPLER_1D: case GL_SAMPLER_1D_SHADOW: case GL_INT_SAMPLER_1D: case GL_UNSIGNED_INT_SAMPLER_1D: default_target = GL_TEXTURE_1D; break;
									case GL_SAMPLER_1D_ARRAY: case GL_SAMPLER_1D_ARRAY_SHADOW: case GL_INT_SAMPLER_1D_ARRAY: case GL_UNSIGNED_INT_SAMPLER_1D_ARRAY: default_target = GL_TEXTURE_1D_ARRAY; break;
									case GL_SAMPLER_2D_RECT: case GL_SAMPLER_2D_RECT_SHADOW: default_target = GL_TEXTURE_RECTANGLE; break;
									case GL_SAMPLER_2D_MULTISAMPLE: case GL_INT_SAMPLER_2D_MULTISAMPLE: case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE: default_target = GL_TEXTURE_2D_MULTISAMPLE; break;
									default: default_target = GL_TEXTURE_2D; break;
								}
								if (ru.is_array) {
									Vector<GLint> units;
									units.resize(ru.array_size);
									GLint *uptr = units.ptrw();
									for (int k = 0; k < ru.array_size; k++) {
										int unit = ru.tex_unit + k;
										uptr[k] = unit;
										if (unit < max_tex_units) {
											glActiveTexture(GL_TEXTURE0 + unit);
											GLenum target = default_target, int_fmt = 0;
											GLuint tex = 0;
											bool dc = false, dd = false;
											uint32_t did = 0, dv = 0;
											int dw = 0, dh = 0, ddep = 1;
											resolve_raw_tex_ex(ru.tex_slot + k, default_target, tex, target, int_fmt, dc, did, dv, dw, dh, ddep, dd);
											if (tex == 0 && default_target == GL_TEXTURE_2D) tex = storage->resources.white_tex;
											glBindTexture(target, tex);
										}
									}
									glUniform1iv(ru.location, ru.array_size, uptr);
								} else {
									if (ru.tex_unit < max_tex_units) {
										glActiveTexture(GL_TEXTURE0 + ru.tex_unit);
										GLenum target = default_target, int_fmt = 0;
										GLuint tex = 0;
										bool dc = false, dd = false;
										uint32_t did = 0, dv = 0;
										int dw = 0, dh = 0, ddep = 1;
										resolve_raw_tex_ex(ru.tex_slot, default_target, tex, target, int_fmt, dc, did, dv, dw, dh, ddep, dd);
										if (tex == 0 && default_target == GL_TEXTURE_2D) tex = storage->resources.white_tex;
										glBindTexture(target, tex);
									}
									glUniform1i(ru.location, ru.tex_unit);
								}
								continue;
							}

							const Map<StringName, Variant>::Element *V = material->params.find(ru.name);
							const Variant &val = V ? V->get() : ru.default_value;
							if (val.get_type() == Variant::NIL) continue;
							upload_scalar_vec_mat_uniform(ru, val);
						}

						if (rshader->raw_has_tessellation && consume_tf == nullptr) {
							SharedGL43Context::get_singleton()->patch_parameter_i(GL_PATCH_VERTICES, rshader->raw_patch_vertices);
						}

						if (consume_tf != nullptr) {
							consume_tf->bind_gl43_vao();
							SharedGL43Context::get_singleton()->draw_transform_feedback(consume_tf->tf_prim, consume_tf->tf_id);
						} else {
							if (capture_rec != nullptr) {
								if (capture_rec->tf_id == 0) {
									uint32_t id = 0;
									SharedGL43Context::get_singleton()->gen_transform_feedbacks(1, &id);
									capture_rec->tf_id = (GLuint)id;
								}
								if (capture_rec->query_id == 0) {
									glGenQueries(1, &capture_rec->query_id);
								}
								if (capture_rec->tf_vbo == 0) {
									glGenBuffers(1, &capture_rec->tf_vbo);
								}
								if (capture_rec->vbo_bytes < needed_tf_bytes) {
									glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, capture_rec->tf_vbo);
									glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, needed_tf_bytes, nullptr, GL_DYNAMIC_COPY);
									glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, 0);
									capture_rec->vbo_bytes = needed_tf_bytes;
									capture_rec->gl43_vao_dirty = true;
									capture_rec->main_vao_dirty = true;
								}
								if (capture_rec->source_material != (uintptr_t)material || capture_rec->source_version != rshader->version) {
									capture_rec->source_material = (uintptr_t)material;
									capture_rec->source_version = rshader->version;
									capture_rec->stride = rshader->raw_tf_stride;
									capture_rec->attribs = rshader->raw_tf_attribs;
									capture_rec->gl43_vao_dirty = true;
									capture_rec->main_vao_dirty = true;
								}
								capture_rec->tf_prim = rshader->raw_tf_prim;
								capture_rec->last_frame = storage->frame.count;

								SharedGL43Context::get_singleton()->bind_transform_feedback(GL_TRANSFORM_FEEDBACK, capture_rec->tf_id);
								glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, capture_rec->tf_vbo);
								if (rshader->raw_tf_rasterizer_discard) {
									glEnable(GL_RASTERIZER_DISCARD);
								}
								glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN, capture_rec->query_id);
								glBeginTransformFeedback(capture_rec->tf_prim);
							}

						auto draw_surface_gl43 = [&](RasterizerStorageGLES3::Surface *s, int p_instances) {
							bool wf = false;
#if defined(DEBUG_ENABLED) && defined(GLES_OVER_GL)
							if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_WIREFRAME && s->array_wireframe_id) {
								if (rshader->raw_has_tessellation) {
									wf = true;
									glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s->index_id);
									glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
								} else {
									if (p_instances >= 0) {
										glDrawElementsInstanced(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr, p_instances);
										storage->info.render.vertices_count += s->index_array_len * p_instances;
									} else {
										glDrawElements(GL_LINES, s->index_wireframe_len, GL_UNSIGNED_INT, nullptr);
										storage->info.render.vertices_count += s->index_array_len;
									}
									return;
								}
							}
#endif
							GLenum prim = rshader->raw_has_tessellation ? GL_PATCHES : gl_primitive[s->primitive];
							if (s->index_array_len > 0) {
								GLenum idx_type = (s->array_len >= (1 << 16)) ? GL_UNSIGNED_INT : GL_UNSIGNED_SHORT;
								if (p_instances >= 0) {
									glDrawElementsInstanced(prim, s->index_array_len, idx_type, nullptr, p_instances);
									storage->info.render.vertices_count += s->index_array_len * p_instances;
								} else {
									glDrawElements(prim, s->index_array_len, idx_type, nullptr);
									storage->info.render.vertices_count += s->index_array_len;
								}
							} else {
								if (p_instances >= 0) {
									glDrawArraysInstanced(prim, 0, s->array_len, p_instances);
									storage->info.render.vertices_count += s->array_len * p_instances;
								} else {
									glDrawArrays(prim, 0, s->array_len);
									storage->info.render.vertices_count += s->array_len;
								}
							}
#if defined(DEBUG_ENABLED) && defined(GLES_OVER_GL)
							if (wf) {
								glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
							}
#endif
						};

						switch (e->instance->base_type) {
							case VS::INSTANCE_MESH: {
								RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);
								draw_surface_gl43(s, -1);
							} break;
							case VS::INSTANCE_MULTIMESH: {
								RasterizerStorageGLES3::MultiMesh *multi_mesh = static_cast<RasterizerStorageGLES3::MultiMesh *>(e->owner);
								RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);
								int amount = MIN(multi_mesh->size, multi_mesh->visible_instances);
								if (amount == -1) {
									amount = multi_mesh->size;
								}
								if (amount > 0) {
									draw_surface_gl43(s, amount);
								}
							} break;
							case VS::INSTANCE_PARTICLES: {
								RasterizerStorageGLES3::Particles *particles = static_cast<RasterizerStorageGLES3::Particles *>(e->owner);
								RasterizerStorageGLES3::Surface *s = static_cast<RasterizerStorageGLES3::Surface *>(e->geometry);
								int amount = particles->amount;
								if (particles->draw_order == VS::PARTICLES_DRAW_ORDER_LIFETIME) {
									int stride = sizeof(float) * 4 * 6;
									int split = int(Math::ceil(particles->phase * particles->amount));
									glBindBuffer(GL_ARRAY_BUFFER, particles->particle_buffers[0]);
									if (amount - split > 0) {
										glEnableVertexAttribArray(8);
										glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 3));
										glVertexAttribDivisor(8, 1);
										glEnableVertexAttribArray(9);
										glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 4));
										glVertexAttribDivisor(9, 1);
										glEnableVertexAttribArray(10);
										glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 5));
										glVertexAttribDivisor(10, 1);
										glEnableVertexAttribArray(11);
										glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + 0));
										glVertexAttribDivisor(11, 1);
										glEnableVertexAttribArray(12);
										glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(stride * split + sizeof(float) * 4 * 2));
										glVertexAttribDivisor(12, 1);
										draw_surface_gl43(s, amount - split);
									}
									if (split > 0) {
										glEnableVertexAttribArray(8);
										glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 3));
										glVertexAttribDivisor(8, 1);
										glEnableVertexAttribArray(9);
										glVertexAttribPointer(9, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 4));
										glVertexAttribDivisor(9, 1);
										glEnableVertexAttribArray(10);
										glVertexAttribPointer(10, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 5));
										glVertexAttribDivisor(10, 1);
										glEnableVertexAttribArray(11);
										glVertexAttribPointer(11, 4, GL_FLOAT, GL_FALSE, stride, nullptr);
										glVertexAttribDivisor(11, 1);
										glEnableVertexAttribArray(12);
										glVertexAttribPointer(12, 4, GL_FLOAT, GL_FALSE, stride, CAST_INT_TO_UCHAR_PTR(sizeof(float) * 4 * 2));
										glVertexAttribDivisor(12, 1);
										draw_surface_gl43(s, split);
									}
									glBindBuffer(GL_ARRAY_BUFFER, 0);
								} else if (amount > 0) {
									draw_surface_gl43(s, amount);
								}
							} break;
							default: {
							} break;
						}

							if (capture_rec != nullptr) {
								glEndTransformFeedback();
								glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);
								if (rshader->raw_tf_rasterizer_discard) {
									glDisable(GL_RASTERIZER_DISCARD);
								}
								glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);
								SharedGL43Context::get_singleton()->bind_transform_feedback(GL_TRANSFORM_FEEDBACK, 0);
								capture_rec->has_captured = true;
								capture_rec->query_pending = true;
							}
						}

						if (rshader->raw_image_count > 0) {
							SharedGL43Context::get_singleton()->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
							for (int iu = 0; iu < MIN(rshader->raw_image_count, (int)max_img_units); iu++) {
								SharedGL43Context::get_singleton()->bind_image_texture((uint32_t)iu, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);
							}
						}
						glActiveTexture(GL_TEXTURE0);
						glBindVertexArray(0);
						glBindFramebuffer(GL_FRAMEBUFFER, 0);
						glUseProgram(0);
					}
				}

				prev_material = nullptr;
				prev_geometry = nullptr;
				prev_owner = nullptr;
				prev_base_type = VS::INSTANCE_MAX;
				prev_shading = 0xFFFFFFFF;
				prev_skeleton = nullptr;
				prev_use_instancing = false;
				prev_octahedral_compression = false;
				prev_opaque_prepass = false;
				first = true;
				continue;
			}

			TessFeedbackRecord *consume_tf_33 = _find_active_tess_feedback(e->instance, e->geometry, (uintptr_t)material, storage->frame.count);
			if (consume_tf_33 != nullptr) {
				consume_tf_33->bind_main_vao();
			}

			glUseProgram(rshader->raw_program);

			const RasterizerStorageGLES3::Shader::RawBuiltins &rb = rshader->raw_builtins;

			if (rb.projection_matrix >= 0) upload_cm(rb.projection_matrix, p_projection);
			if (rb.inv_projection_matrix >= 0) upload_cm(rb.inv_projection_matrix, p_projection.inverse());
			if (rb.view_matrix >= 0) upload_xf(rb.view_matrix, view_xf);
			if (rb.camera_matrix >= 0) upload_xf(rb.camera_matrix, p_view_transform);
			if (rb.view_projection_matrix >= 0) {
				upload_cm(rb.view_projection_matrix, p_projection * CameraMatrix(view_xf));
			}
			if (rb.inv_view_projection_matrix >= 0) {
				upload_cm(rb.inv_view_projection_matrix, (p_projection * CameraMatrix(view_xf)).inverse());
			}
			if (rb.model_matrix >= 0) upload_xf(rb.model_matrix, model_xf);
			if (rb.inv_model_matrix >= 0) upload_xf(rb.inv_model_matrix, model_xf.affine_inverse());
			if (rb.modelview_matrix >= 0 || rb.inv_modelview_matrix >= 0 || rb.view_normal_matrix >= 0) {
				Transform mv_xf = view_xf * model_xf;
				if (rb.modelview_matrix >= 0) upload_xf(rb.modelview_matrix, mv_xf);
				if (rb.inv_modelview_matrix >= 0) upload_xf(rb.inv_modelview_matrix, mv_xf.affine_inverse());
				if (rb.view_normal_matrix >= 0) upload_mat3(rb.view_normal_matrix, mv_xf.basis.inverse().transposed());
			}
			if (rb.mvp_matrix >= 0) {
				CameraMatrix mvp = p_projection * CameraMatrix(view_xf * model_xf);
				upload_cm(rb.mvp_matrix, mvp);
			}
			if (rb.normal_matrix >= 0) {
				upload_mat3(rb.normal_matrix, model_xf.basis.inverse().transposed());
			}

			if (rb.camera_position >= 0) {
				glUniform3f(rb.camera_position, (float)p_view_transform.origin.x, (float)p_view_transform.origin.y, (float)p_view_transform.origin.z);
			}
			if (rb.camera_direction >= 0) {
				Vector3 fwd = -p_view_transform.basis.get_axis(2).normalized();
				glUniform3f(rb.camera_direction, (float)fwd.x, (float)fwd.y, (float)fwd.z);
			}
			if (rb.camera_up >= 0) {
				Vector3 up = p_view_transform.basis.get_axis(1).normalized();
				glUniform3f(rb.camera_up, (float)up.x, (float)up.y, (float)up.z);
			}
			if (rb.camera_right >= 0) {
				Vector3 right = p_view_transform.basis.get_axis(0).normalized();
				glUniform3f(rb.camera_right, (float)right.x, (float)right.y, (float)right.z);
			}
			if (rb.object_position >= 0) {
				glUniform3f(rb.object_position, (float)model_xf.origin.x, (float)model_xf.origin.y, (float)model_xf.origin.z);
			}
			if (rb.object_scale >= 0) {
				Vector3 sc = model_xf.basis.get_scale();
				glUniform3f(rb.object_scale, (float)sc.x, (float)sc.y, (float)sc.z);
			}
			if (rb.z_near >= 0) glUniform1f(rb.z_near, p_projection.get_z_near());
			if (rb.z_far >= 0) glUniform1f(rb.z_far, p_projection.get_z_far());
			if (rb.fov >= 0) glUniform1f(rb.fov, p_projection.get_fov());
			if (rb.aspect >= 0) glUniform1f(rb.aspect, p_projection.get_aspect());
			if (rb.is_orthogonal >= 0) glUniform1i(rb.is_orthogonal, p_projection.is_orthogonal() ? 1 : 0);

			if (rb.time >= 0) glUniform1f(rb.time, storage->frame.time[0]);
			if (rb.time_sin >= 0) glUniform1f(rb.time_sin, Math::sin(storage->frame.time[0]));
			if (rb.time_cos >= 0) glUniform1f(rb.time_cos, Math::cos(storage->frame.time[0]));
			if (rb.delta_time >= 0) {
				if (storage->frame.count != s_raw_last_frame) {
					uint64_t now = OS::get_singleton()->get_ticks_usec();
					s_raw_delta_time = (s_raw_last_usec != 0 && now >= s_raw_last_usec) ? (float)((now - s_raw_last_usec) / 1000000.0) : 0.0f;
					s_raw_last_usec = now;
					s_raw_last_frame = storage->frame.count;
				}
				glUniform1f(rb.delta_time, s_raw_delta_time);
			}
			if (rb.frame_count >= 0) {
				if (rb.frame_count_is_uint) {
					glUniform1ui(rb.frame_count, (GLuint)(storage->frame.count & 0xFFFFFFFFULL));
				} else {
					glUniform1i(rb.frame_count, (GLint)(storage->frame.count & 0x7FFFFFFFULL));
				}
			}

			if (rb.layer_mask >= 0) {
				if (rb.layer_mask_is_uint) {
					glUniform1ui(rb.layer_mask, (GLuint)e->instance->layer_mask);
				} else {
					glUniform1i(rb.layer_mask, (GLint)e->instance->layer_mask);
				}
			}
			if (rb.is_alpha_pass >= 0) glUniform1i(rb.is_alpha_pass, p_alpha_pass ? 1 : 0);
			if (rb.is_reverse_cull >= 0) glUniform1i(rb.is_reverse_cull, p_reverse_cull ? 1 : 0);
			if (rb.is_mirror >= 0) glUniform1i(rb.is_mirror, (e->sort_key & RenderList::SORT_KEY_MIRROR_FLAG) ? 1 : 0);

			if (storage->frame.current_rt) {
				RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
				if (rb.viewport_size >= 0) {
					glUniform2f(rb.viewport_size, (float)rt->width, (float)rt->height);
				}
				if (rb.screen_pixel_size >= 0) {
					glUniform2f(rb.screen_pixel_size, 1.0f / MAX(1.0f, (float)rt->width), 1.0f / MAX(1.0f, (float)rt->height));
				}
				if (rb.is_hdr >= 0) {
					glUniform1i(rb.is_hdr, rt->flags[RasterizerStorage::RENDER_TARGET_HDR] ? 1 : 0);
				}
				if (rb.output_is_srgb >= 0) {
					glUniform1i(rb.output_is_srgb, !rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR] ? 1 : 0);
				}

				int builtin_tex_unit = rshader->raw_sampler_count;
				auto bind_builtin_tex_id = [&](GLint p_loc, GLuint p_tex_id) {
					if (p_loc >= 0 && builtin_tex_unit < storage->config.max_texture_image_units) {
						WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + builtin_tex_unit);
						glBindTexture(GL_TEXTURE_2D, p_tex_id ? p_tex_id : storage->resources.white_tex);
						glUniform1i(p_loc, builtin_tex_unit);
						builtin_tex_unit++;
					}
				};
				auto bind_builtin_tex_rid = [&](GLint p_loc, RID p_rid) {
					if (p_loc >= 0) {
						GLuint tid = 0;
						if (p_rid.is_valid()) {
							RasterizerStorageGLES3::Texture *bt = storage->texture_owner.getornull(p_rid);
							if (bt) {
								bt = bt->get_ptr();
								if (bt) tid = bt->tex_id;
							}
						}
						bind_builtin_tex_id(p_loc, tid);
					}
				};

				GLuint scr_tex = (rt->effects.mip_maps[0].sizes.size() > 0) ? rt->effects.mip_maps[0].color : 0;
				bind_builtin_tex_id(rb.screen_texture, scr_tex);
				bind_builtin_tex_id(rb.depth_texture, rt->depth);
				bind_builtin_tex_rid(rb.diffuse_texture, rt->buffers.diffuse_texture);
				bind_builtin_tex_rid(rb.specular_texture, rt->buffers.specular_texture);
				bind_builtin_tex_rid(rb.normal_texture, rt->buffers.normal_texture);
				bind_builtin_tex_rid(rb.sss_texture, rt->buffers.sss_texture);
				bind_builtin_tex_rid(rb.custom_texture, rt->buffers.custom_texture);
				bind_builtin_tex_rid(rb.sln_texture, rt->buffers.sln_texture);
			}

			auto extract_floats = [](const Variant &p_v, int p_count, double *r_out, bool p_linear_color) {
				for (int k = 0; k < p_count; k++) {
					r_out[k] = 0.0;
				}
				switch (p_v.get_type()) {
					case Variant::BOOL:
						r_out[0] = bool(p_v) ? 1.0 : 0.0;
						break;
					case Variant::INT:
						r_out[0] = (double)(int64_t)p_v;
						break;
					case Variant::REAL:
						r_out[0] = (double)p_v;
						break;
					case Variant::VECTOR2: {
						Vector2 v = p_v;
						if (p_count > 0) r_out[0] = v.x;
						if (p_count > 1) r_out[1] = v.y;
					} break;
					case Variant::VECTOR3: {
						Vector3 v = p_v;
						if (p_count > 0) r_out[0] = v.x;
						if (p_count > 1) r_out[1] = v.y;
						if (p_count > 2) r_out[2] = v.z;
						if (p_count > 3) r_out[3] = 1.0;
					} break;
					case Variant::COLOR: {
						Color c = p_v;
						if (p_linear_color) c = c.to_linear();
						if (p_count > 0) r_out[0] = c.r;
						if (p_count > 1) r_out[1] = c.g;
						if (p_count > 2) r_out[2] = c.b;
						if (p_count > 3) r_out[3] = c.a;
					} break;
					case Variant::QUAT: {
						Quat q = p_v;
						if (p_count > 0) r_out[0] = q.x;
						if (p_count > 1) r_out[1] = q.y;
						if (p_count > 2) r_out[2] = q.z;
						if (p_count > 3) r_out[3] = q.w;
					} break;
					case Variant::RECT2: {
						Rect2 rc = p_v;
						if (p_count > 0) r_out[0] = rc.position.x;
						if (p_count > 1) r_out[1] = rc.position.y;
						if (p_count > 2) r_out[2] = rc.size.x;
						if (p_count > 3) r_out[3] = rc.size.y;
					} break;
					case Variant::PLANE: {
						Plane p = p_v;
						if (p_count > 0) r_out[0] = p.normal.x;
						if (p_count > 1) r_out[1] = p.normal.y;
						if (p_count > 2) r_out[2] = p.normal.z;
						if (p_count > 3) r_out[3] = p.d;
					} break;
					case Variant::POOL_INT_ARRAY: {
						PoolIntArray pa = p_v;
						int cnt = MIN(pa.size(), p_count);
						PoolIntArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k];
					} break;
					case Variant::POOL_REAL_ARRAY: {
						PoolRealArray pa = p_v;
						int cnt = MIN(pa.size(), p_count);
						PoolRealArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k];
					} break;
					case Variant::ARRAY: {
						Array a = p_v;
						int cnt = MIN(a.size(), p_count);
						for (int k = 0; k < cnt; k++) r_out[k] = (double)a[k];
					} break;
					default:
						break;
				}
			};

			auto extract_ints = [](const Variant &p_v, int p_count, int32_t *r_out, bool p_as_bool) {
				for (int k = 0; k < p_count; k++) {
					r_out[k] = 0;
				}
				switch (p_v.get_type()) {
					case Variant::BOOL: {
						int32_t bv = bool(p_v) ? 1 : 0;
						if (p_as_bool) {
							for (int k = 0; k < p_count; k++) r_out[k] = bv;
						} else {
							r_out[0] = bv;
						}
					} break;
					case Variant::INT: {
						int64_t iv = (int64_t)p_v;
						if (p_as_bool && p_count > 1) {
							for (int k = 0; k < p_count; k++) r_out[k] = ((iv & (1LL << k)) != 0) ? 1 : 0;
						} else {
							r_out[0] = (int32_t)iv;
						}
					} break;
					case Variant::REAL:
						r_out[0] = (int32_t)(double)p_v;
						break;
					case Variant::VECTOR2: {
						Vector2 v = p_v;
						if (p_count > 0) r_out[0] = (int32_t)v.x;
						if (p_count > 1) r_out[1] = (int32_t)v.y;
					} break;
					case Variant::VECTOR3: {
						Vector3 v = p_v;
						if (p_count > 0) r_out[0] = (int32_t)v.x;
						if (p_count > 1) r_out[1] = (int32_t)v.y;
						if (p_count > 2) r_out[2] = (int32_t)v.z;
					} break;
					case Variant::RECT2: {
						Rect2 rc = p_v;
						if (p_count > 0) r_out[0] = (int32_t)rc.position.x;
						if (p_count > 1) r_out[1] = (int32_t)rc.position.y;
						if (p_count > 2) r_out[2] = (int32_t)rc.size.x;
						if (p_count > 3) r_out[3] = (int32_t)rc.size.y;
					} break;
					case Variant::PLANE: {
						Plane p = p_v;
						if (p_count > 0) r_out[0] = (int32_t)p.normal.x;
						if (p_count > 1) r_out[1] = (int32_t)p.normal.y;
						if (p_count > 2) r_out[2] = (int32_t)p.normal.z;
						if (p_count > 3) r_out[3] = (int32_t)p.d;
					} break;
					case Variant::QUAT: {
						Quat q = p_v;
						if (p_count > 0) r_out[0] = (int32_t)q.x;
						if (p_count > 1) r_out[1] = (int32_t)q.y;
						if (p_count > 2) r_out[2] = (int32_t)q.z;
						if (p_count > 3) r_out[3] = (int32_t)q.w;
					} break;
					case Variant::COLOR: {
						Color c = p_v;
						if (p_count > 0) r_out[0] = (int32_t)c.r;
						if (p_count > 1) r_out[1] = (int32_t)c.g;
						if (p_count > 2) r_out[2] = (int32_t)c.b;
						if (p_count > 3) r_out[3] = (int32_t)c.a;
					} break;
					case Variant::POOL_INT_ARRAY: {
						PoolIntArray pa = p_v;
						int cnt = MIN(pa.size(), p_count);
						PoolIntArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) r_out[k] = r[k];
					} break;
					case Variant::ARRAY: {
						Array a = p_v;
						int cnt = MIN(a.size(), p_count);
						for (int k = 0; k < cnt; k++) r_out[k] = (int32_t)(int64_t)a[k];
					} break;
					default:
						break;
				}
				if (p_as_bool) {
					for (int k = 0; k < p_count; k++) r_out[k] = (r_out[k] != 0) ? 1 : 0;
				}
			};

			auto extract_uints = [](const Variant &p_v, int p_count, uint32_t *r_out) {
				for (int k = 0; k < p_count; k++) {
					r_out[k] = 0;
				}
				switch (p_v.get_type()) {
					case Variant::BOOL:
						r_out[0] = bool(p_v) ? 1u : 0u;
						break;
					case Variant::INT:
						r_out[0] = (uint32_t)(int64_t)p_v;
						break;
					case Variant::REAL:
						r_out[0] = (uint32_t)MAX(0.0, (double)p_v);
						break;
					case Variant::VECTOR2: {
						Vector2 v = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)v.x);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)v.y);
					} break;
					case Variant::VECTOR3: {
						Vector3 v = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)v.x);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)v.y);
						if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)v.z);
					} break;
					case Variant::RECT2: {
						Rect2 rc = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)rc.position.x);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)rc.position.y);
						if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)rc.size.x);
						if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)rc.size.y);
					} break;
					case Variant::PLANE: {
						Plane p = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)p.normal.x);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)p.normal.y);
						if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)p.normal.z);
						if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)p.d);
					} break;
					case Variant::QUAT: {
						Quat q = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0, (double)q.x);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0, (double)q.y);
						if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0, (double)q.z);
						if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0, (double)q.w);
					} break;
					case Variant::COLOR: {
						Color c = p_v;
						if (p_count > 0) r_out[0] = (uint32_t)MAX(0.0f, c.r);
						if (p_count > 1) r_out[1] = (uint32_t)MAX(0.0f, c.g);
						if (p_count > 2) r_out[2] = (uint32_t)MAX(0.0f, c.b);
						if (p_count > 3) r_out[3] = (uint32_t)MAX(0.0f, c.a);
					} break;
					case Variant::POOL_INT_ARRAY: {
						PoolIntArray pa = p_v;
						int cnt = MIN(pa.size(), p_count);
						PoolIntArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) r_out[k] = (uint32_t)r[k];
					} break;
					case Variant::ARRAY: {
						Array a = p_v;
						int cnt = MIN(a.size(), p_count);
						for (int k = 0; k < cnt; k++) r_out[k] = (uint32_t)(int64_t)a[k];
					} break;
					default:
						break;
				}
			};

			auto extract_matrix = [](const Variant &p_v, int p_cols, int p_rows, double *r_out) {
				int total = p_cols * p_rows;
				for (int k = 0; k < total; k++) {
					r_out[k] = 0.0;
				}
				switch (p_v.get_type()) {
					case Variant::TRANSFORM2D: {
						Transform2D t = p_v;
						int max_c = MIN(3, p_cols);
						int max_r = MIN(2, p_rows);
						for (int c = 0; c < max_c; c++) {
							for (int r = 0; r < max_r; r++) {
								r_out[c * p_rows + r] = t.elements[c][r];
							}
						}
						if (p_cols >= 3 && p_rows >= 3) {
							r_out[2 * p_rows + 2] = 1.0;
						}
					} break;
					case Variant::BASIS: {
						Basis b = p_v;
						int max_c = MIN(3, p_cols);
						int max_r = MIN(3, p_rows);
						for (int c = 0; c < max_c; c++) {
							for (int r = 0; r < max_r; r++) {
								r_out[c * p_rows + r] = b.elements[r][c];
							}
						}
						if (p_cols == 4 && p_rows == 4) {
							r_out[15] = 1.0;
						}
					} break;
					case Variant::TRANSFORM: {
						Transform t = p_v;
						int max_c = MIN(3, p_cols);
						int max_r = MIN(3, p_rows);
						for (int c = 0; c < max_c; c++) {
							for (int r = 0; r < max_r; r++) {
								r_out[c * p_rows + r] = t.basis.elements[r][c];
							}
						}
						if (p_cols >= 4) {
							for (int r = 0; r < max_r; r++) {
								r_out[3 * p_rows + r] = t.origin[r];
							}
							if (p_rows == 4) {
								r_out[3 * 4 + 3] = 1.0;
							}
						}
					} break;
					case Variant::POOL_REAL_ARRAY: {
						PoolRealArray pa = p_v;
						int cnt = MIN(pa.size(), total);
						PoolRealArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) r_out[k] = (double)r[k];
					} break;
					case Variant::ARRAY: {
						Array a = p_v;
						int cnt = MIN(a.size(), total);
						for (int k = 0; k < cnt; k++) r_out[k] = (double)a[k];
					} break;
					default:
						break;
				}
			};

			int tc = material->textures.size();
			const RID *mtex = material->textures.ptr();
			const RasterizerStorageGLES3::Shader::RawUniform *ru_ptr = rshader->raw_uniforms.ptr();
			int ru_count = rshader->raw_uniforms.size();

			auto resolve_raw_tex = [&](int p_slot, GLenum p_default_target, GLuint &r_tex, GLenum &r_target, GLenum &r_int_fmt, bool &r_compressed, uint32_t &r_rid_id, uint32_t &r_version, int &r_w, int &r_h, bool &r_dynamic) {
				r_tex = 0;
				r_target = p_default_target;
				r_int_fmt = 0;
				r_compressed = false;
				r_rid_id = 0;
				r_version = 0;
				r_w = 0;
				r_h = 0;
				r_dynamic = false;
				if (p_slot >= 0 && p_slot < tc && mtex[p_slot].is_valid()) {
					RID tid = mtex[p_slot];
					if (storage->texture_owner.owns(tid)) {
						RasterizerStorageGLES3::Texture *t = storage->texture_owner.getornull(tid);
						if (t) {
							t = t->get_ptr();
							if (t->render_target) {
								t->render_target->used_in_frame = true;
								r_dynamic = true;
							}
							r_target = t->target;
							r_tex = t->tex_id;
							r_int_fmt = t->gl_internal_format_cache;
							r_compressed = t->compressed;
							r_rid_id = tid.get_id();
							r_version = t->version;
							r_w = t->width;
							r_h = t->height;
						}
					} else if (GL43Server::get_singleton()) {
						uint32_t gl_tex = 0, gl_target = 0, gl_fmt = 0;
						if (GL43Server::get_singleton()->resolve_own_texture(tid, gl_tex, gl_target, gl_fmt)) {
							r_tex = (GLuint)gl_tex;
							r_target = (GLenum)gl_target;
							r_int_fmt = (GLenum)gl_fmt;
							r_rid_id = tid.get_id();
						}
					}
				}
			};

			if (rshader->raw_image_count > 0) {
				s_image_procs.ensure_loaded();
				if (s_image_procs.bind_image_texture) {
					auto bind_raw_image_slot = [&](int p_img_unit, int p_slot) {
						GLuint tex = 0;
						GLenum target = GL_TEXTURE_2D;
						GLenum int_fmt = 0;
						bool compressed = false;
						uint32_t rid_id = 0, version = 0;
						int tw = 0, th = 0;
						bool dynamic = false;
						resolve_raw_tex(p_slot, GL_TEXTURE_2D, tex, target, int_fmt, compressed, rid_id, version, tw, th, dynamic);
#ifdef GLES_OVER_GL
						if (tex != 0 && int_fmt == 0) {
							GLint queried = 0;
							WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
							glBindTexture(target, tex);
							glGetTexLevelParameteriv(target, 0, GL_TEXTURE_INTERNAL_FORMAT, &queried);
							glBindTexture(target, 0);
							int_fmt = (GLenum)queried;
						}
#endif
						GLenum img_fmt = int_fmt ? _sanitize_raw_image_format(int_fmt, compressed) : GL_RGBA8;
						if (tex != 0 && img_fmt == 0 && target == GL_TEXTURE_2D && tw > 0 && th > 0) {
							GLenum conv_fmt = GL_RGBA8;
							GLuint conv_tex = s_raw_image_convert_cache.get_converted_rgba(rid_id, tex, int_fmt, tw, th, version, dynamic, storage->frame.count, conv_fmt);
							if (conv_tex != 0) {
								tex = conv_tex;
								img_fmt = conv_fmt;
							}
						}
						if (tex != 0 && img_fmt != 0) {
							GLboolean layered = (target == GL_TEXTURE_3D || target == GL_TEXTURE_2D_ARRAY || target == GL_TEXTURE_CUBE_MAP || target == GL_TEXTURE_CUBE_MAP_ARRAY) ? GL_TRUE : GL_FALSE;
							s_image_procs.bind_image_texture((GLuint)p_img_unit, tex, 0, layered, 0, GL_READ_WRITE, img_fmt);
						} else {
							s_image_procs.bind_image_texture((GLuint)p_img_unit, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
						}
					};

					for (int ui = 0; ui < ru_count; ui++) {
						const RasterizerStorageGLES3::Shader::RawUniform &ru = ru_ptr[ui];
						if (ru.img_unit < 0) {
							continue;
						}
						if (ru.is_array) {
							Vector<GLint> units;
							units.resize(ru.array_size);
							GLint *uptr = units.ptrw();
							for (int k = 0; k < ru.array_size; k++) {
								int unit = ru.img_unit + k;
								uptr[k] = unit;
								bind_raw_image_slot(unit, ru.tex_slot + k);
							}
							glUniform1iv(ru.location, ru.array_size, uptr);
						} else {
							bind_raw_image_slot(ru.img_unit, ru.tex_slot);
							glUniform1i(ru.location, ru.img_unit);
						}
					}
				}
			}

			for (int ui = 0; ui < ru_count; ui++) {
				const RasterizerStorageGLES3::Shader::RawUniform &ru = ru_ptr[ui];
				if (ru.img_unit >= 0) {
					continue;
				}
				if (ru.tex_unit >= 0) {
					GLenum default_target = GL_TEXTURE_2D;
					switch (ru.gl_type) {
						case GL_SAMPLER_3D:
						case GL_INT_SAMPLER_3D:
						case GL_UNSIGNED_INT_SAMPLER_3D:
							default_target = GL_TEXTURE_3D;
							break;
						case GL_SAMPLER_CUBE:
						case GL_SAMPLER_CUBE_SHADOW:
						case GL_INT_SAMPLER_CUBE:
						case GL_UNSIGNED_INT_SAMPLER_CUBE:
							default_target = GL_TEXTURE_CUBE_MAP;
							break;
						case GL_SAMPLER_2D_ARRAY:
						case GL_SAMPLER_2D_ARRAY_SHADOW:
						case GL_INT_SAMPLER_2D_ARRAY:
						case GL_UNSIGNED_INT_SAMPLER_2D_ARRAY:
						case GL_SAMPLER_2D_MULTISAMPLE_ARRAY:
						case GL_INT_SAMPLER_2D_MULTISAMPLE_ARRAY:
						case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY:
							default_target = GL_TEXTURE_2D_ARRAY;
							break;
						case GL_SAMPLER_CUBE_MAP_ARRAY:
						case GL_SAMPLER_CUBE_MAP_ARRAY_SHADOW:
						case GL_INT_SAMPLER_CUBE_MAP_ARRAY:
						case GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY:
							default_target = GL_TEXTURE_CUBE_MAP_ARRAY;
							break;
						case GL_SAMPLER_1D:
						case GL_SAMPLER_1D_SHADOW:
						case GL_INT_SAMPLER_1D:
						case GL_UNSIGNED_INT_SAMPLER_1D:
							default_target = GL_TEXTURE_1D;
							break;
						case GL_SAMPLER_1D_ARRAY:
						case GL_SAMPLER_1D_ARRAY_SHADOW:
						case GL_INT_SAMPLER_1D_ARRAY:
						case GL_UNSIGNED_INT_SAMPLER_1D_ARRAY:
							default_target = GL_TEXTURE_1D_ARRAY;
							break;
						case GL_SAMPLER_2D_RECT:
						case GL_SAMPLER_2D_RECT_SHADOW:
							default_target = GL_TEXTURE_RECTANGLE;
							break;
						case GL_SAMPLER_2D_MULTISAMPLE:
						case GL_INT_SAMPLER_2D_MULTISAMPLE:
						case GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE:
							default_target = GL_TEXTURE_2D_MULTISAMPLE;
							break;
						default:
							default_target = GL_TEXTURE_2D;
							break;
					}

					if (ru.is_array) {
						Vector<GLint> units;
						units.resize(ru.array_size);
						GLint *uptr = units.ptrw();
						for (int k = 0; k < ru.array_size; k++) {
							int unit = ru.tex_unit + k;
							uptr[k] = unit;
							WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + unit);
							GLenum target = default_target;
							GLuint tex = 0;
							GLenum int_fmt = 0;
							bool dummy_comp = false, dummy_dyn = false;
							uint32_t dummy_id = 0, dummy_ver = 0;
							int dummy_w = 0, dummy_h = 0;
							resolve_raw_tex(ru.tex_slot + k, default_target, tex, target, int_fmt, dummy_comp, dummy_id, dummy_ver, dummy_w, dummy_h, dummy_dyn);
							if (tex == 0 && default_target == GL_TEXTURE_2D) {
								tex = storage->resources.white_tex;
							}
							glBindTexture(target, tex);
						}
						glUniform1iv(ru.location, ru.array_size, uptr);
					} else {
						WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + ru.tex_unit);
						GLenum target = default_target;
						GLuint tex = 0;
						GLenum int_fmt = 0;
						bool dummy_comp = false, dummy_dyn = false;
						uint32_t dummy_id = 0, dummy_ver = 0;
						int dummy_w = 0, dummy_h = 0;
						resolve_raw_tex(ru.tex_slot, default_target, tex, target, int_fmt, dummy_comp, dummy_id, dummy_ver, dummy_w, dummy_h, dummy_dyn);
						if (tex == 0 && default_target == GL_TEXTURE_2D) {
							tex = storage->resources.white_tex;
						}
						glBindTexture(target, tex);
						glUniform1i(ru.location, ru.tex_unit);
					}
					continue;
				}

				const Map<StringName, Variant>::Element *V = material->params.find(ru.name);
				const Variant &val = V ? V->get() : ru.default_value;
				if (val.get_type() == Variant::NIL) {
					continue;
				}

				bool is_double_type = false;
				bool is_bool_type = false;
				bool is_int_type = false;
				bool is_uint_type = false;
				int vec_comps = 0;
				int mat_cols = 0;
				int mat_rows = 0;

				switch (ru.gl_type) {
					case GL_BOOL: is_bool_type = true; vec_comps = 1; break;
					case GL_BOOL_VEC2: is_bool_type = true; vec_comps = 2; break;
					case GL_BOOL_VEC3: is_bool_type = true; vec_comps = 3; break;
					case GL_BOOL_VEC4: is_bool_type = true; vec_comps = 4; break;
					case GL_INT: is_int_type = true; vec_comps = 1; break;
					case GL_INT_VEC2: is_int_type = true; vec_comps = 2; break;
					case GL_INT_VEC3: is_int_type = true; vec_comps = 3; break;
					case GL_INT_VEC4: is_int_type = true; vec_comps = 4; break;
					case GL_UNSIGNED_INT: is_uint_type = true; vec_comps = 1; break;
					case GL_UNSIGNED_INT_VEC2: is_uint_type = true; vec_comps = 2; break;
					case GL_UNSIGNED_INT_VEC3: is_uint_type = true; vec_comps = 3; break;
					case GL_UNSIGNED_INT_VEC4: is_uint_type = true; vec_comps = 4; break;
					case GL_DOUBLE: is_double_type = true; vec_comps = 1; break;
					case GL_DOUBLE_VEC2: is_double_type = true; vec_comps = 2; break;
					case GL_DOUBLE_VEC3: is_double_type = true; vec_comps = 3; break;
					case GL_DOUBLE_VEC4: is_double_type = true; vec_comps = 4; break;
					case GL_FLOAT: vec_comps = 1; break;
					case GL_FLOAT_VEC2: vec_comps = 2; break;
					case GL_FLOAT_VEC3: vec_comps = 3; break;
					case GL_FLOAT_VEC4: vec_comps = 4; break;
					case GL_DOUBLE_MAT2: is_double_type = true; mat_cols = 2; mat_rows = 2; break;
					case GL_DOUBLE_MAT3: is_double_type = true; mat_cols = 3; mat_rows = 3; break;
					case GL_DOUBLE_MAT4: is_double_type = true; mat_cols = 4; mat_rows = 4; break;
					case GL_DOUBLE_MAT2x3: is_double_type = true; mat_cols = 2; mat_rows = 3; break;
					case GL_DOUBLE_MAT2x4: is_double_type = true; mat_cols = 2; mat_rows = 4; break;
					case GL_DOUBLE_MAT3x2: is_double_type = true; mat_cols = 3; mat_rows = 2; break;
					case GL_DOUBLE_MAT3x4: is_double_type = true; mat_cols = 3; mat_rows = 4; break;
					case GL_DOUBLE_MAT4x2: is_double_type = true; mat_cols = 4; mat_rows = 2; break;
					case GL_DOUBLE_MAT4x3: is_double_type = true; mat_cols = 4; mat_rows = 3; break;
					case GL_FLOAT_MAT2: mat_cols = 2; mat_rows = 2; break;
					case GL_FLOAT_MAT3: mat_cols = 3; mat_rows = 3; break;
					case GL_FLOAT_MAT4: mat_cols = 4; mat_rows = 4; break;
					case GL_FLOAT_MAT2x3: mat_cols = 2; mat_rows = 3; break;
					case GL_FLOAT_MAT2x4: mat_cols = 2; mat_rows = 4; break;
					case GL_FLOAT_MAT3x2: mat_cols = 3; mat_rows = 2; break;
					case GL_FLOAT_MAT3x4: mat_cols = 3; mat_rows = 4; break;
					case GL_FLOAT_MAT4x2: mat_cols = 4; mat_rows = 2; break;
					case GL_FLOAT_MAT4x3: mat_cols = 4; mat_rows = 3; break;
					default:
						break;
				}

				if (is_double_type) {
					s_double_uniform_procs.ensure_loaded();
				}

				const int n = MAX(1, ru.array_size);

				if (mat_cols > 0 && mat_rows > 0) {
					int stride = mat_cols * mat_rows;
					Vector<double> dbuf;
					dbuf.resize(n * stride);
					double *ddst = dbuf.ptrw();
					memset(ddst, 0, sizeof(double) * dbuf.size());

					if (!ru.is_array) {
						extract_matrix(val, mat_cols, mat_rows, ddst);
					} else if (val.get_type() == Variant::ARRAY) { Array arr = val; int cnt = MIN(arr.size(), n); for (int ai = 0; ai < cnt; ai++) extract_matrix_shared(arr[ai], mat_cols, mat_rows, ddst + ai * stride); }
					else if (val.get_type() == Variant::POOL_REAL_ARRAY) { PoolRealArray pa = val; int cnt = MIN(pa.size(), n * stride); PoolRealArray::Read r = pa.read(); for (int k = 0; k < cnt; k++) ddst[k] = (double)r[k]; }

					if (is_double_type) {
						if (mat_cols == 2 && mat_rows == 2 && s_double_uniform_procs.m2dv) s_double_uniform_procs.m2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 3 && s_double_uniform_procs.m3dv) s_double_uniform_procs.m3dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 4 && s_double_uniform_procs.m4dv) s_double_uniform_procs.m4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 2 && mat_rows == 3 && s_double_uniform_procs.m2x3dv) s_double_uniform_procs.m2x3dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 2 && mat_rows == 4 && s_double_uniform_procs.m2x4dv) s_double_uniform_procs.m2x4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 2 && s_double_uniform_procs.m3x2dv) s_double_uniform_procs.m3x2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 3 && mat_rows == 4 && s_double_uniform_procs.m3x4dv) s_double_uniform_procs.m3x4dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 2 && s_double_uniform_procs.m4x2dv) s_double_uniform_procs.m4x2dv(ru.location, n, GL_FALSE, ddst);
						else if (mat_cols == 4 && mat_rows == 3 && s_double_uniform_procs.m4x3dv) s_double_uniform_procs.m4x3dv(ru.location, n, GL_FALSE, ddst);
					} else {
						Vector<float> fbuf;
						fbuf.resize(n * stride);
						float *fdst = fbuf.ptrw();
						for (int k = 0; k < n * stride; k++) fdst[k] = (float)ddst[k];

						if (mat_cols == 2 && mat_rows == 2) glUniformMatrix2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 3) glUniformMatrix3fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 4) glUniformMatrix4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 2 && mat_rows == 3) glUniformMatrix2x3fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 2 && mat_rows == 4) glUniformMatrix2x4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 2) glUniformMatrix3x2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 3 && mat_rows == 4) glUniformMatrix3x4fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 2) glUniformMatrix4x2fv(ru.location, n, GL_FALSE, fdst);
						else if (mat_cols == 4 && mat_rows == 3) glUniformMatrix4x3fv(ru.location, n, GL_FALSE, fdst);
					}
					continue;
				}

				if (is_bool_type || is_int_type) {
					Vector<GLint> ibuf;
					ibuf.resize(n * vec_comps);
					GLint *idst = ibuf.ptrw();
					memset(idst, 0, sizeof(GLint) * ibuf.size());

					if (!ru.is_array) {
						extract_ints(val, vec_comps, idst, is_bool_type);
					} else if (val.get_type() == Variant::ARRAY) {
						Array arr = val;
						int cnt = MIN(arr.size(), n);
						for (int ai = 0; ai < cnt; ai++) {
							extract_ints(arr[ai], vec_comps, idst + ai * vec_comps, is_bool_type);
						}
					} else if (val.get_type() == Variant::POOL_INT_ARRAY) {
						PoolIntArray pa = val;
						if (is_bool_type && vec_comps > 1 && pa.size() <= n) {
							int cnt = MIN(pa.size(), n);
							PoolIntArray::Read r = pa.read();
							for (int ai = 0; ai < cnt; ai++) {
								for (int c = 0; c < vec_comps; c++) {
									idst[ai * vec_comps + c] = ((r[ai] & (1 << c)) != 0) ? 1 : 0;
								}
							}
						} else {
							int cnt = MIN(pa.size(), n * vec_comps);
							PoolIntArray::Read r = pa.read();
							for (int k = 0; k < cnt; k++) {
								idst[k] = is_bool_type ? (r[k] != 0 ? 1 : 0) : r[k];
							}
						}
					}

					if (vec_comps == 1) glUniform1iv(ru.location, n, idst);
					else if (vec_comps == 2) glUniform2iv(ru.location, n, idst);
					else if (vec_comps == 3) glUniform3iv(ru.location, n, idst);
					else if (vec_comps == 4) glUniform4iv(ru.location, n, idst);
					continue;
				}

				if (is_uint_type) {
					Vector<GLuint> ubuf;
					ubuf.resize(n * vec_comps);
					GLuint *udst = ubuf.ptrw();
					memset(udst, 0, sizeof(GLuint) * ubuf.size());

					if (!ru.is_array) {
						extract_uints(val, vec_comps, udst);
					} else if (val.get_type() == Variant::ARRAY) {
						Array arr = val;
						int cnt = MIN(arr.size(), n);
						for (int ai = 0; ai < cnt; ai++) {
							extract_uints(arr[ai], vec_comps, udst + ai * vec_comps);
						}
					} else if (val.get_type() == Variant::POOL_INT_ARRAY) {
						PoolIntArray pa = val;
						int cnt = MIN(pa.size(), n * vec_comps);
						PoolIntArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) udst[k] = (GLuint)r[k];
					}

					if (vec_comps == 1) glUniform1uiv(ru.location, n, udst);
					else if (vec_comps == 2) glUniform2uiv(ru.location, n, udst);
					else if (vec_comps == 3) glUniform3uiv(ru.location, n, udst);
					else if (vec_comps == 4) glUniform4uiv(ru.location, n, udst);
					continue;
				}

				if (vec_comps > 0) {
					Vector<double> dbuf;
					dbuf.resize(n * vec_comps);
					double *ddst = dbuf.ptrw();
					memset(ddst, 0, sizeof(double) * dbuf.size());

					if (!ru.is_array) {
						extract_floats(val, vec_comps, ddst, true);
					} else if (val.get_type() == Variant::ARRAY) {
						Array arr = val;
						int cnt = MIN(arr.size(), n);
						for (int ai = 0; ai < cnt; ai++) {
							extract_floats(arr[ai], vec_comps, ddst + ai * vec_comps, true);
						}
					} else if (val.get_type() == Variant::POOL_REAL_ARRAY) {
						PoolRealArray pa = val;
						int cnt = MIN(pa.size(), n * vec_comps);
						PoolRealArray::Read r = pa.read();
						for (int k = 0; k < cnt; k++) ddst[k] = (double)r[k];
					} else if (val.get_type() == Variant::POOL_VECTOR2_ARRAY && vec_comps == 2) {
						PoolVector2Array pa = val;
						int cnt = MIN(pa.size(), n);
						PoolVector2Array::Read r = pa.read();
						for (int ai = 0; ai < cnt; ai++) {
							ddst[ai * 2 + 0] = r[ai].x;
							ddst[ai * 2 + 1] = r[ai].y;
						}
					} else if (val.get_type() == Variant::POOL_VECTOR3_ARRAY && vec_comps >= 3) {
						PoolVector3Array pa = val;
						int cnt = MIN(pa.size(), n);
						PoolVector3Array::Read r = pa.read();
						for (int ai = 0; ai < cnt; ai++) {
							ddst[ai * vec_comps + 0] = r[ai].x;
							ddst[ai * vec_comps + 1] = r[ai].y;
							ddst[ai * vec_comps + 2] = r[ai].z;
							if (vec_comps == 4) ddst[ai * 4 + 3] = 1.0;
						}
					} else if (val.get_type() == Variant::POOL_COLOR_ARRAY && vec_comps >= 3) {
						PoolColorArray pa = val;
						int cnt = MIN(pa.size(), n);
						PoolColorArray::Read r = pa.read();
						for (int ai = 0; ai < cnt; ai++) {
							Color c = r[ai].to_linear();
							ddst[ai * vec_comps + 0] = c.r;
							ddst[ai * vec_comps + 1] = c.g;
							ddst[ai * vec_comps + 2] = c.b;
							if (vec_comps == 4) ddst[ai * 4 + 3] = c.a;
						}
					}

					if (is_double_type) {
						if (vec_comps == 1 && s_double_uniform_procs.u1dv) s_double_uniform_procs.u1dv(ru.location, n, ddst);
						else if (vec_comps == 2 && s_double_uniform_procs.u2dv) s_double_uniform_procs.u2dv(ru.location, n, ddst);
						else if (vec_comps == 3 && s_double_uniform_procs.u3dv) s_double_uniform_procs.u3dv(ru.location, n, ddst);
						else if (vec_comps == 4 && s_double_uniform_procs.u4dv) s_double_uniform_procs.u4dv(ru.location, n, ddst);
					} else {
						Vector<float> fbuf;
						fbuf.resize(n * vec_comps);
						float *fdst = fbuf.ptrw();
						for (int k = 0; k < n * vec_comps; k++) fdst[k] = (float)ddst[k];

						if (vec_comps == 1) glUniform1fv(ru.location, n, fdst);
						else if (vec_comps == 2) glUniform2fv(ru.location, n, fdst);
						else if (vec_comps == 3) glUniform3fv(ru.location, n, fdst);
						else if (vec_comps == 4) glUniform4fv(ru.location, n, fdst);
					}
				}
			}

			if (consume_tf_33 != nullptr) {
				GLsizei vcount = consume_tf_33->resolve_vertex_count();
				if (vcount > 0) {
					glDrawArrays(consume_tf_33->tf_prim, 0, vcount);
					storage->info.render.vertices_count += vcount;
				}
			} else {
				_render_geometry(e);
			}

			if (rshader->raw_image_count > 0) {
				if (s_image_procs.memory_barrier) {
					s_image_procs.memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
				}
				if (s_image_procs.bind_image_texture) {
					for (int iu = 0; iu < rshader->raw_image_count; iu++) {
						s_image_procs.bind_image_texture((GLuint)iu, 0, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
					}
				}
			}

			glUseProgram(0);
			prev_material = nullptr;
			prev_geometry = nullptr;
			prev_owner = nullptr;
			prev_base_type = VS::INSTANCE_MAX;
			prev_shading = 0xFFFFFFFF;
			prev_skeleton = nullptr;
			prev_use_instancing = false;
			prev_octahedral_compression = false;
			prev_opaque_prepass = false;
			first = true;
			continue;
		}

		RasterizerStorageGLES3::Skeleton *skeleton = nullptr;
		if (e->instance->skeleton.is_valid()) {
			skeleton = storage->skeleton_owner.getornull(e->instance->skeleton);
		}

		bool rebind = first;

		uint32_t shading = (e->sort_key >> RenderList::SORT_KEY_SHADING_SHIFT) & RenderList::SORT_KEY_SHADING_MASK;

		// Setup blob shadows
		bool use_opaque_prepass_temp = e->sort_key & RenderList::SORT_KEY_OPAQUE_PRE_PASS;
		bool blob_shadows = allow_blob_shadows && !material->shader->spatial.unshaded && !material->shader->spatial.no_blob_shadows && !use_opaque_prepass_temp;
		if (blob_shadows) {
			VisualServerScene::Instance *instance = (VisualServerScene::Instance *)(e->instance);
			instance_aabb = &instance->transformed_aabb;
		}
		state.scene_shader.set_conditional(SceneShaderGLES3::USE_BLOB_SHADOWS, blob_shadows);

		if (!p_shadow) {
			bool use_directional = directional_light != nullptr;
			if (p_directional_add) {
				use_directional = use_directional && !(e->instance->baked_light && directional_light->light_ptr->bake_mode == VS::LightBakeMode::LIGHT_BAKE_ALL);
				use_directional = use_directional && ((e->instance->layer_mask & directional_light->light_ptr->cull_mask) != 0);
				use_directional = use_directional && ((e->sort_key & SORT_KEY_UNSHADED_FLAG) == 0);
				if (!use_directional) {
					continue; // It's a directional-only pass and the directional light is disabled
				}
			} else {
				use_directional = use_directional && (e->sort_key & SORT_KEY_NO_DIRECTIONAL_FLAG) == 0;
			}

			if (shading != prev_shading) {
				if (e->sort_key & SORT_KEY_UNSHADED_FLAG) {
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADELESS, true);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_FORWARD_LIGHTING, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_VERTEX_LIGHTING, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHT_DIRECTIONAL, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_DIRECTIONAL_SHADOW, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM4, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM3, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM2, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_LOW, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_HIGH, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_USE_DITHERING, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_GI_PROBES, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_CAPTURE, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_LAYERED, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_CONTACT_SHADOWS, false);

					//state.scene_shader.set_conditional(SceneShaderGLES3::SHADELESS,true);
				} else {
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_GI_PROBES, e->instance->gi_probe_instances.size() > 0);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP, e->instance->lightmap.is_valid() && e->instance->gi_probe_instances.size() == 0);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_LAYERED, e->instance->lightmap_slice != -1);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_CAPTURE, !e->instance->lightmap_capture_data.empty() && !e->instance->lightmap.is_valid() && e->instance->gi_probe_instances.size() == 0);

					const bool use_pcss = (shadow_filter_mode == SHADOW_FILTER_PCSS) || rts_active_for_scene;
					// Encode PCSS using the unused (SHADELESS && SHADOW_MODE_PCF_LOW && SHADOW_MODE_PCF_HIGH) combination
					// so we stay within the 31-bit conditional limit (bit 31 is reserved for UBERSHADER_FLAG).
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADELESS, use_pcss);

					state.scene_shader.set_conditional(SceneShaderGLES3::USE_FORWARD_LIGHTING, !p_directional_add);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_VERTEX_LIGHTING, !rts_active_for_scene && (e->sort_key & SORT_KEY_VERTEX_LIT_FLAG));

					state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHT_DIRECTIONAL, use_directional);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_DIRECTIONAL_SHADOW, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM4, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM3, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM2, false);
					state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, false);
					// If both "low" and "high" are enabled (without SHADELESS), PCF25 is used.
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_LOW, use_pcss || shadow_filter_mode == SHADOW_FILTER_PCF5 || shadow_filter_mode == SHADOW_FILTER_PCF25);
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_HIGH, use_pcss || shadow_filter_mode == SHADOW_FILTER_PCF13 || shadow_filter_mode == SHADOW_FILTER_PCF25);
					state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_USE_DITHERING, shadow_use_dithering);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, use_radiance_map);
					state.scene_shader.set_conditional(SceneShaderGLES3::USE_CONTACT_SHADOWS, state.used_contact_shadows);

					if (use_directional) {
						if (p_directional_shadows && directional_light->light_ptr->shadow) {
							state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_DIRECTIONAL_SHADOW, true);

							switch (directional_light->light_ptr->directional_shadow_mode) {
								case VS::LIGHT_DIRECTIONAL_SHADOW_ORTHOGONAL:
									break; //none
								case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_2_SPLITS:
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM2, true);
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, directional_light->light_ptr->directional_blend_splits);
									break;
								case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_3_SPLITS:
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM3, true);
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, directional_light->light_ptr->directional_blend_splits);
									break;
								case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_4_SPLITS:
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM4, true);
									state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, directional_light->light_ptr->directional_blend_splits);
									break;
							}
						}
					}
				}

				rebind = true;
			}

			if (p_alpha_pass || p_directional_add) {
				int desired_blend_mode;
				if (p_directional_add) {
					desired_blend_mode = RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_ADD;
				} else {
					desired_blend_mode = material->shader->spatial.blend_mode;
				}

				if (desired_blend_mode != current_blend_mode) {
					switch (desired_blend_mode) {
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_MIX: {
							glBlendEquation(GL_FUNC_ADD);
							if (storage->frame.current_rt && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
								glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
							} else {
								glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
							}

						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_ADD: {
							glBlendEquation(GL_FUNC_ADD);
							glBlendFunc(p_alpha_pass ? GL_SRC_ALPHA : GL_ONE, GL_ONE);

						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_SUB: {
							glBlendEquation(GL_FUNC_REVERSE_SUBTRACT);
							glBlendFunc(GL_SRC_ALPHA, GL_ONE);
						} break;
						case RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_MUL: {
							glBlendEquation(GL_FUNC_ADD);
							if (storage->frame.current_rt && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
								glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_DST_ALPHA, GL_ZERO);
							} else {
								glBlendFuncSeparate(GL_DST_COLOR, GL_ZERO, GL_ZERO, GL_ONE);
							}

						} break;
					}

					current_blend_mode = desired_blend_mode;
				}
			}
		}

		TessFeedbackRecord *consume_tf_std = _find_active_tess_feedback(e->instance, e->geometry, (uintptr_t)material, storage->frame.count);

		bool use_opaque_prepass = e->sort_key & RenderList::SORT_KEY_OPAQUE_PRE_PASS;

		if (use_opaque_prepass != prev_opaque_prepass) {
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_OPAQUE_PREPASS, use_opaque_prepass);
			rebind = true;
		}

		bool use_instancing = (consume_tf_std == nullptr) && (e->instance->base_type == VS::INSTANCE_MULTIMESH || e->instance->base_type == VS::INSTANCE_PARTICLES);

		if (use_instancing != prev_use_instancing) {
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_INSTANCING, use_instancing);
			rebind = true;
		}

		if (consume_tf_std != nullptr) {
			skeleton = nullptr;
		}

		if (prev_skeleton != skeleton) {
			if ((prev_skeleton == nullptr) != (skeleton == nullptr)) {
				state.scene_shader.set_conditional(SceneShaderGLES3::USE_SKELETON, skeleton != nullptr);
				rebind = true;
			}

			if (skeleton) {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 1);
				glBindTexture(GL_TEXTURE_2D, skeleton->texture);
			}
		}

		state.scene_shader.set_conditional(SceneShaderGLES3::USE_PHYSICAL_LIGHT_ATTENUATION, storage->config.use_physical_light_attenuation);

		bool octahedral_compression = (consume_tf_std == nullptr) && e->instance->base_type != VS::INSTANCE_IMMEDIATE &&
				((RasterizerStorageGLES3::Surface *)e->geometry)->format & VisualServer::ArrayFormat::ARRAY_FLAG_USE_OCTAHEDRAL_COMPRESSION &&
				!(((RasterizerStorageGLES3::Surface *)e->geometry)->blend_shapes.size() && e->instance->blend_values.size());
		if (octahedral_compression != prev_octahedral_compression) {
			state.scene_shader.set_conditional(SceneShaderGLES3::ENABLE_OCTAHEDRAL_COMPRESSION, octahedral_compression);
			rebind = true;
		}

		if (material != prev_material || rebind) {
			storage->info.render.material_switch_count++;

			rebind = _setup_material(material, use_opaque_prepass, p_alpha_pass);

			if (rebind) {
				storage->info.render.shader_rebind_count++;
			}
		}
		if (!ShaderGLES3::get_active()) {
			prev_material = nullptr;
			prev_shading = shading;
			prev_skeleton = skeleton;
			prev_use_instancing = use_instancing;
			prev_octahedral_compression = octahedral_compression;
			prev_opaque_prepass = use_opaque_prepass;
			first = true;
			continue;
		}

		if (rebind) {
			bool rts_bound = rts_active_for_scene && rts_result.valid;
			state.scene_shader.set_uniform(SceneShaderGLES3::USE_RT_SHADOWS, rts_bound);
			if (rts_bound) {
				state.scene_shader.set_uniform(SceneShaderGLES3::RTS_TILE_PARAMS, 1.0f / (float)MAX(rts_result.tiles_x, 1), 1.0f / (float)MAX(rts_result.tiles_y, 1), 0.5f / (float)MAX(rts_result.trace_w, 1), 0.5f / (float)MAX(rts_result.trace_h, 1));
				state.scene_shader.set_uniform(SceneShaderGLES3::RTS_TRACE_RES, Vector2((float)rts_result.trace_w, (float)rts_result.trace_h));
			}
		}

		if (!(e->sort_key & SORT_KEY_UNSHADED_FLAG) && !p_directional_add && !p_shadow) {
			_setup_light(e, p_view_transform);
		}

		if (consume_tf_std != nullptr) {
			consume_tf_std->bind_main_vao();
			storage->info.render.surface_switch_count++;
		} else if (e->owner != prev_owner || prev_base_type != e->instance->base_type || prev_geometry != e->geometry) {
			_setup_geometry(e, p_view_transform);
			storage->info.render.surface_switch_count++;
		}

		_set_cull(e->sort_key & RenderList::SORT_KEY_MIRROR_FLAG, e->sort_key & RenderList::SORT_KEY_CULL_DISABLED_FLAG, p_reverse_cull);

		state.scene_shader.set_uniform(SceneShaderGLES3::WORLD_TRANSFORM, e->instance->transform);

		if (blob_shadows) {
			const int32_t max_casters = 128;
			const int32_t blob_data_units = max_casters * 4;
			float blob_data_casters[blob_data_units] = {};
			float blob_data_lights[blob_data_units] = {};

			const int32_t capsule_data_units = blob_data_units * 2;
			float capsule_data_casters[capsule_data_units] = {};
			float capsule_data_lights[blob_data_units] = {};

			uint32_t num_sphere_casters = VSG::scene->blob_shadows_fill_background_uniforms(*instance_aabb, blob_data_casters, blob_data_lights, max_casters);
			uint32_t num_capsule_casters = VSG::scene->capsule_shadows_fill_background_uniforms(*instance_aabb, capsule_data_casters, capsule_data_lights, max_casters);

			if (num_sphere_casters || num_capsule_casters) {
				glUniform2i(state.scene_shader.get_uniform_location(SceneShaderGLES3::SPHERE_CAPSULE_NUM_CASTERS), num_sphere_casters, num_capsule_casters);
				float gamma = VSG::scene->blob_shadows_get_gamma() * 2.2f;
				glUniform2f(state.scene_shader.get_uniform_location(SceneShaderGLES3::BLOB_RANGE_AND_GAMMA), VSG::scene->blob_shadows_get_range(), gamma);

				if (num_sphere_casters) {
					glUniform4fv(state.scene_shader.get_uniform_location(SceneShaderGLES3::SPHERE_DATA_CASTERS), num_sphere_casters, (const GLfloat *)blob_data_casters);
					glUniform4fv(state.scene_shader.get_uniform_location(SceneShaderGLES3::SPHERE_DATA_LIGHTS), num_sphere_casters, (const GLfloat *)blob_data_lights);
				}

				if (num_capsule_casters) {
					glUniform4fv(state.scene_shader.get_uniform_location(SceneShaderGLES3::CAPSULE_DATA_CASTERS), num_capsule_casters * 2, (const GLfloat *)capsule_data_casters);
					glUniform4fv(state.scene_shader.get_uniform_location(SceneShaderGLES3::CAPSULE_DATA_LIGHTS), num_capsule_casters, (const GLfloat *)capsule_data_lights);
				}

			} else {
				glUniform2i(state.scene_shader.get_uniform_location(SceneShaderGLES3::SPHERE_CAPSULE_NUM_CASTERS), 0, 0);
			}
		}

		if (consume_tf_std != nullptr) {
			GLsizei vcount = consume_tf_std->resolve_vertex_count();
			if (vcount > 0) {
				glDrawArrays(consume_tf_std->tf_prim, 0, vcount);
				storage->info.render.vertices_count += vcount;
			}
			prev_geometry = nullptr;
			prev_owner = nullptr;
			prev_base_type = VS::INSTANCE_MAX;
		} else {
			_render_geometry(e);
			prev_base_type = e->instance->base_type;
			prev_geometry = e->geometry;
			prev_owner = e->owner;
		}

		prev_material = material;
		prev_shading = shading;
		prev_skeleton = skeleton;
		prev_use_instancing = use_instancing;
		prev_octahedral_compression = octahedral_compression;
		prev_opaque_prepass = use_opaque_prepass;
		first = false;
	}

	glBindVertexArray(0);

	state.scene_shader.set_conditional(SceneShaderGLES3::ENABLE_OCTAHEDRAL_COMPRESSION, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_INSTANCING, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_SKELETON, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_RADIANCE_MAP, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_FORWARD_LIGHTING, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHT_DIRECTIONAL, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_DIRECTIONAL_SHADOW, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM4, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM3, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM2, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_USE_PSSM_BLEND, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADELESS, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_LOW, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_MODE_PCF_HIGH, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::SHADOW_USE_DITHERING, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_GI_PROBES, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_LAYERED, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_CAPTURE, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_CONTACT_SHADOWS, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_VERTEX_LIGHTING, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_OPAQUE_PREPASS, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_BLOB_SHADOWS, false);
}

void RasterizerSceneGLES3::_add_geometry(RasterizerStorageGLES3::Geometry *p_geometry, InstanceBase *p_instance, RasterizerStorageGLES3::GeometryOwner *p_owner, int p_material, bool p_depth_pass, bool p_shadow_pass) {
	RasterizerStorageGLES3::Material *m = nullptr;
	RID m_src = p_instance->material_override.is_valid() ? p_instance->material_override : (p_material >= 0 ? p_instance->materials[p_material] : p_geometry->material);

	if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_OVERDRAW) {
		m_src = default_overdraw_material;
	}

	/*
#ifdef DEBUG_ENABLED
	if (current_debug==VS::SCENARIO_DEBUG_OVERDRAW) {
		m_src=overdraw_material;
	}

#endif
*/

	if (m_src.is_valid()) {
		m = storage->material_owner.getornull(m_src);

		if (!m->shader || !m->shader->valid) {
			m = nullptr;
		}
	}

	if (!m) {
		m = storage->material_owner.getptr(default_material);
	}

	ERR_FAIL_COND(!m);

	_add_geometry_with_material(p_geometry, p_instance, p_owner, m, p_depth_pass, p_shadow_pass);

	while (m->next_pass.is_valid()) {
		m = storage->material_owner.getornull(m->next_pass);
		if (!m || !m->shader || !m->shader->valid) {
			break;
		}
		_add_geometry_with_material(p_geometry, p_instance, p_owner, m, p_depth_pass, p_shadow_pass);
	}

	// Repeat the "nested chain" logic also for the overlay
	if (p_instance->material_overlay.is_valid()) {
		m = storage->material_owner.getornull(p_instance->material_overlay);

		if (!m || !m->shader || !m->shader->valid) {
			return;
		}

		_add_geometry_with_material(p_geometry, p_instance, p_owner, m, p_depth_pass, p_shadow_pass);

		while (m->next_pass.is_valid()) {
			m = storage->material_owner.getornull(m->next_pass);

			if (!m || !m->shader || !m->shader->valid) {
				break;
			}

			_add_geometry_with_material(p_geometry, p_instance, p_owner, m, p_depth_pass, p_shadow_pass);
		}
	}
}

void RasterizerSceneGLES3::_add_geometry_with_material(RasterizerStorageGLES3::Geometry *p_geometry, InstanceBase *p_instance, RasterizerStorageGLES3::GeometryOwner *p_owner, RasterizerStorageGLES3::Material *p_material, bool p_depth_pass, bool p_shadow_pass) {
	bool has_base_alpha = (p_material->shader->spatial.uses_alpha && !p_material->shader->spatial.uses_alpha_scissor) ||
	                      p_material->shader->spatial.uses_screen_texture ||
	                      p_material->shader->spatial.uses_depth_texture ||
	                      p_material->shader->spatial.uses_custom_texture ||
	                      p_material->shader->spatial.uses_sln_texture;

	bool has_blend_alpha = p_material->shader->spatial.blend_mode != RasterizerStorageGLES3::Shader::Spatial::BLEND_MODE_MIX;
	bool has_alpha = has_base_alpha || has_blend_alpha;

	bool mirror = p_instance->mirror;
	bool no_cull = false;

	if (p_material->shader->spatial.cull_mode == RasterizerStorageGLES3::Shader::Spatial::CULL_MODE_DISABLED) {
		no_cull = true;
		mirror = false;
	} else if (p_material->shader->spatial.cull_mode == RasterizerStorageGLES3::Shader::Spatial::CULL_MODE_FRONT) {
		mirror = !mirror;
	}

	if (p_material->shader->spatial.uses_sss) {
		state.used_sss = true;
	}

	if (p_material->shader->spatial.uses_custom_pass) {
		state.used_custom_pass = true;
	}
	if (p_material->shader->spatial.uses_custom_texture) {
		state.used_custom_texture = true;
		state.used_custom_pass = true; // Still forces MRT allocation if needed
	}
	if (p_material->shader->spatial.uses_sln_texture) {
		state.used_sln_texture = true;
	}

	if (p_material->shader->spatial.uses_screen_texture) {
		state.used_screen_texture = true;
	}

	if (p_material->shader->spatial.uses_depth_texture) {
		state.used_depth_texture = true;
	}

	if (p_depth_pass) {
		if (has_blend_alpha || p_material->shader->spatial.uses_depth_texture || ((has_base_alpha || p_instance->cast_shadows == VS::SHADOW_CASTING_SETTING_OFF) && p_material->shader->spatial.depth_draw_mode != RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALPHA_PREPASS) || p_material->shader->spatial.depth_draw_mode == RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_NEVER || p_material->shader->spatial.no_depth_test) {
			return; //bye
		}
		if (!p_shadow_pass && !p_material->shader->shader->is_custom_code_ready_for_render(p_material->shader->custom_code_id)) {
			// The shader is not guaranteed to be able to render (i.e., a not yet ready async hidden one);
			// skip depth rendering because otherwise we risk masking out pixels that won't get written to at the actual render pass
			return;
		}

		if (!p_material->shader->spatial.uses_alpha_scissor && !p_material->shader->spatial.writes_modelview_or_projection && !p_material->shader->spatial.uses_vertex && !p_material->shader->spatial.uses_discard && p_material->shader->spatial.depth_draw_mode != RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALPHA_PREPASS) {
			//shader does not use discard and does not write a vertex position, use generic material
			if (p_instance->cast_shadows == VS::SHADOW_CASTING_SETTING_DOUBLE_SIDED) {
				p_material = storage->material_owner.getptr(!p_shadow_pass && p_material->shader->spatial.uses_world_coordinates ? default_worldcoord_material_twosided : default_material_twosided);
				no_cull = true;
				mirror = false;
			} else {
				p_material = storage->material_owner.getptr(!p_shadow_pass && p_material->shader->spatial.uses_world_coordinates ? default_worldcoord_material : default_material);
			}
		}

		has_alpha = false;
	}

	RenderList::Element *e = (has_alpha || p_material->shader->spatial.no_depth_test) ? render_list.add_alpha_element() : render_list.add_element();

	if (!e) {
		return;
	}

	e->geometry = p_geometry;
	e->material = p_material;
	e->instance = p_instance;
	e->owner = p_owner;
	e->sort_key = 0;

	if (e->geometry->last_pass != render_pass) {
		e->geometry->last_pass = render_pass;
		e->geometry->index = current_geometry_index++;
	}

	// We sort only by the first directional light. The rest of directional lights will be drawn in additive passes that are skipped if disabled.
	if (first_directional_light.is_valid() && light_instance_owner.owns(first_directional_light)) {
		RasterizerStorageGLES3::Light *directional = light_instance_owner.getptr(first_directional_light)->light_ptr;
		if ((e->instance->layer_mask & directional->cull_mask) == 0 || (e->instance->baked_light && directional->bake_mode == VS::LightBakeMode::LIGHT_BAKE_ALL)) {
			e->sort_key |= SORT_KEY_NO_DIRECTIONAL_FLAG;
		}
	}

	e->sort_key |= uint64_t(e->geometry->index) << RenderList::SORT_KEY_GEOMETRY_INDEX_SHIFT;
	e->sort_key |= uint64_t(e->instance->base_type) << RenderList::SORT_KEY_GEOMETRY_TYPE_SHIFT;

	if (e->material->last_pass != render_pass) {
		e->material->last_pass = render_pass;
		e->material->index = current_material_index++;
	}

	e->sort_key |= uint64_t(e->material->index) << RenderList::SORT_KEY_MATERIAL_INDEX_SHIFT;
	e->sort_key |= uint64_t(e->instance->depth_layer) << RenderList::SORT_KEY_OPAQUE_DEPTH_LAYER_SHIFT;

	if (!p_depth_pass) {
		if (e->instance->gi_probe_instances.size()) {
			e->sort_key |= SORT_KEY_GI_PROBES_FLAG;
		}

		if (e->instance->lightmap.is_valid()) {
			e->sort_key |= SORT_KEY_LIGHTMAP_FLAG;
			if (e->instance->lightmap_slice != -1) {
				e->sort_key |= SORT_KEY_LIGHTMAP_LAYERED_FLAG;
			}
		}

		if (!e->instance->lightmap_capture_data.empty()) {
			e->sort_key |= SORT_KEY_LIGHTMAP_CAPTURE_FLAG;
		}

		e->sort_key |= (uint64_t(p_material->render_priority) + 128) << RenderList::SORT_KEY_PRIORITY_SHIFT;
	}

	/*
	if (e->geometry->type==RasterizerStorageGLES3::Geometry::GEOMETRY_MULTISURFACE)
		e->sort_flags|=RenderList::SORT_FLAG_INSTANCING;
	*/

	if (mirror) {
		e->sort_key |= RenderList::SORT_KEY_MIRROR_FLAG;
	}

	if (no_cull) {
		e->sort_key |= RenderList::SORT_KEY_CULL_DISABLED_FLAG;
	}

	//e->light_type=0xFF; // no lights!

	if (p_depth_pass || p_material->shader->spatial.unshaded || state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_UNSHADED) {
		e->sort_key |= SORT_KEY_UNSHADED_FLAG;
	}

	if (p_depth_pass && p_material->shader->spatial.depth_draw_mode == RasterizerStorageGLES3::Shader::Spatial::DEPTH_DRAW_ALPHA_PREPASS) {
		e->sort_key |= RenderList::SORT_KEY_OPAQUE_PRE_PASS;
	}

	if (!p_depth_pass && (p_material->shader->spatial.uses_vertex_lighting || storage->config.force_vertex_shading)) {
		e->sort_key |= SORT_KEY_VERTEX_LIT_FLAG;
	}

	if (p_material->shader->spatial.uses_time) {
		VisualServerRaster::redraw_request(false);
	}
}

void RasterizerSceneGLES3::_draw_sky(RasterizerStorageGLES3::Sky *p_sky, const CameraMatrix &p_projection, const Transform &p_transform, bool p_vflip, float p_custom_fov, float p_energy, const Basis &p_sky_orientation) {
	ERR_FAIL_COND(!p_sky);

	RasterizerStorageGLES3::Texture *tex = storage->texture_owner.getornull(p_sky->panorama);

	ERR_FAIL_COND(!tex);
	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);

	tex = tex->get_ptr(); //resolve for proxies

	glBindTexture(tex->target, tex->tex_id);

	if (storage->config.srgb_decode_supported && tex->srgb && !tex->using_srgb) {
		glTexParameteri(tex->target, _TEXTURE_SRGB_DECODE_EXT, _DECODE_EXT);
		tex->using_srgb = true;
#ifdef TOOLS_ENABLED
		if (!(tex->flags & VS::TEXTURE_FLAG_CONVERT_TO_LINEAR)) {
			tex->flags |= VS::TEXTURE_FLAG_CONVERT_TO_LINEAR;
			//notify that texture must be set to linear beforehand, so it works in other platforms when exported
		}
#endif
	}

	glDepthMask(GL_TRUE);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glDepthFunc(GL_LEQUAL);
	glColorMask(1, 1, 1, 1);

	// Camera
	CameraMatrix camera;

	if (p_custom_fov) {
		float near_plane = p_projection.get_z_near();
		float far_plane = p_projection.get_z_far();
		float aspect = p_projection.get_aspect();

		camera.set_perspective(p_custom_fov, aspect, near_plane, far_plane);

	} else {
		camera = p_projection;
	}

	float flip_sign = p_vflip ? -1 : 1;

	/*
		If matrix[2][0] or matrix[2][1] we're dealing with an asymmetrical projection matrix. This is the case for stereoscopic rendering (i.e. VR).
		To ensure the image rendered is perspective correct we need to move some logic into the shader. For this the USE_ASYM_PANO option is introduced.
		It also means the uv coordinates are ignored in this mode and we don't need our loop.
	*/
	bool asymmetrical = ((camera.matrix[2][0] != 0.0) || (camera.matrix[2][1] != 0.0));

	Vector3 vertices[8] = {
		Vector3(-1, -1 * flip_sign, 1),
		Vector3(0, 1, 0),
		Vector3(1, -1 * flip_sign, 1),
		Vector3(1, 1, 0),
		Vector3(1, 1 * flip_sign, 1),
		Vector3(1, 0, 0),
		Vector3(-1, 1 * flip_sign, 1),
		Vector3(0, 0, 0)
	};

	if (!asymmetrical) {
		Vector2 vp_he = camera.get_viewport_half_extents();
		float zn;
		zn = p_projection.get_z_near();

		for (int i = 0; i < 4; i++) {
			Vector3 uv = vertices[i * 2 + 1];
			uv.x = (uv.x * 2.0 - 1.0) * vp_he.x;
			uv.y = -(uv.y * 2.0 - 1.0) * vp_he.y;
			uv.z = -zn;
			vertices[i * 2 + 1] = p_transform.basis.xform(uv).normalized();
			vertices[i * 2 + 1].z = -vertices[i * 2 + 1].z;
		}
	}

	glBindBuffer(GL_ARRAY_BUFFER, state.sky_verts);
	glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * 8, vertices, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0); //unbind

	glBindVertexArray(state.sky_array);

	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_ASYM_PANO, asymmetrical);
	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_PANORAMA, !asymmetrical);
	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_MULTIPLIER, true);
	storage->shaders.copy.bind();

	storage->shaders.copy.set_uniform(CopyShaderGLES3::MULTIPLIER, p_energy);

	// don't know why but I always have problems setting a uniform mat3, so we're using a transform
	storage->shaders.copy.set_uniform(CopyShaderGLES3::SKY_TRANSFORM, Transform(p_sky_orientation, Vector3(0.0, 0.0, 0.0)).affine_inverse());

	if (asymmetrical) {
		// pack the bits we need from our projection matrix
		storage->shaders.copy.set_uniform(CopyShaderGLES3::ASYM_PROJ, camera.matrix[2][0], camera.matrix[0][0], camera.matrix[2][1], camera.matrix[1][1]);
		///@TODO I couldn't get mat3 + p_transform.basis to work, that would be better here.
		storage->shaders.copy.set_uniform(CopyShaderGLES3::PANO_TRANSFORM, p_transform);
	}

	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

	glBindVertexArray(0);
	glColorMask(1, 1, 1, 1);

	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_ASYM_PANO, false);
	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_MULTIPLIER, false);
	storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_PANORAMA, false);
}

void RasterizerSceneGLES3::_setup_environment(Environment *env, const CameraMatrix &p_cam_projection, const Transform &p_cam_transform, const int p_eye, bool p_no_fog) {
	Transform sky_orientation;

	//store camera into ubo
	store_camera(p_cam_projection, state.ubo_data.projection_matrix);
	store_camera(p_cam_projection.inverse(), state.ubo_data.inv_projection_matrix);
	store_transform(p_cam_transform, state.ubo_data.camera_matrix);
	store_transform(p_cam_transform.affine_inverse(), state.ubo_data.camera_inverse_matrix);

	//time global variables
	state.ubo_data.time = storage->frame.time[0];

	// eye we are rendering
	state.ubo_data.view_index = p_eye == 2 ? 1 : 0;

	state.ubo_data.z_far = p_cam_projection.get_z_far();
	//bg and ambient
	if (env) {
		state.ubo_data.bg_energy = env->bg_energy;
		state.ubo_data.ambient_energy = env->ambient_energy;
		Color linear_ambient_color = env->ambient_color.to_linear();
		state.ubo_data.ambient_light_color[0] = linear_ambient_color.r;
		state.ubo_data.ambient_light_color[1] = linear_ambient_color.g;
		state.ubo_data.ambient_light_color[2] = linear_ambient_color.b;
		state.ubo_data.ambient_light_color[3] = linear_ambient_color.a;

		Color bg_color;

		switch (env->bg_mode) {
			case VS::ENV_BG_CLEAR_COLOR: {
				bg_color = storage->frame.clear_request_color.to_linear();
			} break;
			case VS::ENV_BG_COLOR: {
				bg_color = env->bg_color.to_linear();
			} break;
			default: {
				bg_color = Color(0, 0, 0, 1);
			} break;
		}

		state.ubo_data.bg_color[0] = bg_color.r;
		state.ubo_data.bg_color[1] = bg_color.g;
		state.ubo_data.bg_color[2] = bg_color.b;
		state.ubo_data.bg_color[3] = bg_color.a;

		//use the inverse of our sky_orientation, we may need to skip this if we're using a reflection probe?
		sky_orientation = Transform(env->sky_orientation, Vector3(0.0, 0.0, 0.0)).affine_inverse();

		state.env_radiance_data.ambient_contribution = env->ambient_sky_contribution;
		state.ubo_data.ambient_occlusion_affect_light = env->ssao_light_affect;
		state.ubo_data.ambient_occlusion_affect_ssao = env->ssao_ao_channel_affect;

		//fog

		Color linear_fog = env->fog_color.to_linear();
		state.ubo_data.fog_color_enabled[0] = linear_fog.r;
		state.ubo_data.fog_color_enabled[1] = linear_fog.g;
		state.ubo_data.fog_color_enabled[2] = linear_fog.b;
		state.ubo_data.fog_color_enabled[3] = (!p_no_fog && env->fog_enabled) ? 1.0 : 0.0;
		state.ubo_data.fog_density = linear_fog.a;

		Color linear_sun = env->fog_sun_color.to_linear();
		state.ubo_data.fog_sun_color_amount[0] = linear_sun.r;
		state.ubo_data.fog_sun_color_amount[1] = linear_sun.g;
		state.ubo_data.fog_sun_color_amount[2] = linear_sun.b;
		state.ubo_data.fog_sun_color_amount[3] = env->fog_sun_amount;
		state.ubo_data.fog_depth_enabled = env->fog_depth_enabled;
		state.ubo_data.fog_depth_begin = env->fog_depth_begin;
		state.ubo_data.fog_depth_end = env->fog_depth_end;
		state.ubo_data.fog_depth_curve = env->fog_depth_curve;
		state.ubo_data.fog_transmit_enabled = env->fog_transmit_enabled;
		state.ubo_data.fog_transmit_curve = env->fog_transmit_curve;
		state.ubo_data.fog_height_enabled = env->fog_height_enabled;
		state.ubo_data.fog_height_min = env->fog_height_min;
		state.ubo_data.fog_height_max = env->fog_height_max;
		state.ubo_data.fog_height_curve = env->fog_height_curve;

	} else {
		state.ubo_data.bg_energy = 1.0;
		state.ubo_data.ambient_energy = 1.0;
		//use from clear color instead, since there is no ambient
		Color linear_ambient_color = storage->frame.clear_request_color.to_linear();
		state.ubo_data.ambient_light_color[0] = linear_ambient_color.r;
		state.ubo_data.ambient_light_color[1] = linear_ambient_color.g;
		state.ubo_data.ambient_light_color[2] = linear_ambient_color.b;
		state.ubo_data.ambient_light_color[3] = linear_ambient_color.a;

		state.ubo_data.bg_color[0] = linear_ambient_color.r;
		state.ubo_data.bg_color[1] = linear_ambient_color.g;
		state.ubo_data.bg_color[2] = linear_ambient_color.b;
		state.ubo_data.bg_color[3] = linear_ambient_color.a;

		state.env_radiance_data.ambient_contribution = 0;
		state.ubo_data.ambient_occlusion_affect_light = 0;

		state.ubo_data.fog_color_enabled[3] = 0.0;
	}

	{
		//directional shadow

		state.ubo_data.shadow_directional_pixel_size[0] = 1.0 / directional_shadow.size;
		state.ubo_data.shadow_directional_pixel_size[1] = 1.0 / directional_shadow.size;

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 5);
		_configure_shadow_depth_texture(directional_shadow.depth, GL_LESS);
	}

	glBindBuffer(GL_UNIFORM_BUFFER, state.scene_ubo);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(State::SceneDataUBO), &state.ubo_data, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	//fill up environment

	store_transform(sky_orientation * p_cam_transform, state.env_radiance_data.transform);

	glBindBuffer(GL_UNIFORM_BUFFER, state.env_radiance_ubo);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(State::EnvironmentRadianceUBO), &state.env_radiance_data, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);
}

void RasterizerSceneGLES3::_setup_directional_light(int p_index, const Transform &p_camera_inverse_transform, bool p_use_shadows) {
	LightInstance *li = directional_lights[p_index];

	LightDataUBO ubo_data; //used for filling

	float sign = li->light_ptr->negative ? -1 : 1;

	Color linear_col = li->light_ptr->color.to_linear();
	//compensate normalized diffuse range by multiplying by PI
	ubo_data.light_color_energy[0] = linear_col.r * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
	ubo_data.light_color_energy[1] = linear_col.g * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
	ubo_data.light_color_energy[2] = linear_col.b * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
	ubo_data.light_color_energy[3] = 0;

	//omni, keep at 0
	ubo_data.light_pos_inv_radius[0] = 0.0;
	ubo_data.light_pos_inv_radius[1] = 0.0;
	ubo_data.light_pos_inv_radius[2] = 0.0;
	ubo_data.light_pos_inv_radius[3] = 0.0;

	Vector3 direction = p_camera_inverse_transform.basis.xform(li->transform.basis.xform(Vector3(0, 0, -1))).normalized();
	ubo_data.light_direction_attenuation[0] = direction.x;
	ubo_data.light_direction_attenuation[1] = direction.y;
	ubo_data.light_direction_attenuation[2] = direction.z;
	ubo_data.light_direction_attenuation[3] = 1.0;

	ubo_data.light_params[0] = 0;
	ubo_data.light_params[1] = 0;
	ubo_data.light_params[2] = li->light_ptr->param[VS::LIGHT_PARAM_SPECULAR];
	ubo_data.light_params[3] = 0;

	Color shadow_color = li->light_ptr->shadow_color.to_linear();
	ubo_data.light_shadow_color_contact[0] = shadow_color.r;
	ubo_data.light_shadow_color_contact[1] = shadow_color.g;
	ubo_data.light_shadow_color_contact[2] = shadow_color.b;
	ubo_data.light_shadow_color_contact[3] = li->light_ptr->param[VS::LIGHT_PARAM_CONTACT_SHADOW_SIZE];

	if (p_use_shadows && li->light_ptr->shadow) {
		int shadow_count = 0;

		switch (li->light_ptr->directional_shadow_mode) {
			case VS::LIGHT_DIRECTIONAL_SHADOW_ORTHOGONAL: {
				shadow_count = 1;
			} break;
			case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_2_SPLITS: {
				shadow_count = 2;
			} break;
			case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_3_SPLITS: {
				shadow_count = 3;
			} break;
			case VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_4_SPLITS: {
				shadow_count = 4;
			} break;
		}

		for (int j = 0; j < shadow_count; j++) {
			uint32_t x = li->directional_rect.position.x;
			uint32_t y = li->directional_rect.position.y;
			uint32_t width = li->directional_rect.size.x;
			uint32_t height = li->directional_rect.size.y;

			if (li->light_ptr->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_3_SPLITS || li->light_ptr->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_4_SPLITS) {
				width /= 2;
				height /= 2;

				if (j == 1) {
					x += width;
				} else if (j == 2) {
					y += height;
				} else if (j == 3) {
					x += width;
					y += height;
				}

			} else if (li->light_ptr->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_2_SPLITS) {
				height /= 2;

				if (j != 0) {
					y += height;
				}
			}

			// Store the fade distance factor relative to the last split's end.
			ubo_data.shadow_split_offsets[j] = li->shadow_transform[j].split;

			Transform modelview = (p_camera_inverse_transform * li->shadow_transform[j].transform).affine_inverse();

			CameraMatrix bias;
			bias.set_light_bias();
			CameraMatrix rectm;
			Rect2 atlas_rect = Rect2(float(x) / directional_shadow.size, float(y) / directional_shadow.size, float(width) / directional_shadow.size, float(height) / directional_shadow.size);
			rectm.set_light_atlas_rect(atlas_rect);

			CameraMatrix shadow_mtx = rectm * bias * li->shadow_transform[j].camera * modelview;

			store_camera(shadow_mtx, &ubo_data.shadow.matrix[16 * j]);

			ubo_data.light_clamp[0] = atlas_rect.position.x;
			ubo_data.light_clamp[1] = atlas_rect.position.y;
			ubo_data.light_clamp[2] = atlas_rect.size.x;
			ubo_data.light_clamp[3] = atlas_rect.size.y;
		}


		const float fade_start = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_FADE_START];
		// Using 1.0 would break `smoothstep()` in the shader.
		ubo_data.fade_from = -ubo_data.shadow_split_offsets[shadow_count - 1] * MIN(fade_start, 0.999);

		// To prevent the need for a fade to, store the fade to in the final split offset.
		// It will either be the same as before, or the maximum split offset.
		ubo_data.shadow_split_offsets[3] = ubo_data.shadow_split_offsets[shadow_count - 1];
	}

	if (rts_active_for_scene) {
		rts_has_dir_light = li->light_ptr->shadow;
		state.scene_shader.set_conditional(SceneShaderGLES3::LIGHT_DIRECTIONAL_SHADOW, rts_has_dir_light);
		if (rts_has_dir_light) {
			float max_d = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_MAX_DISTANCE];
			if (max_d <= 0.0f) {
				max_d = 120.0f;
			}
			const float fade_start = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_FADE_START];
			ubo_data.shadow_split_offsets[3] = max_d;
			ubo_data.fade_from = max_d * MIN(fade_start, 0.999f);

			Color sc = li->light_ptr->shadow_color.to_linear();
			ubo_data.light_shadow_color_contact[0] = sc.r;
			ubo_data.light_shadow_color_contact[1] = sc.g;
			ubo_data.light_shadow_color_contact[2] = sc.b;

			Transform lxf = li->transform;
			lxf.orthonormalize();
			rts_dir_light = GL43RTShadows::LightSpec();
			rts_dir_light.type = GL43RTShadows::LightSpec::LIGHT_DIRECTIONAL;
			rts_dir_light.dir = lxf.basis.get_axis(Vector3::AXIS_Z).normalized();
			rts_dir_light.light_size = li->light_ptr->param[VS::LIGHT_PARAM_SIZE];
			rts_dir_light.shadow_blur = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
			rts_dir_light.max_distance = max_d;
			rts_dir_light.shadow_cull_mask = li->light_ptr->shadow_cull_mask;

			if (rts_result.valid && p_index != rts_traced_dir_index) {
				_run_rts_pass_and_bind(true);
				rts_traced_dir_index = p_index;
			}
		}
	}

	ubo_data.shadow_blur = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
	ubo_data.shadow_dither_mode = float(shadow_dither_mode);
	ubo_data.shadow_temporal_offset = shadow_temporal_dither ? Math::fmod(storage->frame.count * 0.618033988749895, 1.0) : 0.0;

	int dir_proj_layer = -1;
	if (li->light_ptr->projector.is_valid()) {
		dir_proj_layer = _get_projector_layer(li->light_ptr->projector);
	}
	float dir_energy = li->light_ptr->param[VS::LIGHT_PARAM_ENERGY];
	ubo_data.dir_projector_color[0] = li->light_ptr->projector_color.r * dir_energy;
	ubo_data.dir_projector_color[1] = li->light_ptr->projector_color.g * dir_energy;
	ubo_data.dir_projector_color[2] = li->light_ptr->projector_color.b * dir_energy;
	ubo_data.dir_projector_color[3] = li->light_ptr->projector_color.a;

	ubo_data.dir_projector_params1[0] = 0.0f;
	ubo_data.dir_projector_params1[1] = float(dir_proj_layer);
	ubo_data.dir_projector_params1[2] = li->light_ptr->projector_repeat ? 1.0f : 0.0f;
	ubo_data.dir_projector_params1[3] = li->light_ptr->projector_only ? 1.0f : 0.0f;

	ubo_data.dir_projector_params2[0] = li->light_ptr->projector_uv_scale.x;
	ubo_data.dir_projector_params2[1] = li->light_ptr->projector_uv_scale.y;
	ubo_data.dir_projector_params2[2] = li->light_ptr->projector_uv_offset.x;
	ubo_data.dir_projector_params2[3] = li->light_ptr->projector_uv_offset.y;

	ubo_data.dir_projector_params3[0] = li->light_ptr->projector_rotation;
	ubo_data.dir_projector_params3[1] = li->light_ptr->projector_lod;
	ubo_data.dir_projector_params3[2] = float(li->light_ptr->directional_projector_mode);
	int dir_proj_flags = 0;
	if (li->light_ptr->projector_use_as_shadow_blur_map) dir_proj_flags |= 1;
	if (li->light_ptr->projector_disable) dir_proj_flags |= 2;
	if (li->light_ptr->projector_invert_shadow_blur_map) dir_proj_flags |= 4;
	ubo_data.dir_projector_params3[3] = float(dir_proj_flags);

	Transform sun_modelview = p_camera_inverse_transform * li->transform;
	store_camera(sun_modelview.affine_inverse(), ubo_data.dir_projector_matrix);

	glBindBuffer(GL_UNIFORM_BUFFER, state.directional_ubo);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(LightDataUBO), &ubo_data, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	directional_light = li;

	glBindBufferBase(GL_UNIFORM_BUFFER, 3, state.directional_ubo);
}

void RasterizerSceneGLES3::_setup_lights(RID *p_light_cull_result, int p_light_cull_count, const Transform &p_camera_inverse_transform, const CameraMatrix &p_camera_projection, RID p_shadow_atlas) {
	state.omni_light_count = 0;
	state.spot_light_count = 0;
	state.directional_light_count = 0;

	directional_light = nullptr;
	first_directional_light = RID();

	ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_shadow_atlas);

	for (int i = 0; i < p_light_cull_count; i++) {
		ERR_BREAK(i >= render_list.max_lights);

		LightInstance *li = light_instance_owner.getptr(p_light_cull_result[i]);

		LightDataUBO ubo_data; //used for filling

		switch (li->light_ptr->type) {
			case VS::LIGHT_DIRECTIONAL: {
				if (state.directional_light_count == 0) {
					first_directional_light = p_light_cull_result[i];
				}

				if (state.directional_light_count < RenderList::MAX_DIRECTIONAL_LIGHTS) {
					directional_lights[state.directional_light_count++] = li;
				}

			} break;
			case VS::LIGHT_OMNI: {
				float sign = li->light_ptr->negative ? -1 : 1;

				Color linear_col = li->light_ptr->color.to_linear();
				ubo_data.light_color_energy[0] = linear_col.r * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[1] = linear_col.g * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[2] = linear_col.b * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[3] = 0;

				Vector3 pos = p_camera_inverse_transform.xform(li->transform.origin);

				//directional, keep at 0
				ubo_data.light_pos_inv_radius[0] = pos.x;
				ubo_data.light_pos_inv_radius[1] = pos.y;
				ubo_data.light_pos_inv_radius[2] = pos.z;
				ubo_data.light_pos_inv_radius[3] = 1.0 / MAX(0.001, li->light_ptr->param[VS::LIGHT_PARAM_RANGE]);

				ubo_data.light_direction_attenuation[0] = 0;
				ubo_data.light_direction_attenuation[1] = 0;
				ubo_data.light_direction_attenuation[2] = 0;
				ubo_data.light_direction_attenuation[3] = li->light_ptr->param[VS::LIGHT_PARAM_ATTENUATION];

				ubo_data.light_params[0] = 0;
				ubo_data.light_params[1] = 0;
				ubo_data.light_params[2] = li->light_ptr->param[VS::LIGHT_PARAM_SPECULAR];
				ubo_data.light_params[3] = 0;

				Color shadow_color = li->light_ptr->shadow_color.to_linear();
				ubo_data.light_shadow_color_contact[0] = shadow_color.r;
				ubo_data.light_shadow_color_contact[1] = shadow_color.g;
				ubo_data.light_shadow_color_contact[2] = shadow_color.b;
				ubo_data.light_shadow_color_contact[3] = li->light_ptr->param[VS::LIGHT_PARAM_CONTACT_SHADOW_SIZE];

				if (li->light_ptr->shadow && shadow_atlas && shadow_atlas->shadow_owners.has(li->self)) {
					// fill in the shadow information

					uint32_t key = shadow_atlas->shadow_owners[li->self];

					uint32_t quadrant = (key >> ShadowAtlas::QUADRANT_SHIFT) & 0x3;
					uint32_t shadow = key & ShadowAtlas::SHADOW_INDEX_MASK;

					ERR_CONTINUE(shadow >= (uint32_t)shadow_atlas->quadrants[quadrant].shadows.size());

					uint32_t atlas_size = shadow_atlas->size;
					uint32_t quadrant_size = atlas_size >> 1;

					uint32_t x = (quadrant & 1) * quadrant_size;
					uint32_t y = (quadrant >> 1) * quadrant_size;

					uint32_t shadow_size = (quadrant_size / shadow_atlas->quadrants[quadrant].subdivision);
					x += (shadow % shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;
					y += (shadow / shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;

					uint32_t width = shadow_size;
					uint32_t height = shadow_size;

					if (li->light_ptr->omni_shadow_detail == VS::LIGHT_OMNI_SHADOW_DETAIL_HORIZONTAL) {
						height /= 2;
					} else {
						width /= 2;
					}

					Transform proj = (p_camera_inverse_transform * li->transform).inverse();

					store_transform(proj, ubo_data.shadow.matrix1);

					ubo_data.light_params[3] = 1.0; //means it has shadow
					ubo_data.light_clamp[0] = float(x) / atlas_size;
					ubo_data.light_clamp[1] = float(y) / atlas_size;
					ubo_data.light_clamp[2] = float(width) / atlas_size;
					ubo_data.light_clamp[3] = float(height) / atlas_size;
				}

				ubo_data.shadow.shadow_extra_params[0] = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
				ubo_data.shadow.shadow_extra_params[1] = li->light_ptr->param[VS::LIGHT_PARAM_SQUARE_SHAPE];
				ubo_data.shadow.shadow_extra_params[2] = float(shadow_dither_mode);
				ubo_data.shadow.shadow_extra_params[3] = shadow_temporal_dither ? Math::fmod(storage->frame.count * 0.618033988749895, 1.0) : 0.0;
				Transform omni_modelview = p_camera_inverse_transform * li->transform;
				store_camera(omni_modelview.affine_inverse(), ubo_data.shadow.light_inverse_matrix);

				int omni_proj_layer = -1;
				if (li->light_ptr->projector.is_valid()) {
					omni_proj_layer = _get_projector_layer(li->light_ptr->projector);
				}

				float omni_energy = li->light_ptr->param[VS::LIGHT_PARAM_ENERGY];
				int omni_rts_slot = -1;
				if (rts_active_for_scene && li->light_ptr->shadow) {
					if ((int)rts_local_lights.size() < GL43RTShadows::get_singleton()->get_max_local_lights()) {
						omni_rts_slot = (int)rts_local_lights.size();
						GL43RTShadows::LightSpec spec;
						spec.type = GL43RTShadows::LightSpec::LIGHT_OMNI;
						spec.pos = li->transform.origin;
						spec.range = li->light_ptr->param[VS::LIGHT_PARAM_RANGE];
						spec.light_size = li->light_ptr->param[VS::LIGHT_PARAM_SIZE];
						spec.shadow_blur = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
						spec.shadow_cull_mask = li->light_ptr->shadow_cull_mask;
						spec.is_square = (int(Math::round(li->light_ptr->param[VS::LIGHT_PARAM_SQUARE_SHAPE])) & 1) != 0;
						rts_local_lights.push_back(spec);
						ubo_data.light_params[3] = 1.0f;
					} else {
						ubo_data.light_params[3] = 0.0f;
					}
				}

				ubo_data.shadow.light_projector_color[0] = li->light_ptr->projector_color.r * omni_energy;
				ubo_data.shadow.light_projector_color[1] = li->light_ptr->projector_color.g * omni_energy;
				ubo_data.shadow.light_projector_color[2] = li->light_ptr->projector_color.b * omni_energy;
				ubo_data.shadow.light_projector_color[3] = li->light_ptr->projector_color.a;
				ubo_data.shadow.light_projector_params[0] = float(omni_rts_slot);
				ubo_data.shadow.light_projector_params[1] = float(omni_proj_layer);
				int omni_proj_flags = 0;
				if (li->light_ptr->projector_use_as_shadow_blur_map) omni_proj_flags |= 1;
				if (li->light_ptr->projector_disable) omni_proj_flags |= 2;
				if (li->light_ptr->projector_invert_shadow_blur_map) omni_proj_flags |= 4;
				ubo_data.shadow.light_projector_params[2] = float(omni_proj_flags);
				ubo_data.shadow.light_projector_params[3] = 0.0f;

				ubo_data.shadow.light_projector_uv_xform[0] = li->light_ptr->projector_uv_scale.x;
				ubo_data.shadow.light_projector_uv_xform[1] = li->light_ptr->projector_uv_scale.y;
				ubo_data.shadow.light_projector_uv_xform[2] = li->light_ptr->projector_uv_offset.x;
				ubo_data.shadow.light_projector_uv_xform[3] = li->light_ptr->projector_uv_offset.y;

				ubo_data.shadow.light_projector_extra[0] = li->light_ptr->projector_rotation;
				ubo_data.shadow.light_projector_extra[1] = li->light_ptr->projector_lod;
				ubo_data.shadow.light_projector_extra[2] = li->light_ptr->projector_repeat ? 1.0f : 0.0f;
				ubo_data.shadow.light_projector_extra[3] = li->light_ptr->projector_only ? 1.0f : 0.0f;

				li->light_index = state.omni_light_count;
				memcpy(&state.omni_array_tmp[li->light_index * state.ubo_light_size], &ubo_data, state.ubo_light_size);
				state.omni_light_count++;

			} break;
			case VS::LIGHT_SPOT: {
				float sign = li->light_ptr->negative ? -1 : 1;

				Color linear_col = li->light_ptr->color.to_linear();
				ubo_data.light_color_energy[0] = linear_col.r * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[1] = linear_col.g * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[2] = linear_col.b * sign * li->light_ptr->param[VS::LIGHT_PARAM_ENERGY] * Math_PI;
				ubo_data.light_color_energy[3] = 0;

				Vector3 pos = p_camera_inverse_transform.xform(li->transform.origin);

				//directional, keep at 0
				ubo_data.light_pos_inv_radius[0] = pos.x;
				ubo_data.light_pos_inv_radius[1] = pos.y;
				ubo_data.light_pos_inv_radius[2] = pos.z;
				ubo_data.light_pos_inv_radius[3] = 1.0 / MAX(0.001, li->light_ptr->param[VS::LIGHT_PARAM_RANGE]);

				Vector3 direction = p_camera_inverse_transform.basis.xform(li->transform.basis.xform(Vector3(0, 0, -1))).normalized();
				ubo_data.light_direction_attenuation[0] = direction.x;
				ubo_data.light_direction_attenuation[1] = direction.y;
				ubo_data.light_direction_attenuation[2] = direction.z;
				ubo_data.light_direction_attenuation[3] = li->light_ptr->param[VS::LIGHT_PARAM_ATTENUATION];

				ubo_data.light_params[0] = li->light_ptr->param[VS::LIGHT_PARAM_SPOT_ATTENUATION];
				ubo_data.light_params[1] = Math::cos(Math::deg2rad(li->light_ptr->param[VS::LIGHT_PARAM_SPOT_ANGLE]));
				ubo_data.light_params[2] = li->light_ptr->param[VS::LIGHT_PARAM_SPECULAR];
				ubo_data.light_params[3] = 0;

				Color shadow_color = li->light_ptr->shadow_color.to_linear();
				ubo_data.light_shadow_color_contact[0] = shadow_color.r;
				ubo_data.light_shadow_color_contact[1] = shadow_color.g;
				ubo_data.light_shadow_color_contact[2] = shadow_color.b;
				ubo_data.light_shadow_color_contact[3] = li->light_ptr->param[VS::LIGHT_PARAM_CONTACT_SHADOW_SIZE];

				if (li->light_ptr->shadow && shadow_atlas && shadow_atlas->shadow_owners.has(li->self)) {
					// fill in the shadow information

					uint32_t key = shadow_atlas->shadow_owners[li->self];

					uint32_t quadrant = (key >> ShadowAtlas::QUADRANT_SHIFT) & 0x3;
					uint32_t shadow = key & ShadowAtlas::SHADOW_INDEX_MASK;

					ERR_CONTINUE(shadow >= (uint32_t)shadow_atlas->quadrants[quadrant].shadows.size());

					uint32_t atlas_size = shadow_atlas->size;
					uint32_t quadrant_size = atlas_size >> 1;

					uint32_t x = (quadrant & 1) * quadrant_size;
					uint32_t y = (quadrant >> 1) * quadrant_size;

					uint32_t shadow_size = (quadrant_size / shadow_atlas->quadrants[quadrant].subdivision);
					x += (shadow % shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;
					y += (shadow / shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;

					uint32_t width = shadow_size;
					uint32_t height = shadow_size;

					Rect2 rect(float(x) / atlas_size, float(y) / atlas_size, float(width) / atlas_size, float(height) / atlas_size);

					ubo_data.light_params[3] = 1.0; //means it has shadow
					ubo_data.light_clamp[0] = rect.position.x;
					ubo_data.light_clamp[1] = rect.position.y;
					ubo_data.light_clamp[2] = rect.size.x;
					ubo_data.light_clamp[3] = rect.size.y;

					Transform modelview = (p_camera_inverse_transform * li->transform).inverse();

					CameraMatrix bias;
					bias.set_light_bias();
					CameraMatrix rectm;
					rectm.set_light_atlas_rect(rect);

					CameraMatrix shadow_mtx = rectm * bias * li->shadow_transform[0].camera * modelview;

					store_camera(shadow_mtx, ubo_data.shadow.matrix1);
				}

				ubo_data.shadow.shadow_extra_params[0] = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
				ubo_data.shadow.shadow_extra_params[1] = li->light_ptr->param[VS::LIGHT_PARAM_SQUARE_SHAPE];
				ubo_data.shadow.shadow_extra_params[2] = float(shadow_dither_mode);
				ubo_data.shadow.shadow_extra_params[3] = shadow_temporal_dither ? Math::fmod(storage->frame.count * 0.618033988749895, 1.0) : 0.0;
				Transform spot_modelview = p_camera_inverse_transform * li->transform;
				store_camera(spot_modelview.affine_inverse(), ubo_data.shadow.light_inverse_matrix);

				int spot_proj_layer = -1;
				if (li->light_ptr->projector.is_valid()) {
					spot_proj_layer = _get_projector_layer(li->light_ptr->projector);
				}

				float spot_energy = li->light_ptr->param[VS::LIGHT_PARAM_ENERGY];
				int spot_rts_slot = -1;
				if (rts_active_for_scene && li->light_ptr->shadow) {
					if ((int)rts_local_lights.size() < GL43RTShadows::get_singleton()->get_max_local_lights()) {
						spot_rts_slot = (int)rts_local_lights.size();
						Transform slxf = li->transform;
						slxf.orthonormalize();
						int shape_flags = int(Math::round(li->light_ptr->param[VS::LIGHT_PARAM_SQUARE_SHAPE]));
						GL43RTShadows::LightSpec spec;
						spec.type = GL43RTShadows::LightSpec::LIGHT_SPOT;
						spec.pos = slxf.origin;
						spec.dir = (-slxf.basis.get_axis(Vector3::AXIS_Z)).normalized();
						spec.range = li->light_ptr->param[VS::LIGHT_PARAM_RANGE];
						spec.spot_cos_cutoff = Math::cos(Math::deg2rad(li->light_ptr->param[VS::LIGHT_PARAM_SPOT_ANGLE]));
						spec.light_size = li->light_ptr->param[VS::LIGHT_PARAM_SIZE];
						spec.shadow_blur = li->light_ptr->param[VS::LIGHT_PARAM_SHADOW_BLUR];
						spec.shadow_cull_mask = li->light_ptr->shadow_cull_mask;
						spec.is_square = (shape_flags & 1) != 0;
						spec.is_tube = (shape_flags & 2) != 0;
						rts_local_lights.push_back(spec);
						ubo_data.light_params[3] = 1.0f;
					} else {
						ubo_data.light_params[3] = 0.0f;
					}
				}

				ubo_data.shadow.light_projector_color[0] = li->light_ptr->projector_color.r * spot_energy;
				ubo_data.shadow.light_projector_color[1] = li->light_ptr->projector_color.g * spot_energy;
				ubo_data.shadow.light_projector_color[2] = li->light_ptr->projector_color.b * spot_energy;
				ubo_data.shadow.light_projector_color[3] = li->light_ptr->projector_color.a;
				ubo_data.shadow.light_projector_params[0] = float(spot_rts_slot);
				ubo_data.shadow.light_projector_params[1] = float(spot_proj_layer);
				int spot_proj_flags = 0;
				if (li->light_ptr->projector_use_as_shadow_blur_map) spot_proj_flags |= 1;
				if (li->light_ptr->projector_disable) spot_proj_flags |= 2;
				if (li->light_ptr->projector_invert_shadow_blur_map) spot_proj_flags |= 4;
				ubo_data.shadow.light_projector_params[2] = float(spot_proj_flags);
				ubo_data.shadow.light_projector_params[3] = 0.0f;

				ubo_data.shadow.light_projector_uv_xform[0] = li->light_ptr->projector_uv_scale.x;
				ubo_data.shadow.light_projector_uv_xform[1] = li->light_ptr->projector_uv_scale.y;
				ubo_data.shadow.light_projector_uv_xform[2] = li->light_ptr->projector_uv_offset.x;
				ubo_data.shadow.light_projector_uv_xform[3] = li->light_ptr->projector_uv_offset.y;

				ubo_data.shadow.light_projector_extra[0] = li->light_ptr->projector_rotation;
				ubo_data.shadow.light_projector_extra[1] = li->light_ptr->projector_lod;
				ubo_data.shadow.light_projector_extra[2] = li->light_ptr->projector_repeat ? 1.0f : 0.0f;
				ubo_data.shadow.light_projector_extra[3] = li->light_ptr->projector_only ? 1.0f : 0.0f;

				li->light_index = state.spot_light_count;
				memcpy(&state.spot_array_tmp[li->light_index * state.ubo_light_size], &ubo_data, state.ubo_light_size);
				state.spot_light_count++;
			} break;
		}

		li->last_pass = render_pass;

		//update UBO for forward rendering, blit to texture for clustered
	}

	if (state.omni_light_count) {
		glBindBuffer(GL_UNIFORM_BUFFER, state.omni_array_ubo);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, state.omni_light_count * state.ubo_light_size, state.omni_array_tmp);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}

	glBindBufferBase(GL_UNIFORM_BUFFER, 4, state.omni_array_ubo);

	if (state.spot_light_count) {
		glBindBuffer(GL_UNIFORM_BUFFER, state.spot_array_ubo);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, state.spot_light_count * state.ubo_light_size, state.spot_array_tmp);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}

	glBindBufferBase(GL_UNIFORM_BUFFER, 5, state.spot_array_ubo);
}

void RasterizerSceneGLES3::_setup_reflections(RID *p_reflection_probe_cull_result, int p_reflection_probe_cull_count, const Transform &p_camera_inverse_transform, const CameraMatrix &p_camera_projection, RID p_reflection_atlas, Environment *p_env) {
	state.reflection_probe_count = 0;

	for (int i = 0; i < p_reflection_probe_cull_count; i++) {
		ReflectionProbeInstance *rpi = reflection_probe_instance_owner.getornull(p_reflection_probe_cull_result[i]);
		ERR_CONTINUE(!rpi);

		ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(p_reflection_atlas);
		ERR_CONTINUE(!reflection_atlas);

		ERR_CONTINUE(rpi->reflection_atlas_index < 0);

		if (state.reflection_probe_count >= state.max_ubo_reflections) {
			break;
		}

		rpi->last_pass = render_pass;

		ReflectionProbeDataUBO reflection_ubo;

		reflection_ubo.box_extents[0] = rpi->probe_ptr->extents.x;
		reflection_ubo.box_extents[1] = rpi->probe_ptr->extents.y;
		reflection_ubo.box_extents[2] = rpi->probe_ptr->extents.z;
		reflection_ubo.box_extents[3] = 0;

		reflection_ubo.box_ofs[0] = rpi->probe_ptr->origin_offset.x;
		reflection_ubo.box_ofs[1] = rpi->probe_ptr->origin_offset.y;
		reflection_ubo.box_ofs[2] = rpi->probe_ptr->origin_offset.z;
		reflection_ubo.box_ofs[3] = 0;

		reflection_ubo.params[0] = rpi->probe_ptr->intensity;
		reflection_ubo.params[1] = 0;
		reflection_ubo.params[2] = rpi->probe_ptr->interior ? 1.0 : 0.0;
		reflection_ubo.params[3] = rpi->probe_ptr->box_projection ? 1.0 : 0.0;

		if (rpi->probe_ptr->interior) {
			Color ambient_linear = rpi->probe_ptr->interior_ambient.to_linear();
			reflection_ubo.ambient[0] = ambient_linear.r * rpi->probe_ptr->interior_ambient_energy;
			reflection_ubo.ambient[1] = ambient_linear.g * rpi->probe_ptr->interior_ambient_energy;
			reflection_ubo.ambient[2] = ambient_linear.b * rpi->probe_ptr->interior_ambient_energy;
			reflection_ubo.ambient[3] = rpi->probe_ptr->interior_ambient_probe_contrib;
		} else {
			Color ambient_linear;
			if (p_env) {
				ambient_linear = p_env->ambient_color.to_linear();
				ambient_linear.r *= p_env->ambient_energy;
				ambient_linear.g *= p_env->ambient_energy;
				ambient_linear.b *= p_env->ambient_energy;
			}

			reflection_ubo.ambient[0] = ambient_linear.r;
			reflection_ubo.ambient[1] = ambient_linear.g;
			reflection_ubo.ambient[2] = ambient_linear.b;
			reflection_ubo.ambient[3] = 0; //not used in exterior mode, since it just blends with regular ambient light
		}

		int cell_size = reflection_atlas->size / reflection_atlas->subdiv;
		int x = (rpi->reflection_atlas_index % reflection_atlas->subdiv) * cell_size;
		int y = (rpi->reflection_atlas_index / reflection_atlas->subdiv) * cell_size;
		int width = cell_size;
		int height = cell_size;

		reflection_ubo.atlas_clamp[0] = float(x) / reflection_atlas->size;
		reflection_ubo.atlas_clamp[1] = float(y) / reflection_atlas->size;
		reflection_ubo.atlas_clamp[2] = float(width) / reflection_atlas->size;
		reflection_ubo.atlas_clamp[3] = float(height) / reflection_atlas->size;

		Transform proj = (p_camera_inverse_transform * rpi->transform).inverse();
		store_transform(proj, reflection_ubo.local_matrix);

		rpi->reflection_index = state.reflection_probe_count;
		memcpy(&state.reflection_array_tmp[rpi->reflection_index * sizeof(ReflectionProbeDataUBO)], &reflection_ubo, sizeof(ReflectionProbeDataUBO));
		state.reflection_probe_count++;
	}

	if (state.reflection_probe_count) {
		glBindBuffer(GL_UNIFORM_BUFFER, state.reflection_array_ubo);
		glBufferSubData(GL_UNIFORM_BUFFER, 0, state.reflection_probe_count * sizeof(ReflectionProbeDataUBO), state.reflection_array_tmp);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);
	}

	glBindBufferBase(GL_UNIFORM_BUFFER, 6, state.reflection_array_ubo);
}

void RasterizerSceneGLES3::_copy_screen(bool p_invalidate_color, bool p_invalidate_depth) {
#ifndef GLES_OVER_GL
	if (p_invalidate_color) {
		GLenum attachments[2] = {
			GL_COLOR_ATTACHMENT0,
			GL_DEPTH_ATTACHMENT
		};

		glInvalidateFramebuffer(GL_FRAMEBUFFER, p_invalidate_depth ? 2 : 1, attachments);
	}
#endif

	glBindVertexArray(storage->resources.quadie_array);
	glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
	glBindVertexArray(0);
}

void RasterizerSceneGLES3::_copy_texture_to_front_buffer(GLuint p_texture) {
	//copy to front buffer
	glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo);

	glDepthMask(GL_FALSE);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glDepthFunc(GL_LEQUAL);
	glColorMask(1, 1, 1, 1);

	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, p_texture);

	glViewport(0, 0, storage->frame.current_rt->width * 0.5, storage->frame.current_rt->height * 0.5);

	storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, true);
	storage->shaders.copy.bind();

	_copy_screen();

	//turn off everything used
	storage->shaders.copy.set_conditional(CopyShaderGLES3::LINEAR_TO_SRGB, false);
	storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, false);
}

void RasterizerSceneGLES3::_fill_render_list(InstanceBase **p_cull_result, int p_cull_count, bool p_depth_pass, bool p_shadow_pass) {
	current_geometry_index = 0;
	current_material_index = 0;
	state.used_sss = false;
	state.used_screen_texture = false;
	state.used_depth_texture = false;
	state.used_custom_pass = false;
	state.used_custom_texture = false;
	state.used_sln_texture = false;

	//fill list

	for (int i = 0; i < p_cull_count; i++) {
		InstanceBase *inst = p_cull_result[i];
		switch (inst->base_type) {
			case VS::INSTANCE_MESH: {
				RasterizerStorageGLES3::Mesh *mesh = storage->mesh_owner.getptr(inst->base);
				ERR_CONTINUE(!mesh);

				int ssize = mesh->surfaces.size();

				for (int j = 0; j < ssize; j++) {
					int mat_idx = inst->materials[j].is_valid() ? j : -1;
					RasterizerStorageGLES3::Surface *s = mesh->surfaces[j];
					_add_geometry(s, inst, nullptr, mat_idx, p_depth_pass, p_shadow_pass);
				}

				//mesh->last_pass=frame;

			} break;
			case VS::INSTANCE_MULTIMESH: {
				RasterizerStorageGLES3::MultiMesh *multi_mesh = storage->multimesh_owner.getptr(inst->base);
				ERR_CONTINUE(!multi_mesh);

				if (multi_mesh->size == 0 || multi_mesh->visible_instances == 0) {
					continue;
				}

				RasterizerStorageGLES3::Mesh *mesh = storage->mesh_owner.getptr(multi_mesh->mesh);
				if (!mesh) {
					continue; //mesh not assigned
				}

				int ssize = mesh->surfaces.size();

				for (int j = 0; j < ssize; j++) {
					RasterizerStorageGLES3::Surface *s = mesh->surfaces[j];
					_add_geometry(s, inst, multi_mesh, -1, p_depth_pass, p_shadow_pass);
				}

			} break;
			case VS::INSTANCE_IMMEDIATE: {
				RasterizerStorageGLES3::Immediate *immediate = storage->immediate_owner.getptr(inst->base);
				ERR_CONTINUE(!immediate);

				_add_geometry(immediate, inst, nullptr, -1, p_depth_pass, p_shadow_pass);

			} break;
			case VS::INSTANCE_PARTICLES: {
				RasterizerStorageGLES3::Particles *particles = storage->particles_owner.getptr(inst->base);
				ERR_CONTINUE(!particles);

				for (int j = 0; j < particles->draw_passes.size(); j++) {
					RID pmesh = particles->draw_passes[j];
					if (!pmesh.is_valid()) {
						continue;
					}
					RasterizerStorageGLES3::Mesh *mesh = storage->mesh_owner.get(pmesh);
					if (!mesh) {
						continue; //mesh not assigned
					}

					int ssize = mesh->surfaces.size();

					for (int k = 0; k < ssize; k++) {
						RasterizerStorageGLES3::Surface *s = mesh->surfaces[k];
						_add_geometry(s, inst, particles, -1, p_depth_pass, p_shadow_pass);
					}
				}

			} break;
			default: {
			}
		}
	}
}

void RasterizerSceneGLES3::_blur_effect_buffer() {
	//blur diffuse into effect mipmaps using separatable convolution
	//storage->shaders.copy.set_conditional(CopyShaderGLES3::GAUSSIAN_HORIZONTAL,true);
	for (int i = 0; i < storage->frame.current_rt->effects.mip_maps[1].sizes.size(); i++) {
		int vp_w = storage->frame.current_rt->effects.mip_maps[1].sizes[i].width;
		int vp_h = storage->frame.current_rt->effects.mip_maps[1].sizes[i].height;
		glViewport(0, 0, vp_w, vp_h);
		//horizontal pass
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GAUSSIAN_HORIZONTAL, true);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(i));
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color); //previous level, since mipmaps[0] starts one level bigger
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[1].sizes[i].fbo);
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GAUSSIAN_HORIZONTAL, false);

		//vertical pass
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GAUSSIAN_VERTICAL, true);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(i));
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[1].color);
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[i + 1].fbo); //next level, since mipmaps[0] starts one level bigger
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GAUSSIAN_VERTICAL, false);
	}
}

void RasterizerSceneGLES3::_prepare_depth_texture() {
	if (!state.prepared_depth_texture) {
		//resolve depth buffer
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->fbo);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		state.prepared_depth_texture = true;
	}
}

void RasterizerSceneGLES3::_bind_depth_texture() {
	if (!state.bound_depth_texture) {
		ERR_FAIL_COND(!state.prepared_depth_texture);
		//bind depth for read
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 9);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
		state.bound_depth_texture = true;
	}
}

void RasterizerSceneGLES3::_render_mrts(Environment *env, const CameraMatrix &p_cam_projection) {
	glDepthMask(GL_FALSE);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);

	_prepare_depth_texture();

	if (env && (env->ssao_enabled || env->ssr_enabled)) {
		//copy normal and roughness to effect buffer
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glReadBuffer(GL_COLOR_ATTACHMENT2);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->buffers.effect_fbo);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
	}

	if (env && env->ssao_enabled) {
		//copy diffuse to front buffer
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->fbo);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

		//copy from depth, convert to linear
		GLint ss[2];
		ss[0] = storage->frame.current_rt->width;
		ss[1] = storage->frame.current_rt->height;

		for (int i = 0; i < storage->frame.current_rt->effects.ssao.depth_mipmap_fbos.size(); i++) {
			state.ssao_minify_shader.set_conditional(SsaoMinifyShaderGLES3::MINIFY_START, i == 0);
			state.ssao_minify_shader.set_conditional(SsaoMinifyShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());
			state.ssao_minify_shader.bind();
			state.ssao_minify_shader.set_uniform(SsaoMinifyShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());
			state.ssao_minify_shader.set_uniform(SsaoMinifyShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
			state.ssao_minify_shader.set_uniform(SsaoMinifyShaderGLES3::SOURCE_MIPMAP, MAX(0, i - 1));
			glUniform2iv(state.ssao_minify_shader.get_uniform(SsaoMinifyShaderGLES3::FROM_SIZE), 1, ss);
			ss[0] >>= 1;
			ss[1] >>= 1;

			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
			if (i == 0) {
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
			} else {
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.ssao.linear_depth);
			}

			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.ssao.depth_mipmap_fbos[i]); //copy to front first
			glViewport(0, 0, ss[0], ss[1]);

			_copy_screen(true);
		}
		ss[0] = storage->frame.current_rt->width;
		ss[1] = storage->frame.current_rt->height;

		glViewport(0, 0, ss[0], ss[1]);

		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_GREATER);
		// do SSAO!
		state.ssao_shader.set_conditional(SsaoShaderGLES3::ENABLE_RADIUS2, env->ssao_radius2 > 0.001);
		state.ssao_shader.set_conditional(SsaoShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());
		state.ssao_shader.set_conditional(SsaoShaderGLES3::SSAO_QUALITY_LOW, env->ssao_quality == VS::ENV_SSAO_QUALITY_LOW);
		state.ssao_shader.set_conditional(SsaoShaderGLES3::SSAO_QUALITY_HIGH, env->ssao_quality == VS::ENV_SSAO_QUALITY_HIGH);

		state.ssao_shader.set_conditional(SsaoShaderGLES3::SSAO_TYPE_GTAO, env->ssao_type == VS::ENV_SSAO_TYPE_GTAO);

		state.ssao_shader.set_conditional(SsaoShaderGLES3::SSAO_THICKNESS_ATTENUATION, env->ssao_thickness_attenuation);
		state.ssao_shader.set_conditional(SsaoShaderGLES3::SSAO_DISTANCE_ATTENUATION, env->ssao_distance_attenuation);

		state.ssao_shader.bind();
		state.ssao_shader.set_uniform(SsaoShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());
		state.ssao_shader.set_uniform(SsaoShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		glUniform2iv(state.ssao_shader.get_uniform(SsaoShaderGLES3::SCREEN_SIZE), 1, ss);
		float radius = env->ssao_radius;
		state.ssao_shader.set_uniform(SsaoShaderGLES3::RADIUS, radius);
		float intensity = env->ssao_intensity;
		state.ssao_shader.set_uniform(SsaoShaderGLES3::INTENSITY_DIV_R6, intensity / pow(radius, 6.0f));

		if (env->ssao_radius2 > 0.001) {
			float radius2 = env->ssao_radius2;
			state.ssao_shader.set_uniform(SsaoShaderGLES3::RADIUS2, radius2);
			float intensity2 = env->ssao_intensity2;
			state.ssao_shader.set_uniform(SsaoShaderGLES3::INTENSITY_DIV_R62, intensity2 / pow(radius2, 6.0f));
		}

		float proj_info[4] = {
			-2.0f / (ss[0] * p_cam_projection.matrix[0][0]),
			-2.0f / (ss[1] * p_cam_projection.matrix[1][1]),
			(1.0f - p_cam_projection.matrix[0][2]) / p_cam_projection.matrix[0][0],
			(1.0f + p_cam_projection.matrix[1][2]) / p_cam_projection.matrix[1][1]
		};

		glUniform4fv(state.ssao_shader.get_uniform(SsaoShaderGLES3::PROJ_INFO), 1, proj_info);
		float pixels_per_meter = float(p_cam_projection.get_pixels_per_meter(ss[0]));

		state.ssao_shader.set_uniform(SsaoShaderGLES3::PROJ_SCALE, pixels_per_meter);
		state.ssao_shader.set_uniform(SsaoShaderGLES3::BIAS, env->ssao_bias);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.ssao.linear_depth);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->buffers.effect);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.ssao.blur_fbo[0]); //copy to front first
		Color white(1, 1, 1, 1);
		glClearBufferfv(GL_COLOR, 0, white.components); // specular

		_copy_screen(true);

		//do the batm, i mean blur

		state.ssao_blur_shader.bind();

		if (env->ssao_filter) {
			for (int i = 0; i < 2; i++) {
				state.ssao_blur_shader.set_uniform(SsaoBlurShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());
				state.ssao_blur_shader.set_uniform(SsaoBlurShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
				state.ssao_blur_shader.set_uniform(SsaoBlurShaderGLES3::EDGE_SHARPNESS, env->ssao_bilateral_sharpness);
				state.ssao_blur_shader.set_uniform(SsaoBlurShaderGLES3::FILTER_SCALE, int(env->ssao_filter));

				GLint axis[2] = { i, 1 - i };
				glUniform2iv(state.ssao_blur_shader.get_uniform(SsaoBlurShaderGLES3::AXIS), 1, axis);
				glUniform2iv(state.ssao_blur_shader.get_uniform(SsaoBlurShaderGLES3::SCREEN_SIZE), 1, ss);

				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.ssao.blur_red[i]);
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->buffers.effect);
				glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.ssao.blur_fbo[1 - i]);
				if (i == 0) {
					glClearBufferfv(GL_COLOR, 0, white.components); // specular
				}
				_copy_screen(true);
			}
		}

		glDisable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);

		// just copy diffuse while applying SSAO

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SSAO_MERGE, true);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::SSAO_COLOR, env->ssao_color);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color); //previous level, since mipmaps[0] starts one level bigger
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.ssao.blur_red[0]); //previous level, since mipmaps[0] starts one level bigger
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo); // copy to base level
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SSAO_MERGE, false);

	} else {
		//copy diffuse to effect buffer
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}

	if (state.used_sss) { //sss enabled
		//copy diffuse while performing sss

		Plane p = p_cam_projection.xform4(Plane(1, 0, -1, 1));
		p.normal /= p.d;
		float unit_size = p.normal.x;

		//copy normal and roughness to effect buffer
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glReadBuffer(GL_COLOR_ATTACHMENT3);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->effects.ssao.blur_fbo[0]);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);

		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());
		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::USE_11_SAMPLES, subsurface_scatter_quality == SSS_QUALITY_LOW);
		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::USE_17_SAMPLES, subsurface_scatter_quality == SSS_QUALITY_MEDIUM);
		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::USE_25_SAMPLES, subsurface_scatter_quality == SSS_QUALITY_HIGH);
		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::ENABLE_FOLLOW_SURFACE, subsurface_scatter_follow_surface);
		state.sss_shader.set_conditional(SubsurfScatteringShaderGLES3::ENABLE_STRENGTH_WEIGHTING, subsurface_scatter_weight_samples);
		state.sss_shader.bind();
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::MAX_RADIUS, subsurface_scatter_size);
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::UNIT_SIZE, unit_size);
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::DIR, Vector2(1, 0));

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); //disable filter (fixes bugs on AMD)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.ssao.blur_red[0]);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
		//glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo); //copy to front first

		_copy_screen(true);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color);
		state.sss_shader.set_uniform(SubsurfScatteringShaderGLES3::DIR, Vector2(0, 1));
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo); // copy to base level
		_copy_screen(true);

		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color); //restore filter
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	}

	if (env && env->ssr_enabled) {
		//blur diffuse into effect mipmaps using separatable convolution
		//storage->shaders.copy.set_conditional(CopyShaderGLES3::GAUSSIAN_HORIZONTAL,true);
		_blur_effect_buffer();

		//perform SSR

		state.ssr_shader.set_conditional(ScreenSpaceReflectionShaderGLES3::REFLECT_ROUGHNESS, env->ssr_roughness);
		state.ssr_shader.set_conditional(ScreenSpaceReflectionShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());

		state.ssr_shader.bind();

		int ssr_w = storage->frame.current_rt->effects.mip_maps[1].sizes[0].width;
		int ssr_h = storage->frame.current_rt->effects.mip_maps[1].sizes[0].height;

		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::PIXEL_SIZE, Vector2(1.0 / (ssr_w * 0.5), 1.0 / (ssr_h * 0.5)));
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::PROJECTION, p_cam_projection);
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::INVERSE_PROJECTION, p_cam_projection.inverse());
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::VIEWPORT_SIZE, Size2(ssr_w, ssr_h));
		//state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::FRAME_INDEX,int(render_pass));
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::FILTER_MIPMAP_LEVELS, float(storage->frame.current_rt->effects.mip_maps[0].sizes.size()));
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::NUM_STEPS, env->ssr_max_steps);
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::DEPTH_TOLERANCE, env->ssr_depth_tolerance);
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::DISTANCE_FADE, env->ssr_fade_out);
		state.ssr_shader.set_uniform(ScreenSpaceReflectionShaderGLES3::CURVE_FADE_IN, env->ssr_fade_in);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->buffers.effect);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[1].sizes[0].fbo);
		glViewport(0, 0, ssr_w, ssr_h);

		_copy_screen(true);
		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);
	}

	glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
	glReadBuffer(GL_COLOR_ATTACHMENT1);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->fbo);
	//glDrawBuffer(GL_COLOR_ATTACHMENT0);
	glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
	glReadBuffer(GL_COLOR_ATTACHMENT0);

	glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);

	//copy reflection over diffuse, resolving SSR if needed
	state.resolve_shader.set_conditional(ResolveShaderGLES3::USE_SSR, env && env->ssr_enabled);
	state.resolve_shader.bind();
	state.resolve_shader.set_uniform(ResolveShaderGLES3::PIXEL_SIZE, Vector2(1.0 / storage->frame.current_rt->width, 1.0 / storage->frame.current_rt->height));

	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color);
	if (env && env->ssr_enabled) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[1].color);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo);
	glEnable(GL_BLEND);
	glBlendEquation(GL_FUNC_ADD);
	glBlendFunc(GL_ONE, GL_ONE); //use additive to accumulate one over the other

	_copy_screen(true);

	glDisable(GL_BLEND); //end additive

	if (state.used_screen_texture) {
		_blur_effect_buffer();
		//restored framebuffer
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo);
		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);
	}

	state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, true);
	state.effect_blur_shader.bind();
	state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(0));

	{
		GLuint db = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &db);
	}

	glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);

	_copy_screen(true);

	state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, false);
}

void RasterizerSceneGLES3::_post_process(Environment *env, const CameraMatrix &p_cam_projection, bool p_skip_buffer_resolve) {
	//copy to front buffer

	glDepthMask(GL_FALSE);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_BLEND);
	glDepthFunc(GL_LEQUAL);
	glColorMask(1, 1, 1, 1);

	//turn off everything used

	//copy specular to front buffer
	//copy diffuse to effect buffer

	if (!p_skip_buffer_resolve && storage->frame.current_rt->buffers.active) {
		//transfer to effect buffer if using buffers, also resolve MSAA
		glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo);
		glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}

	if ((!env || storage->frame.current_rt->width < 4 || storage->frame.current_rt->height < 4) && !storage->frame.current_rt->use_fxaa && !storage->frame.current_rt->use_debanding && storage->frame.current_rt->sharpen_intensity < 0.001) { //no post process on small render targets
		//no environment or transparent render, simply return and convert to SRGB
		if (storage->frame.current_rt->external.fbo != 0) {
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->external.fbo);
		} else {
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo);
		}
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
		storage->shaders.copy.set_conditional(CopyShaderGLES3::LINEAR_TO_SRGB, !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR]);
		storage->shaders.copy.set_conditional(CopyShaderGLES3::V_FLIP, storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_VFLIP]);
		storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]);
		storage->shaders.copy.bind();

		_copy_screen(true);

		storage->shaders.copy.set_conditional(CopyShaderGLES3::LINEAR_TO_SRGB, false);
		storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, false); //compute luminance
		storage->shaders.copy.set_conditional(CopyShaderGLES3::V_FLIP, false);

		return;
	}

	//order of operation
	//1) DOF Blur (first blur, then copy to buffer applying the blur)
	//2) FXAA
	//3) Bloom (Glow)
	//4) Tonemap
	//5) Adjustments

	GLuint composite_from = storage->frame.current_rt->effects.mip_maps[0].color;

	if (env && env->dof_blur_far_enabled) {
		//blur diffuse into effect mipmaps using separatable convolution
		//storage->shaders.copy.set_conditional(CopyShaderGLES3::GAUSSIAN_HORIZONTAL,true);

		int vp_h = storage->frame.current_rt->height;
		int vp_w = storage->frame.current_rt->width;

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_FAR_BLUR, true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_LOW, env->dof_blur_far_quality == VS::ENV_DOF_BLUR_QUALITY_LOW);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_MEDIUM, env->dof_blur_far_quality == VS::ENV_DOF_BLUR_QUALITY_MEDIUM);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_HIGH, env->dof_blur_far_quality == VS::ENV_DOF_BLUR_QUALITY_HIGH);

		state.effect_blur_shader.bind();
		int qsteps[3] = { 4, 10, 20 };

		float radius = (env->dof_blur_far_amount * env->dof_blur_far_amount) / qsteps[env->dof_blur_far_quality];

		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_BEGIN, env->dof_blur_far_distance);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_END, env->dof_blur_far_distance + env->dof_blur_far_transition);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_DIR, Vector2(1, 0));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_RADIUS, radius);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, composite_from);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo); //copy to front first

		_copy_screen(true);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_DIR, Vector2(0, 1));
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo); // copy to base level
		_copy_screen();

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_FAR_BLUR, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_LOW, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_MEDIUM, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_HIGH, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_ORTHOGONAL_PROJECTION, false);

		composite_from = storage->frame.current_rt->effects.mip_maps[0].color;
	}

	if (env && env->dof_blur_near_enabled) {
		//blur diffuse into effect mipmaps using separatable convolution
		//storage->shaders.copy.set_conditional(CopyShaderGLES3::GAUSSIAN_HORIZONTAL,true);

		int vp_h = storage->frame.current_rt->height;
		int vp_w = storage->frame.current_rt->width;

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_ORTHOGONAL_PROJECTION, p_cam_projection.is_orthogonal());
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_BLUR, true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_FIRST_TAP, true);

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_LOW, env->dof_blur_near_quality == VS::ENV_DOF_BLUR_QUALITY_LOW);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_MEDIUM, env->dof_blur_near_quality == VS::ENV_DOF_BLUR_QUALITY_MEDIUM);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_HIGH, env->dof_blur_near_quality == VS::ENV_DOF_BLUR_QUALITY_HIGH);

		state.effect_blur_shader.bind();
		int qsteps[3] = { 4, 10, 20 };

		float radius = (env->dof_blur_near_amount * env->dof_blur_near_amount) / qsteps[env->dof_blur_near_quality];

		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_BEGIN, env->dof_blur_near_distance);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_END, env->dof_blur_near_distance - env->dof_blur_near_transition);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_DIR, Vector2(1, 0));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_RADIUS, radius);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->depth);

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, composite_from);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo); //copy to front first

		_copy_screen();
		//manually do the blend if this is the first operation resolving from the diffuse buffer
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_BLUR_MERGE, composite_from == storage->frame.current_rt->buffers.diffuse);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_FIRST_TAP, false);
		state.effect_blur_shader.bind();

		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_BEGIN, env->dof_blur_near_distance);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_END, env->dof_blur_near_distance - env->dof_blur_near_transition);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_DIR, Vector2(0, 1));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::DOF_RADIUS, radius);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_NEAR, p_cam_projection.get_z_near());
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::CAMERA_Z_FAR, p_cam_projection.get_z_far());

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color);

		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo); // copy to base level

		if (composite_from != storage->frame.current_rt->buffers.diffuse) {
			glEnable(GL_BLEND);
			glBlendEquation(GL_FUNC_ADD);
			// Alpha was used by the horizontal pass, it should not carry over.
			glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);

		} else {
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
			glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->buffers.diffuse);
		}

		_copy_screen(true);

		if (composite_from != storage->frame.current_rt->buffers.diffuse) {
			glDisable(GL_BLEND);
		}

		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_BLUR, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_FIRST_TAP, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_NEAR_BLUR_MERGE, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_LOW, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_MEDIUM, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::DOF_QUALITY_HIGH, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_ORTHOGONAL_PROJECTION, false);

		composite_from = storage->frame.current_rt->effects.mip_maps[0].color;
	}

	if (env && (env->dof_blur_near_enabled || env->dof_blur_far_enabled)) {
		//these needed to disable filtering, reenamble
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}

	if (env && env->auto_exposure) {
		//compute auto exposure
		//first step, copy from image to luminance buffer
		state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_BEGIN, true);
		state.exposure_shader.bind();
		int ss[2] = {
			storage->frame.current_rt->width,
			storage->frame.current_rt->height,
		};
		int ds[2] = {
			exposure_shrink_size,
			exposure_shrink_size,
		};

		glUniform2iv(state.exposure_shader.get_uniform(ExposureShaderGLES3::SOURCE_RENDER_SIZE), 1, ss);
		glUniform2iv(state.exposure_shader.get_uniform(ExposureShaderGLES3::TARGET_SIZE), 1, ds);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, composite_from);

		glBindFramebuffer(GL_FRAMEBUFFER, exposure_shrink[0].fbo);
		glViewport(0, 0, exposure_shrink_size, exposure_shrink_size);

		_copy_screen(true);

		//second step, shrink to 2x2 pixels
		state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_BEGIN, false);
		state.exposure_shader.bind();
		//shrink from second to previous to last level

		int s_size = exposure_shrink_size / 3;
		for (int i = 1; i < exposure_shrink.size() - 1; i++) {
			glBindFramebuffer(GL_FRAMEBUFFER, exposure_shrink[i].fbo);
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, exposure_shrink[i - 1].color);

			_copy_screen();

			glViewport(0, 0, s_size, s_size);

			s_size /= 3;
		}
		//third step, shrink to 1x1 pixel taking in consideration the previous exposure
		state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_END, true);

		uint64_t tick = OS::get_singleton()->get_ticks_usec();
		uint64_t tick_diff = storage->frame.current_rt->last_exposure_tick == 0 ? 0 : tick - storage->frame.current_rt->last_exposure_tick;
		storage->frame.current_rt->last_exposure_tick = tick;

		if (tick_diff == 0 || tick_diff > 1000000) {
			state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_FORCE_SET, true);
		}

		state.exposure_shader.bind();

		glBindFramebuffer(GL_FRAMEBUFFER, exposure_shrink[exposure_shrink.size() - 1].fbo);
		glViewport(0, 0, 1, 1);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, exposure_shrink[exposure_shrink.size() - 2].color);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->exposure.color); //read from previous

		state.exposure_shader.set_uniform(ExposureShaderGLES3::EXPOSURE_ADJUST, env->auto_exposure_speed * (tick_diff / 1000000.0));
		state.exposure_shader.set_uniform(ExposureShaderGLES3::MAX_LUMINANCE, env->auto_exposure_max);
		state.exposure_shader.set_uniform(ExposureShaderGLES3::MIN_LUMINANCE, env->auto_exposure_min);

		_copy_screen(true);

		state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_FORCE_SET, false);
		state.exposure_shader.set_conditional(ExposureShaderGLES3::EXPOSURE_END, false);

		//last step, swap with the framebuffer exposure, so the right exposure is kept int he framebuffer
		SWAP(exposure_shrink.write[exposure_shrink.size() - 1].fbo, storage->frame.current_rt->exposure.fbo);
		SWAP(exposure_shrink.write[exposure_shrink.size() - 1].color, storage->frame.current_rt->exposure.color);

		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);

		VisualServerRaster::redraw_request(); //if using auto exposure, redraw must happen
	}

	int max_glow_level = -1;
	int glow_mask = 0;

	bool streaks_enabled = false;
	int streaks_mode = 0;
	float streaks_intensity = 0.0f;
	float streaks_length = 0.0f;
	float streaks_angle = 0.0f;
	float streaks_chromatic = 0.0f;
	float streaks_threshold = 0.0f;
	Color streaks_color(1.0f, 1.0f, 1.0f);

	if (env && env->glow_enabled) {
		godot_env_get_glow_streaks(
				env->self_id,
				streaks_enabled,
				streaks_mode,
				streaks_intensity,
				streaks_length,
				streaks_angle,
				streaks_chromatic,
				streaks_threshold,
				streaks_color);
		streaks_enabled = streaks_enabled && streaks_intensity > 0.001f && streaks_length > 0.001f && storage->frame.current_rt->effects.mip_maps[1].sizes.size() > 0;

		for (int i = 0; i < VS::MAX_GLOW_LEVELS; i++) {
			if (env->glow_levels & (1 << i)) {
				if (i >= storage->frame.current_rt->effects.mip_maps[1].sizes.size()) {
					max_glow_level = storage->frame.current_rt->effects.mip_maps[1].sizes.size() - 1;
					glow_mask |= 1 << max_glow_level;

				} else {
					max_glow_level = i;
					glow_mask |= (1 << i);
				}
			}
		}

		int glow_blur_levels = max_glow_level;
		if (streaks_enabled) {
			int min_streak_levels = MIN(2, storage->frame.current_rt->effects.mip_maps[1].sizes.size() - 1);
			if (glow_blur_levels < min_streak_levels) {
				glow_blur_levels = min_streak_levels;
			}
		}

		//blur diffuse into effect mipmaps using separatable convolution
		//storage->shaders.copy.set_conditional(CopyShaderGLES3::GAUSSIAN_HORIZONTAL,true);

		for (int i = 0; i < (glow_blur_levels + 1); i++) {
			int vp_w = storage->frame.current_rt->effects.mip_maps[1].sizes[i].width;
			int vp_h = storage->frame.current_rt->effects.mip_maps[1].sizes[i].height;
			glViewport(0, 0, vp_w, vp_h);
			//horizontal pass
			if (i == 0) {
				state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_FIRST_PASS, true);
				state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_USE_AUTO_EXPOSURE, env->auto_exposure);
			}

			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_GAUSSIAN_HORIZONTAL, true);
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_GLOW_HIGH_QUALITY, env->glow_high_quality);
			state.effect_blur_shader.bind();
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(i));
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STRENGTH, env->glow_strength);
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LUMINANCE_CAP, env->glow_hdr_luminance_cap);

			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
			if (i == 0) {
				glBindTexture(GL_TEXTURE_2D, composite_from);

				state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::EXPOSURE, env->tone_mapper_exposure);
				if (env->auto_exposure) {
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::AUTO_EXPOSURE_GREY, env->auto_exposure_grey);
				}

				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->exposure.color);

				state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_BLOOM, env->glow_bloom);
				state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_HDR_THRESHOLD, env->glow_hdr_bleed_threshold);
				state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_HDR_SCALE, env->glow_hdr_bleed_scale);

			} else {
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color); //previous level, since mipmaps[0] starts one level bigger
			}
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[1].sizes[i].fbo);
			_copy_screen(true);
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_GAUSSIAN_HORIZONTAL, false);
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_FIRST_PASS, false);
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_USE_AUTO_EXPOSURE, false);

			//vertical pass
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_GAUSSIAN_VERTICAL, true);
			state.effect_blur_shader.bind();
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, Vector2(1.0 / vp_w, 1.0 / vp_h));
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(i));
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STRENGTH, env->glow_strength);
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[1].color);
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[i + 1].fbo); //next level, since mipmaps[0] starts one level bigger
			_copy_screen();
			state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_GAUSSIAN_VERTICAL, false);
		}
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::USE_GLOW_HIGH_QUALITY, false);

		int streak_mip = MIN(1, storage->frame.current_rt->effects.mip_maps[1].sizes.size() - 1);
		if (streaks_enabled && glow_blur_levels >= 0 && streak_mip >= 0) {
			int vp_w = storage->frame.current_rt->effects.mip_maps[1].sizes[streak_mip].width;
			int vp_h = storage->frame.current_rt->effects.mip_maps[1].sizes[streak_mip].height;

			if (glow_streak_scratch.fbo == 0 || glow_streak_scratch.width != vp_w || glow_streak_scratch.height != vp_h) {
				if (glow_streak_scratch.color) {
					glDeleteTextures(1, &glow_streak_scratch.color);
					glow_streak_scratch.color = 0;
				}
				if (glow_streak_scratch.fbo) {
					glDeleteFramebuffers(1, &glow_streak_scratch.fbo);
					glow_streak_scratch.fbo = 0;
				}

				glGenFramebuffers(1, &glow_streak_scratch.fbo);
				glGenTextures(1, &glow_streak_scratch.color);
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, glow_streak_scratch.color);
				GLenum internal_fmt = storage->config.framebuffer_half_float_supported ? GL_RGBA16F : GL_RGBA8;
				GLenum pixel_type = storage->config.framebuffer_half_float_supported ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;
				glTexImage2D(GL_TEXTURE_2D, 0, internal_fmt, vp_w, vp_h, 0, GL_RGBA, pixel_type, nullptr);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

				glBindFramebuffer(GL_FRAMEBUFFER, glow_streak_scratch.fbo);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, glow_streak_scratch.color, 0);
				glow_streak_scratch.width = vp_w;
				glow_streak_scratch.height = vp_h;
			}

			glViewport(0, 0, vp_w, vp_h);
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[1].sizes[streak_mip].fbo);
			glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
			glClear(GL_COLOR_BUFFER_BIT);

			int num_axes = CLAMP(streaks_mode + 1, 1, 4);
			float base_angle = Math::deg2rad(streaks_angle);
			float step_scale = CLAMP(0.5f + streaks_length * 0.75f, 0.5f, 2.0f);
			float atten = Math::exp(-3.5f / MAX(3.0f, streaks_length * 28.0f));
			float sample_lod = CLAMP(1.0f + (step_scale - 0.8f) * 0.8f, 1.0f, MIN(float(glow_blur_levels + 1), 2.0f));
			Vector2 pix_size(1.0f / vp_w, 1.0f / vp_h);

			for (int d = 0; d < num_axes; d++) {
				float theta = base_angle + float(d) * (float(Math_PI) / float(num_axes));
				for (int side = -1; side <= 1; side += 2) {
					Vector2 dir(Math::cos(theta) * float(side), Math::sin(theta) * float(side));

					// Pass 0: mip_maps[0].color -> glow_streak_scratch
					glDisable(GL_BLEND);
					state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_STREAKS_PASS0, true);
					state.effect_blur_shader.bind();
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, pix_size);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, sample_lod);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_DIR, dir * step_scale);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_ATTEN, atten);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_THRESHOLD, streaks_threshold);

					WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
					glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
					glBindFramebuffer(GL_FRAMEBUFFER, glow_streak_scratch.fbo);
					_copy_screen(true);
					state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_STREAKS_PASS0, false);

					// Pass 1: glow_streak_scratch -> mip_maps[1].sizes[streak_mip] (additive)
					glEnable(GL_BLEND);
					glBlendEquation(GL_FUNC_ADD);
					glBlendFunc(GL_ONE, GL_ONE);
					state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_STREAKS_PASS1, true);
					state.effect_blur_shader.bind();
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, pix_size);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_DIR, dir * (step_scale * 8.0f));
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_ATTEN, atten);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_CHROMATIC, streaks_chromatic);
					state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::GLOW_STREAK_AXES, float(num_axes));

					WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
					glBindTexture(GL_TEXTURE_2D, glow_streak_scratch.color);
					glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[1].sizes[streak_mip].fbo);
					_copy_screen();
					state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_STREAKS_PASS1, false);
				}
			}

			glDisable(GL_BLEND);
		}

		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);
	}

	bool lf_enabled = false;
	float lf_intensity = 0.0f;
	float lf_threshold = 1.5f;
	int lf_ghosts = 4;
	float lf_dispersal = 0.35f;
	float lf_halo_width = 0.45f;
	float lf_halo_intensity = 1.0f;
	float lf_chromatic = 0.5f;
	Color lf_color(1.0f, 1.0f, 1.0f);

	if (env) {
		godot_env_get_lens_flare(
				env->self_id,
				lf_enabled,
				lf_intensity,
				lf_threshold,
				lf_ghosts,
				lf_dispersal,
				lf_halo_width,
				lf_halo_intensity,
				lf_chromatic,
				lf_color);
		lf_enabled = lf_enabled && lf_intensity > 0.001f && (lf_ghosts > 0 || lf_halo_intensity > 0.001f);
	}

	if (lf_enabled) {
		int lf_w = MAX(1, storage->frame.current_rt->width / 4);
		int lf_h = MAX(1, storage->frame.current_rt->height / 4);

		if (lens_flare_buffers.fbo[0] == 0 || lens_flare_buffers.width != lf_w || lens_flare_buffers.height != lf_h) {
			for (int k = 0; k < 2; k++) {
				if (lens_flare_buffers.color[k]) {
					glDeleteTextures(1, &lens_flare_buffers.color[k]);
					lens_flare_buffers.color[k] = 0;
				}
				if (lens_flare_buffers.fbo[k]) {
					glDeleteFramebuffers(1, &lens_flare_buffers.fbo[k]);
					lens_flare_buffers.fbo[k] = 0;
				}
				glGenFramebuffers(1, &lens_flare_buffers.fbo[k]);
				glGenTextures(1, &lens_flare_buffers.color[k]);
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, lens_flare_buffers.color[k]);
				GLenum internal_fmt = storage->config.framebuffer_half_float_supported ? GL_RGBA16F : GL_RGBA8;
				GLenum pixel_type = storage->config.framebuffer_half_float_supported ? GL_HALF_FLOAT : GL_UNSIGNED_BYTE;
				glTexImage2D(GL_TEXTURE_2D, 0, internal_fmt, lf_w, lf_h, 0, GL_RGBA, pixel_type, nullptr);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
				glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
				glBindFramebuffer(GL_FRAMEBUFFER, lens_flare_buffers.fbo[k]);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lens_flare_buffers.color[k], 0);
			}
			lens_flare_buffers.width = lf_w;
			lens_flare_buffers.height = lf_h;
		}

		Vector2 lf_pix(1.0f / lf_w, 1.0f / lf_h);
		glViewport(0, 0, lf_w, lf_h);
		glDisable(GL_BLEND);

		// Pass 0: Downsample + soft threshold + exposure + border fade -> buffers[0]
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_THRESHOLD, true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_USE_AUTO_EXPOSURE, env->auto_exposure);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, lf_pix);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::EXPOSURE, env->tone_mapper_exposure);
		if (env->auto_exposure) {
			state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::AUTO_EXPOSURE_GREY, env->auto_exposure_grey);
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->exposure.color);
		}
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_THRESHOLD_VALUE, lf_threshold);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, composite_from);
		glBindFramebuffer(GL_FRAMEBUFFER, lens_flare_buffers.fbo[0]);
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_THRESHOLD, false);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::GLOW_USE_AUTO_EXPOSURE, false);

		// Pass 1: 9-tap tent blur -> buffers[1]
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_BLUR, true);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, lf_pix);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, lens_flare_buffers.color[0]);
		glBindFramebuffer(GL_FRAMEBUFFER, lens_flare_buffers.fbo[1]);
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_BLUR, false);

		// Pass 2: Ghosts + chromatic halo -> buffers[0]
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_GENERATE, true);
		state.effect_blur_shader.bind();
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::PIXEL_SIZE, lf_pix);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_GHOSTS, lf_ghosts);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_DISPERSAL, lf_dispersal);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_HALO_WIDTH, lf_halo_width);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_HALO_INTENSITY, lf_halo_intensity);
		state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LENS_FLARE_CHROMATIC, lf_chromatic);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, lens_flare_buffers.color[1]);
		glBindFramebuffer(GL_FRAMEBUFFER, lens_flare_buffers.fbo[0]);
		_copy_screen(true);
		state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::LENS_FLARE_GENERATE, false);

		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);
	}

	if (storage->frame.current_rt->external.fbo != 0) {
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->external.fbo);
	} else {
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->fbo);
	}

	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, composite_from);
	if (env) {
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_FILMIC_TONEMAPPER, env->tone_mapper == VS::ENV_TONE_MAPPER_FILMIC);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_ACES_TONEMAPPER, env->tone_mapper == VS::ENV_TONE_MAPPER_ACES);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_ACES_FITTED_TONEMAPPER, env->tone_mapper == VS::ENV_TONE_MAPPER_ACES_FITTED);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_REINHARD_TONEMAPPER, env->tone_mapper == VS::ENV_TONE_MAPPER_REINHARD);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_AUTO_EXPOSURE, env->auto_exposure);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_FILTER_BICUBIC, env->glow_bicubic_upscale);
	}

	state.tonemap_shader.set_conditional(TonemapShaderGLES3::KEEP_3D_LINEAR, storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR]);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_FXAA, storage->frame.current_rt->use_fxaa);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_DEBANDING, storage->frame.current_rt->use_debanding);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_SHARPENING, storage->frame.current_rt->sharpen_intensity >= 0.001);

	if (env && (max_glow_level >= 0 || streaks_enabled)) {
		for (int i = 0; i < (max_glow_level + 1); i++) {
			if (glow_mask & (1 << i)) {
				if (i == 0) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL1, true);
				}
				if (i == 1) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL2, true);
				}
				if (i == 2) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL3, true);
				}
				if (i == 3) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL4, true);
				}
				if (i == 4) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL5, true);
				}
				if (i == 5) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL6, true);
				}
				if (i == 6) {
					state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL7, true);
				}
			}
		}

		if (streaks_enabled) {
			state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_STREAKS, true);
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE5);
			glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[1].color);
		}

		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_SCREEN, env->glow_blend_mode == VS::GLOW_BLEND_MODE_SCREEN);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_SOFTLIGHT, env->glow_blend_mode == VS::GLOW_BLEND_MODE_SOFTLIGHT);
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_REPLACE, env->glow_blend_mode == VS::GLOW_BLEND_MODE_REPLACE);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
	}

	if (env && env->adjustments_enabled) {
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_BCS, true);
		RasterizerStorageGLES3::Texture *tex = storage->texture_owner.getornull(env->color_correction);
		if (tex) {
			state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_COLOR_CORRECTION, true);
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE4);
			glBindTexture(tex->target, tex->tex_id);
		}
	}

	if (lf_enabled) {
		state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_LENS_FLARE, true);
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE6);
		glBindTexture(GL_TEXTURE_2D, lens_flare_buffers.color[0]);
	}

	state.tonemap_shader.set_conditional(TonemapShaderGLES3::DISABLE_ALPHA, !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::V_FLIP, storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_VFLIP]);
	state.tonemap_shader.bind();

	if (env) {
		state.tonemap_shader.set_uniform(TonemapShaderGLES3::EXPOSURE, env->tone_mapper_exposure);
		state.tonemap_shader.set_uniform(TonemapShaderGLES3::WHITE, env->tone_mapper_exposure_white);

		if (max_glow_level >= 0 || streaks_enabled) {
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::GLOW_INTENSITY, env->glow_intensity);
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::GLOW_MAP_STRENGTH, env->glow_map_strength);

			if (streaks_enabled) {
				Color linear_streak_col = streaks_color.to_linear();
				int streak_mip = MIN(1, storage->frame.current_rt->effects.mip_maps[1].sizes.size() - 1);
				state.tonemap_shader.set_uniform(TonemapShaderGLES3::GLOW_STREAKS_INTENSITY, streaks_intensity);
				state.tonemap_shader.set_uniform(TonemapShaderGLES3::GLOW_STREAKS_COLOR, Vector3(linear_streak_col.r, linear_streak_col.g, linear_streak_col.b));
				state.tonemap_shader.set_uniform(TonemapShaderGLES3::GLOW_STREAKS_LOD, float(MAX(0, streak_mip)));
			}

			RasterizerStorageGLES3::Texture *tex = storage->texture_owner.getornull(env->glow_map);
			if (tex) {
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE3);
				glBindTexture(tex->target, tex->tex_id);
			}

			int ss[2] = {
				storage->frame.current_rt->width,
				storage->frame.current_rt->height,
			};
			glUniform2iv(state.tonemap_shader.get_uniform(TonemapShaderGLES3::GLOW_TEXTURE_SIZE), 1, ss);
		}

		if (env->auto_exposure) {
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->exposure.color);
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::AUTO_EXPOSURE_GREY, env->auto_exposure_grey);
		}

		if (lf_enabled) {
			Color linear_lf_col = lf_color.to_linear();
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::LENS_FLARE_INTENSITY, lf_intensity);
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::LENS_FLARE_COLOR, Vector3(linear_lf_col.r, linear_lf_col.g, linear_lf_col.b));
		}

		if (env->adjustments_enabled) {
			state.tonemap_shader.set_uniform(TonemapShaderGLES3::BCS, Vector3(env->adjustments_brightness, env->adjustments_contrast, env->adjustments_saturation));
		}
	} else {
		// No environment, so no exposure.
		state.tonemap_shader.set_uniform(TonemapShaderGLES3::EXPOSURE, 1.0);
	}

	if (storage->frame.current_rt->use_fxaa) {
		state.tonemap_shader.set_uniform(TonemapShaderGLES3::PIXEL_SIZE, Vector2(1.0 / storage->frame.current_rt->width, 1.0 / storage->frame.current_rt->height));
	}

	if (storage->frame.current_rt->sharpen_intensity >= 0.001) {
		state.tonemap_shader.set_uniform(TonemapShaderGLES3::SHARPEN_INTENSITY, storage->frame.current_rt->sharpen_intensity);
	}

	_copy_screen(true, true);

	//turn off everything used
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_FXAA, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_DEBANDING, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_SHARPENING, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_AUTO_EXPOSURE, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_FILMIC_TONEMAPPER, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_ACES_TONEMAPPER, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_ACES_FITTED_TONEMAPPER, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_REINHARD_TONEMAPPER, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL1, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL2, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL3, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL4, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL5, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL6, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_LEVEL7, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_STREAKS, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_REPLACE, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_LENS_FLARE, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_SCREEN, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_SOFTLIGHT, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_GLOW_FILTER_BICUBIC, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_BCS, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::USE_COLOR_CORRECTION, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::V_FLIP, false);
	state.tonemap_shader.set_conditional(TonemapShaderGLES3::DISABLE_ALPHA, false);
}

bool RasterizerSceneGLES3::_element_needs_directional_add(RenderList::Element *e) {
	// return whether this element should take part in directional add
	if (e->sort_key & SORT_KEY_UNSHADED_FLAG) {
		return false;
	}

	for (int i = 0; i < state.directional_light_count; i++) {
		LightInstance *l = directional_lights[i];
		// any unbaked and unculled light?
		if (e->instance->baked_light && l->light_ptr->bake_mode == VS::LightBakeMode::LIGHT_BAKE_ALL) {
			continue;
		}
		if ((e->instance->layer_mask & l->light_ptr->cull_mask) == 0) {
			continue;
		}
		return true;
	}
	return false; // no visible unbaked light
}

void RasterizerSceneGLES3::render_scene(const Transform &p_cam_transform, const CameraMatrix &p_cam_projection, const int p_eye, bool p_cam_ortogonal, InstanceBase **p_cull_result, int p_cull_count, RID *p_light_cull_result, int p_light_cull_count, RID *p_reflection_probe_cull_result, int p_reflection_probe_cull_count, RID p_environment, RID p_shadow_atlas, RID p_reflection_atlas, RID p_reflection_probe, int p_reflection_probe_pass) {
	//first of all, make a new render pass
	render_pass++;

	//fill up ubo

	storage->info.render.object_count += p_cull_count;

	Environment *env = environment_owner.getornull(p_environment);
	ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_shadow_atlas);
	ReflectionAtlas *reflection_atlas = reflection_atlas_owner.getornull(p_reflection_atlas);

	rts_active_for_scene = (!p_reflection_probe.is_valid() &&
			storage->frame.current_rt &&
			storage->frame.current_rt->buffers.active &&
			!storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT] &&
			!storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_NO_3D_EFFECTS] &&
			storage->frame.current_rt->render_mode != VS::VIEWPORT_RENDER_MODE_DEPTH_TEXTURE_ONLY &&
			state.debug_draw != VS::VIEWPORT_DEBUG_DRAW_OVERDRAW &&
			GL43RTShadows::get_singleton()->is_ready());
	rts_has_dir_light = false;
	rts_traced_dir_index = -1;
	rts_local_lights.clear();
	rts_result = GL43RTShadows::TraceResult();
	rts_cam_transform = p_cam_transform;
	rts_cam_projection = p_cam_projection;

	bool use_shadows = (shadow_atlas && shadow_atlas->size) || rts_active_for_scene;

	state.scene_shader.set_conditional(SceneShaderGLES3::USE_SHADOW, use_shadows);

	if (use_shadows) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 6);
		glBindTexture(GL_TEXTURE_2D, shadow_atlas->depth);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LESS);
		state.ubo_data.shadow_atlas_pixel_size[0] = 1.0 / shadow_atlas->size;
		state.ubo_data.shadow_atlas_pixel_size[1] = 1.0 / shadow_atlas->size;
	} else {
		if (storage->config.async_compilation_enabled) {
			// Avoid GL UB message id 131222 caused by shadow samplers not properly set up in the ubershader
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 6);
			glBindTexture(GL_TEXTURE_2D, storage->resources.depth_tex);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
		}
	}

	if (reflection_atlas && reflection_atlas->size) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 4);
		glBindTexture(GL_TEXTURE_2D, reflection_atlas->color);
	}

	if (p_reflection_probe.is_valid()) {
		state.ubo_data.reflection_multiplier = 0.0;
	} else {
		state.ubo_data.reflection_multiplier = 1.0;
	}

	state.ubo_data.subsurface_scatter_width = subsurface_scatter_size;

	state.ubo_data.z_offset = 0;
	state.ubo_data.z_slope_scale = 0;
	state.ubo_data.shadow_dual_paraboloid_render_side = 0;
	state.ubo_data.shadow_dual_paraboloid_render_zfar = 0;
	state.ubo_data.opaque_prepass_threshold = 0.99;

	if (storage->frame.current_rt) {
		int viewport_width_pixels = storage->frame.current_rt->width;
		int viewport_height_pixels = storage->frame.current_rt->height;

		state.ubo_data.viewport_size[0] = viewport_width_pixels;
		state.ubo_data.viewport_size[1] = viewport_height_pixels;

		state.ubo_data.screen_pixel_size[0] = 1.0 / viewport_width_pixels;
		state.ubo_data.screen_pixel_size[1] = 1.0 / viewport_height_pixels;
	}

	ScopedForceSyncShaderCompile sync_probe_shaders(p_reflection_probe.is_valid());

	_setup_environment(env, p_cam_projection, p_cam_transform, p_eye, p_reflection_probe.is_valid());

	/* DEPTH TEXTURE ONLY FAST PATH (Parity with render_shadow) */
	if (storage->frame.current_rt && storage->frame.current_rt->render_mode == VS::VIEWPORT_RENDER_MODE_DEPTH_TEXTURE_ONLY) {
		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;

		glDisable(GL_BLEND);
		glDisable(GL_DITHER);
		glEnable(GL_DEPTH_TEST);
		glDepthMask(GL_TRUE);
		glDepthFunc(GL_LEQUAL);
		glDisable(GL_SCISSOR_TEST);

		// 1. Render DIRECTLY into rt->fbo (which owns the depth texture).
		// Never render to buffers.fbo to avoid the 64MB glBlitFramebuffer copy.
		glBindFramebuffer(GL_FRAMEBUFFER, rt->fbo);
		glDrawBuffers(0, nullptr);

		glViewport(0, 0, rt->width, rt->height);

		glColorMask(0, 0, 0, 0);
		glClearDepth(1.0f);
		glClear(GL_DEPTH_BUFFER_BIT);

		render_list.clear();
		_fill_render_list(p_cull_result, p_cull_count, true, false);

		// 2. Front-to-back depth sorting (identical to shadowmaps).
		// Enables peak hardware Hi-Z occlusion culling.
		render_list.sort_by_depth(false);

		state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, true);
		_render_list(render_list.elements, render_list.element_count, p_cam_transform, p_cam_projection, nullptr, false, false, true, false, false);
		state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, false);

		glColorMask(1, 1, 1, 1);

		// Restore default draw buffer for canvas/GUI passes
		GLenum db = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &db);

		// Texture was rendered directly; mark as ready so no further blits occur
		state.prepared_depth_texture = true;

		return;
	}

	_init_projector_array();
	if (projector_array) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 11);
		glBindTexture(GL_TEXTURE_2D_ARRAY, projector_array);
	}

	bool fb_cleared = false;

	glDepthFunc(GL_LEQUAL);

	state.used_contact_shadows = false;
	state.prepared_depth_texture = false;
	state.bound_depth_texture = false;

	for (int i = 0; i < p_light_cull_count; i++) {
		ERR_BREAK(i >= render_list.max_lights);

		LightInstance *li = light_instance_owner.getptr(p_light_cull_result[i]);
		if (li->light_ptr->param[VS::LIGHT_PARAM_CONTACT_SHADOW_SIZE] > CMP_EPSILON) {
			state.used_contact_shadows = true;
		}
	}

	// Do depth prepass if it's explicitly enabled
	bool use_depth_prepass = storage->config.use_depth_prepass;

	// If contact shadows or ray-traced shadows are used then we need to do depth prepass even if it's otherwise disabled
	use_depth_prepass = use_depth_prepass || state.used_contact_shadows || rts_active_for_scene;

	// Never do depth prepass if effects are disabled or if we render overdraws
	use_depth_prepass = use_depth_prepass && storage->frame.current_rt && !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_NO_3D_EFFECTS];
	use_depth_prepass = use_depth_prepass && state.debug_draw != VS::VIEWPORT_DEBUG_DRAW_OVERDRAW;

	if (use_depth_prepass) {
		//pre z pass

		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);
		glEnable(GL_DEPTH_TEST);
		glDisable(GL_SCISSOR_TEST);
		glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
		glDrawBuffers(0, nullptr);

		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);

		glColorMask(0, 0, 0, 0);
		glClearDepth(1.0f);
		glClear(GL_DEPTH_BUFFER_BIT);

		render_list.clear();
		_fill_render_list(p_cull_result, p_cull_count, true, false);
		render_list.sort_by_key(false);
		state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, true);
		_render_list(render_list.elements, render_list.element_count, p_cam_transform, p_cam_projection, nullptr, false, false, true, false, false);
		state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, false);

		glColorMask(1, 1, 1, 1);

		if (state.used_contact_shadows || rts_active_for_scene) {
			_prepare_depth_texture();
			if (state.used_contact_shadows) {
				_bind_depth_texture();
			}
		}

		fb_cleared = true;
		render_pass++;
		state.used_depth_prepass = true;
	} else {
		state.used_depth_prepass = false;
	}

	_setup_lights(p_light_cull_result, p_light_cull_count, p_cam_transform.affine_inverse(), p_cam_projection, p_shadow_atlas);
	_setup_reflections(p_reflection_probe_cull_result, p_reflection_probe_cull_count, p_cam_transform.affine_inverse(), p_cam_projection, p_reflection_atlas, env);

	bool use_mrt = false;

	render_list.clear();
	_fill_render_list(p_cull_result, p_cull_count, false, false);
	//

	glEnable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_SCISSOR_TEST);

	//rendering to a probe cubemap side
	ReflectionProbeInstance *probe = reflection_probe_instance_owner.getornull(p_reflection_probe);
	GLuint current_fbo;

	if (probe) {
		ReflectionAtlas *ref_atlas = reflection_atlas_owner.getptr(probe->atlas);
		ERR_FAIL_COND(!ref_atlas);

		int target_size = ref_atlas->size / ref_atlas->subdiv;

		int cubemap_index = reflection_cubemaps.size() - 1;

		for (int i = reflection_cubemaps.size() - 1; i >= 0; i--) {
			//find appropriate cubemap to render to
			if (reflection_cubemaps[i].size > target_size * 2) {
				break;
			}

			cubemap_index = i;
		}

		current_fbo = reflection_cubemaps[cubemap_index].fbo_id[p_reflection_probe_pass];
		use_mrt = false;
		state.scene_shader.set_conditional(SceneShaderGLES3::USE_MULTIPLE_RENDER_TARGETS, false);

		glViewport(0, 0, reflection_cubemaps[cubemap_index].size, reflection_cubemaps[cubemap_index].size);
		glBindFramebuffer(GL_FRAMEBUFFER, current_fbo);

	} else {
		use_mrt = env && (state.used_sss || env->ssao_enabled || env->ssr_enabled || env->dof_blur_far_enabled || env->dof_blur_near_enabled);
		use_mrt = use_mrt || storage->frame.current_rt->expose_gbuffer;
		use_mrt = use_mrt || state.used_custom_pass; // <--- FORCE MRT PIPELINE IF THE CUSTOM PASS IS DETECTED!

		//effects disabled and transparency also prevent using MRTs
		use_mrt = use_mrt && !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT];
		use_mrt = use_mrt && !storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_NO_3D_EFFECTS];
		use_mrt = use_mrt && state.debug_draw != VS::VIEWPORT_DEBUG_DRAW_OVERDRAW;
		use_mrt = use_mrt && (!env || (env->bg_mode != VS::ENV_BG_KEEP && env->bg_mode != VS::ENV_BG_CANVAS));

		glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);

		if (use_mrt) {
			current_fbo = storage->frame.current_rt->buffers.fbo;

			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_MULTIPLE_RENDER_TARGETS, true);

			Vector<GLenum> draw_buffers;
			draw_buffers.push_back(GL_COLOR_ATTACHMENT0);
			draw_buffers.push_back(GL_COLOR_ATTACHMENT1);
			draw_buffers.push_back(GL_COLOR_ATTACHMENT2);
			if (state.used_sss) {
				draw_buffers.push_back(GL_COLOR_ATTACHMENT3);
			} else {
				draw_buffers.push_back(GL_NONE); // Keeps array index synced
			}
			draw_buffers.push_back(GL_COLOR_ATTACHMENT4);
			draw_buffers.push_back(GL_COLOR_ATTACHMENT5);
			draw_buffers.push_back(GL_COLOR_ATTACHMENT6);
			glDrawBuffers(draw_buffers.size(), draw_buffers.ptr());

			Color black(0, 0, 0, 0);
			glClearBufferfv(GL_COLOR, 1, black.components); // specular
			glClearBufferfv(GL_COLOR, 2, black.components); // normal metal rough
			if (state.used_sss) {
				glClearBufferfv(GL_COLOR, 3, black.components); // normal metal rough
			}
			glClearBufferfv(GL_COLOR, 4, black.components);
			glClearBufferfv(GL_COLOR, 5, black.components);
			glClearBufferfv(GL_COLOR, 6, black.components);

		} else {
			if (storage->frame.current_rt->buffers.active) {
				current_fbo = storage->frame.current_rt->buffers.fbo;
			} else {
				if (storage->frame.current_rt->effects.mip_maps[0].sizes.size() == 0) {
					ERR_PRINT_ONCE("Can't use canvas background mode in a render target configured without sampling");
					return;
				}
				current_fbo = storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo;
			}

			glBindFramebuffer(GL_FRAMEBUFFER, current_fbo);
			state.scene_shader.set_conditional(SceneShaderGLES3::USE_MULTIPLE_RENDER_TARGETS, false);

			Vector<GLenum> draw_buffers;
			draw_buffers.push_back(GL_COLOR_ATTACHMENT0);
			glDrawBuffers(draw_buffers.size(), draw_buffers.ptr());
		}
	}

	if (!fb_cleared) {
		glClearDepth(1.0f);
		glClear(GL_DEPTH_BUFFER_BIT);
	}

	Color clear_color(0, 0, 0, 0);

	RasterizerStorageGLES3::Sky *sky = nullptr;
	Ref<CameraFeed> feed;

	if (state.debug_draw == VS::VIEWPORT_DEBUG_DRAW_OVERDRAW) {
		clear_color = Color(0, 0, 0, 0);
		storage->frame.clear_request = false;
	} else if (!probe && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
		clear_color = Color(0, 0, 0, 0);
		storage->frame.clear_request = false;

	} else if (!env || env->bg_mode == VS::ENV_BG_CLEAR_COLOR) {
		if (storage->frame.clear_request) {
			clear_color = storage->frame.clear_request_color.to_linear();
			storage->frame.clear_request = false;
		}

	} else if (env->bg_mode == VS::ENV_BG_CANVAS) {
		clear_color = env->bg_color.to_linear();
		storage->frame.clear_request = false;
	} else if (env->bg_mode == VS::ENV_BG_COLOR) {
		clear_color = env->bg_color.to_linear();
		storage->frame.clear_request = false;
	} else if (env->bg_mode == VS::ENV_BG_SKY) {
		storage->frame.clear_request = false;

	} else if (env->bg_mode == VS::ENV_BG_COLOR_SKY) {
		clear_color = env->bg_color.to_linear();
		storage->frame.clear_request = false;

	} else if (env->bg_mode == VS::ENV_BG_CAMERA_FEED) {
		feed = CameraServer::get_singleton()->get_feed_by_id(env->camera_feed_id);
		storage->frame.clear_request = false;
	} else {
		storage->frame.clear_request = false;
	}

	if (!env || env->bg_mode != VS::ENV_BG_KEEP) {
		glClearBufferfv(GL_COLOR, 0, clear_color.components); // specular
	}

	VS::EnvironmentBG bg_mode = (!env || (probe && env->bg_mode == VS::ENV_BG_CANVAS)) ? VS::ENV_BG_CLEAR_COLOR : env->bg_mode; //if no environment, or canvas while rendering a probe (invalid use case), use color.

	if (env) {
		switch (bg_mode) {
			case VS::ENV_BG_COLOR_SKY:
			case VS::ENV_BG_SKY:

				sky = storage->sky_owner.getornull(env->sky);

				break;
			case VS::ENV_BG_CANVAS:
				//copy canvas to 3d buffer and convert it to linear

				glDisable(GL_BLEND);
				glDepthMask(GL_FALSE);
				glDisable(GL_DEPTH_TEST);
				glDisable(GL_CULL_FACE);

				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->color);

				storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, true);

				storage->shaders.copy.set_conditional(CopyShaderGLES3::SRGB_TO_LINEAR, true);

				storage->shaders.copy.bind();

				_copy_screen(true, true);

				//turn off everything used
				storage->shaders.copy.set_conditional(CopyShaderGLES3::SRGB_TO_LINEAR, false);
				storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, false);

				//restore
				glEnable(GL_BLEND);
				glDepthMask(GL_TRUE);
				glEnable(GL_DEPTH_TEST);
				glEnable(GL_CULL_FACE);
				break;
			case VS::ENV_BG_CAMERA_FEED:
				if (feed.is_valid() && (feed->get_base_width() > 0) && (feed->get_base_height() > 0)) {
					// copy our camera feed to our background

					glDisable(GL_BLEND);
					glDepthMask(GL_FALSE);
					glDisable(GL_DEPTH_TEST);
					glDisable(GL_CULL_FACE);

					storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_DISPLAY_TRANSFORM, true);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, true);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::SRGB_TO_LINEAR, true);

					if (feed->get_datatype() == CameraFeed::FEED_RGB) {
						RID camera_RGBA = feed->get_texture(CameraServer::FEED_RGBA_IMAGE);

						VS::get_singleton()->texture_bind(camera_RGBA, 0);
					} else if (feed->get_datatype() == CameraFeed::FEED_YCBCR) {
						RID camera_YCbCr = feed->get_texture(CameraServer::FEED_YCBCR_IMAGE);

						VS::get_singleton()->texture_bind(camera_YCbCr, 0);

						storage->shaders.copy.set_conditional(CopyShaderGLES3::YCBCR_TO_SRGB, true);

					} else if (feed->get_datatype() == CameraFeed::FEED_YCBCR_SEP) {
						RID camera_Y = feed->get_texture(CameraServer::FEED_Y_IMAGE);
						RID camera_CbCr = feed->get_texture(CameraServer::FEED_CBCR_IMAGE);

						VS::get_singleton()->texture_bind(camera_Y, 0);
						VS::get_singleton()->texture_bind(camera_CbCr, 1);

						storage->shaders.copy.set_conditional(CopyShaderGLES3::SEP_CBCR_TEXTURE, true);
						storage->shaders.copy.set_conditional(CopyShaderGLES3::YCBCR_TO_SRGB, true);
					};

					storage->shaders.copy.bind();
					storage->shaders.copy.set_uniform(CopyShaderGLES3::DISPLAY_TRANSFORM, feed->get_transform());

					_copy_screen(true, true);

					//turn off everything used
					storage->shaders.copy.set_conditional(CopyShaderGLES3::USE_DISPLAY_TRANSFORM, false);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::DISABLE_ALPHA, false);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::SRGB_TO_LINEAR, false);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::SEP_CBCR_TEXTURE, false);
					storage->shaders.copy.set_conditional(CopyShaderGLES3::YCBCR_TO_SRGB, false);

					//restore
					glEnable(GL_BLEND);
					glDepthMask(GL_TRUE);
					glEnable(GL_DEPTH_TEST);
					glEnable(GL_CULL_FACE);
				} else {
					// don't have a feed, just show greenscreen :)
					clear_color = Color(0.0, 1.0, 0.0, 1.0);
				}
				break;
			default: {
			}
		}
	}

	if (probe && probe->probe_ptr->interior) {
		sky = nullptr; //for rendering probe interiors, radiance must not be used.
	}

	state.texscreen_copied = false;

	glBlendEquation(GL_FUNC_ADD);

	if (storage->frame.current_rt && storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT]) {
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_BLEND);
	} else {
		glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
		glDisable(GL_BLEND);
	}

	render_list.sort_by_key(false);

	if (state.directional_light_count == 0) {
		directional_light = nullptr;
		_run_rts_pass_and_bind(false);
		_render_list(render_list.elements, render_list.element_count, p_cam_transform, p_cam_projection, sky, false, false, false, false, use_shadows);
	} else {
		for (int i = 0; i < state.directional_light_count; i++) {
			directional_light = directional_lights[i];
			if (i > 0) {
				glEnable(GL_BLEND);
			}
			_setup_directional_light(i, p_cam_transform.affine_inverse(), use_shadows);
			if (i == 0) {
				_run_rts_pass_and_bind(false);
			}
			_render_list(render_list.elements, render_list.element_count, p_cam_transform, p_cam_projection, sky, false, false, false, i > 0, use_shadows);
		}
	}

	state.scene_shader.set_conditional(SceneShaderGLES3::USE_MULTIPLE_RENDER_TARGETS, false);

	if (use_mrt) {
		GLenum gldb = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &gldb);
	}

	if (env && env->bg_mode == VS::ENV_BG_SKY && (!storage->frame.current_rt || (!storage->frame.current_rt->flags[RasterizerStorage::RENDER_TARGET_TRANSPARENT] && state.debug_draw != VS::VIEWPORT_DEBUG_DRAW_OVERDRAW))) {
		/*
		if (use_mrt) {
			glBindFramebuffer(GL_FRAMEBUFFER,storage->frame.current_rt->buffers.fbo); //switch to alpha fbo for sky, only diffuse/ambient matters
		*/

		if (sky && sky->panorama.is_valid()) {
			_draw_sky(sky, p_cam_projection, p_cam_transform, false, env->sky_custom_fov, env->bg_energy, env->sky_orientation);
		}
	}

	//_render_list_forward(&alpha_render_list,camera_transform,camera_transform_inverse,camera_projection,false,fragment_lighting,true);
	//glColorMask(1,1,1,1);

	//state.scene_shader.set_conditional( SceneShaderGLES3::USE_FOG,false);

	// resolve buffers to textures before mid-processing
	if (use_mrt && storage->frame.current_rt->expose_gbuffer) {
		RID_Owner<RasterizerStorageGLES3::Texture> *texture_owner = &(storage->texture_owner);
		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;

		glBindFramebuffer(GL_FRAMEBUFFER, rt->fbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rt->fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, rt->buffers.fbo);

		GLenum gldb = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &gldb);

		// diffuse
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.diffuse_texture)->tex_id, 0);
		glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);

		if (rt->buffers.effects_active) {

			// specular
			glReadBuffer(GL_COLOR_ATTACHMENT1);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.specular_texture)->tex_id, 0);
			glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);

			// normal roughness
			glReadBuffer(GL_COLOR_ATTACHMENT2);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.normal_texture)->tex_id, 0);
			glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);

			// subsurface
			glReadBuffer(GL_COLOR_ATTACHMENT3);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.sss_texture)->tex_id, 0);
			glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);
		}

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt->color, 0);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glBindFramebuffer(GL_FRAMEBUFFER, rt->buffers.fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}

	// Force blit the custom texture unconditionally so the shader can always read it
	if (use_mrt) {
		RID_Owner<RasterizerStorageGLES3::Texture> *texture_owner = &(storage->texture_owner);
		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;

		glBindFramebuffer(GL_FRAMEBUFFER, rt->fbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rt->fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, rt->buffers.fbo);

		GLenum gldb = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &gldb);

		glReadBuffer(GL_COLOR_ATTACHMENT4);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.custom_texture)->tex_id, 0);
		glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);

		glReadBuffer(GL_COLOR_ATTACHMENT5);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.material_id_texture)->tex_id, 0);
		glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

		glReadBuffer(GL_COLOR_ATTACHMENT6);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture_owner->getornull(rt->buffers.sln_texture)->tex_id, 0);
		glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt->color, 0);
		glReadBuffer(GL_COLOR_ATTACHMENT0);
		glBindFramebuffer(GL_FRAMEBUFFER, rt->buffers.fbo);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	}

	if (use_mrt) {
		_render_mrts(env, p_cam_projection);
	} else {
		// Here we have to do the blits/resolves that otherwise are done in the MRT rendering, in particular
		// - prepare screen texture for any geometry that uses a shader with screen texture
		// - prepare depth texture for any geometry that uses a shader with depth texture

		bool framebuffer_dirty = false;

		if (storage->frame.current_rt && storage->frame.current_rt->buffers.active && state.used_screen_texture) {
			glBindFramebuffer(GL_READ_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
			glReadBuffer(GL_COLOR_ATTACHMENT0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, storage->frame.current_rt->effects.mip_maps[0].sizes[0].fbo);
			glBlitFramebuffer(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, 0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
			_blur_effect_buffer();
			framebuffer_dirty = true;
		}

		if (storage->frame.current_rt && storage->frame.current_rt->buffers.active && state.used_depth_texture) {
			_prepare_depth_texture();
			framebuffer_dirty = true;
		}

		if (framebuffer_dirty) {
			// Restore framebuffer
			glBindFramebuffer(GL_FRAMEBUFFER, storage->frame.current_rt->buffers.fbo);
			glViewport(0, 0, storage->frame.current_rt->width, storage->frame.current_rt->height);
		}
	}

	if (!probe && storage->frame.current_rt && GL43EffectHelpers::has_scene_hooks(GL43EffectHelpers::HOOK_PRE_SCREEN_TEXTURE) && storage->frame.current_rt->effects.mip_maps[0].sizes.size() > 0) {
		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
		if (!use_mrt && rt->buffers.active && !state.used_screen_texture) {
			glBindFramebuffer(GL_READ_FRAMEBUFFER, rt->buffers.fbo);
			glReadBuffer(GL_COLOR_ATTACHMENT0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rt->effects.mip_maps[0].sizes[0].fbo);
			glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		}

		if (_run_gl43_scene_hooks(GL43EffectHelpers::HOOK_PRE_SCREEN_TEXTURE, p_cam_projection, rt->effects.mip_maps[0].color)) {
			if (state.used_screen_texture) {
				glDisable(GL_BLEND);
				glDepthMask(GL_FALSE);
				glDisable(GL_DEPTH_TEST);
				glDisable(GL_CULL_FACE);
				_blur_effect_buffer();
			}

			if (rt->buffers.active) {
				glDisable(GL_BLEND);
				glDepthMask(GL_FALSE);
				glDisable(GL_DEPTH_TEST);
				glDisable(GL_CULL_FACE);
				state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, true);
				state.effect_blur_shader.bind();
				state.effect_blur_shader.set_uniform(EffectBlurShaderGLES3::LOD, float(0));
				glBindFramebuffer(GL_FRAMEBUFFER, rt->buffers.fbo);
				GLuint db = GL_COLOR_ATTACHMENT0;
				glDrawBuffers(1, &db);
				glViewport(0, 0, rt->width, rt->height);
				WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
				glBindTexture(GL_TEXTURE_2D, rt->effects.mip_maps[0].color);
				_copy_screen(true);
				state.effect_blur_shader.set_conditional(EffectBlurShaderGLES3::SIMPLE_COPY, false);
			} else {
				glBindFramebuffer(GL_FRAMEBUFFER, rt->effects.mip_maps[0].sizes[0].fbo);
				glViewport(0, 0, rt->width, rt->height);
			}
		}
	}

	if (storage->frame.current_rt && state.used_depth_texture && storage->frame.current_rt->buffers.active) {
		_bind_depth_texture();
	}

	if (storage->frame.current_rt && state.used_screen_texture && storage->frame.current_rt->buffers.active) {
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 8);
		glBindTexture(GL_TEXTURE_2D, storage->frame.current_rt->effects.mip_maps[0].color);
	}

	if (storage->frame.current_rt && storage->frame.current_rt->buffers.active) {
		if (state.used_custom_texture && storage->frame.current_rt->buffers.custom_texture.is_valid()) {
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 12);
			RasterizerStorageGLES3::Texture *custom_tex = storage->texture_owner.getornull(storage->frame.current_rt->buffers.custom_texture);
			if (custom_tex) {
				glBindTexture(GL_TEXTURE_2D, custom_tex->tex_id);
			}
		}

		if (state.used_sln_texture && storage->frame.current_rt->buffers.sln_texture.is_valid()) {
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 13);
			RasterizerStorageGLES3::Texture *sln_tex = storage->texture_owner.getornull(storage->frame.current_rt->buffers.sln_texture);
			if (sln_tex) {
				glBindTexture(GL_TEXTURE_2D, sln_tex->tex_id);
			}
		}
	}

	glEnable(GL_BLEND);
	glDepthMask(GL_TRUE);
	glEnable(GL_DEPTH_TEST);
	glDisable(GL_SCISSOR_TEST);

	render_list.sort_by_reverse_depth_and_priority(true);

	if (state.directional_light_count <= 1) {
		if (state.directional_light_count == 1) {
			directional_light = directional_lights[0];
			_setup_directional_light(0, p_cam_transform.affine_inverse(), use_shadows);
		} else {
			directional_light = nullptr;
		}
		_render_list(&render_list.elements[render_list.max_elements - render_list.alpha_element_count], render_list.alpha_element_count, p_cam_transform, p_cam_projection, sky, false, true, false, false, use_shadows);
	} else {
		// special handling for multiple directional lights

		// first chunk_start
		int chunk_split = render_list.max_elements - render_list.alpha_element_count;

		while (chunk_split < render_list.max_elements) {
			int chunk_start = chunk_split;
			bool first = true;
			bool chunk_directional_add = false;
			uint32_t chunk_priority = 0;

			// determine chunk end
			for (; chunk_split < render_list.max_elements; chunk_split++) {
				bool directional_add = _element_needs_directional_add(render_list.elements[chunk_split]);
				uint32_t priority = uint32_t(render_list.elements[chunk_split]->sort_key >> RenderList::SORT_KEY_PRIORITY_SHIFT);
				if (first) {
					chunk_directional_add = directional_add;
					chunk_priority = priority;
					first = false;
				}
				if ((directional_add != chunk_directional_add) || (priority != chunk_priority)) {
					break;
				}
			}

			if (chunk_directional_add) {
				for (int i = 0; i < state.directional_light_count; i++) {
					directional_light = directional_lights[i];
					_setup_directional_light(i, p_cam_transform.affine_inverse(), use_shadows);
					_render_list(&render_list.elements[chunk_start], chunk_split - chunk_start, p_cam_transform, p_cam_projection, sky, false, true, false, i > 0, use_shadows);
				}
			} else {
				directional_light = nullptr;
				_render_list(&render_list.elements[chunk_start], chunk_split - chunk_start, p_cam_transform, p_cam_projection, sky, false, true, false, false, use_shadows);
			}
		}
	}

	if (probe) {
		//rendering a probe, do no more!
		return;
	}

	bool pre_post_resolved = false;
	if (storage->frame.current_rt && GL43EffectHelpers::has_scene_hooks(GL43EffectHelpers::HOOK_PRE_POST_PROCESS) && storage->frame.current_rt->effects.mip_maps[0].sizes.size() > 0) {
		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
		if (rt->buffers.active) {
			glBindFramebuffer(GL_READ_FRAMEBUFFER, rt->buffers.fbo);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rt->effects.mip_maps[0].sizes[0].fbo);
			glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		}
		pre_post_resolved = _run_gl43_scene_hooks(GL43EffectHelpers::HOOK_PRE_POST_PROCESS, p_cam_projection, rt->effects.mip_maps[0].color);
	}

	if (env && (env->dof_blur_far_enabled || env->dof_blur_near_enabled) && storage->frame.current_rt && storage->frame.current_rt->buffers.active) {
		_prepare_depth_texture();
	}
	_post_process(env, p_cam_projection, pre_post_resolved);

	// Evict stale tessellation feedback buffers for deleted/culled meshes
	if ((storage->frame.count % 60ULL) == 0 && !s_tess_feedback_cache.empty()) {
		Vector<TessFeedbackKey> to_erase;
		for (Map<TessFeedbackKey, TessFeedbackRecord>::Element *E = s_tess_feedback_cache.front(); E; E = E->next()) {
			if (E->get().last_frame + 120ULL < storage->frame.count) {
				to_erase.push_back(E->key());
			}
		}
		if (!to_erase.empty()) {
			for (int k = 0; k < to_erase.size(); k++) {
				TessFeedbackRecord &rec = s_tess_feedback_cache[to_erase[k]];
				if (rec.main_vao) glDeleteVertexArrays(1, &rec.main_vao);
			}
			if (SharedGL43Context::get_singleton() && SharedGL43Context::get_singleton()->is_available()) {
				SharedGL43Context::ScopedScope gl43;
				if (gl43.is_active()) {
					for (int k = 0; k < to_erase.size(); k++) {
						TessFeedbackRecord &rec = s_tess_feedback_cache[to_erase[k]];
						if (rec.tf_id) {
							uint32_t id = (uint32_t)rec.tf_id;
							SharedGL43Context::get_singleton()->delete_transform_feedbacks(1, &id);
						}
						if (rec.tf_vbo) glDeleteBuffers(1, &rec.tf_vbo);
						if (rec.gl43_vao) glDeleteVertexArrays(1, &rec.gl43_vao);
						if (rec.query_id) glDeleteQueries(1, &rec.query_id);
					}
				}
			}
			for (int k = 0; k < to_erase.size(); k++) {
				s_tess_feedback_cache.erase(to_erase[k]);
			}
		}
	}

	// Force the depth texture to be updated
	state.prepared_depth_texture = false;
	_prepare_depth_texture();

	// --- FINAL SCREEN HIJACK DIAGNOSTIC ---
// 	if (use_mrt) {
// 		RID_Owner<RasterizerStorageGLES3::Texture> *texture_owner = &(storage->texture_owner);
// 		RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
//
// 		glBindFramebuffer(GL_FRAMEBUFFER, rt->fbo);
// 		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, rt->fbo);
// 		glBindFramebuffer(GL_READ_FRAMEBUFFER, rt->buffers.fbo);
//
// 		GLenum gldb = GL_COLOR_ATTACHMENT0;
// 		glDrawBuffers(1, &gldb);
//
// 		glReadBuffer(GL_COLOR_ATTACHMENT4);
// 		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt->color, 0);
// 		glBlitFramebuffer(0, 0, rt->width, rt->height, 0, 0, rt->width, rt->height, GL_COLOR_BUFFER_BIT, GL_LINEAR);
//
// 		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rt->color, 0);
// 		glReadBuffer(GL_COLOR_ATTACHMENT0);
// 		glBindFramebuffer(GL_FRAMEBUFFER, rt->buffers.fbo);
// 		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
// 		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
// 	}

	// Needed only for debugging
	/*	if (shadow_atlas && storage->frame.current_rt) {

		//_copy_texture_to_front_buffer(shadow_atlas->depth);
		storage->canvas->canvas_begin();
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, shadow_atlas->depth);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
		storage->canvas->draw_generic_textured_rect(Rect2(0, 0, storage->frame.current_rt->width / 2, storage->frame.current_rt->height / 2), Rect2(0, 0, 1, 1));
	}

	if (storage->frame.current_rt) {

		//_copy_texture_to_front_buffer(shadow_atlas->depth);
		storage->canvas->canvas_begin();
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, exposure_shrink[4].color);
		//glBindTexture(GL_TEXTURE_2D,storage->frame.current_rt->exposure.color);
		storage->canvas->draw_generic_textured_rect(Rect2(0, 0, storage->frame.current_rt->width / 16, storage->frame.current_rt->height / 16), Rect2(0, 0, 1, 1));
	}

	if (reflection_atlas && storage->frame.current_rt) {

		//_copy_texture_to_front_buffer(shadow_atlas->depth);
		storage->canvas->canvas_begin();
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, reflection_atlas->color);
		storage->canvas->draw_generic_textured_rect(Rect2(0, 0, storage->frame.current_rt->width / 2, storage->frame.current_rt->height / 2), Rect2(0, 0, 1, 1));
	}

	if (directional_shadow.fbo) {

		//_copy_texture_to_front_buffer(shadow_atlas->depth);
		storage->canvas->canvas_begin();
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, directional_shadow.depth);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
		storage->canvas->draw_generic_textured_rect(Rect2(0, 0, storage->frame.current_rt->width / 2, storage->frame.current_rt->height / 2), Rect2(0, 0, 1, 1));
	}

	if ( env_radiance_tex) {

		//_copy_texture_to_front_buffer(shadow_atlas->depth);
		storage->canvas->canvas_begin();
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, env_radiance_tex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		storage->canvas->draw_generic_textured_rect(Rect2(0, 0, storage->frame.current_rt->width / 2, storage->frame.current_rt->height / 2), Rect2(0, 0, 1, 1));
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}*/
	//disable all stuff
}

void RasterizerSceneGLES3::render_shadow(RID p_light, RID p_shadow_atlas, int p_pass, InstanceBase **p_cull_result, int p_cull_count) {
	render_pass++;

	directional_light = nullptr;

	LightInstance *light_instance = light_instance_owner.getornull(p_light);
	ERR_FAIL_COND(!light_instance);
	RasterizerStorageGLES3::Light *light = storage->light_owner.getornull(light_instance->light);
	ERR_FAIL_COND(!light);

	uint32_t x, y, width, height;

	float dp_direction = 0.0;
	float zfar = 0;
	bool flip_facing = false;
	int custom_vp_size = 0;
	GLuint fbo;
	int current_cubemap = -1;
	float bias = 0;
	float normal_bias = 0;

	state.used_depth_prepass = false;

	CameraMatrix light_projection;
	Transform light_transform;

	if (light->type == VS::LIGHT_DIRECTIONAL) {
		//set pssm stuff
		if (light_instance->last_scene_shadow_pass != scene_pass) {
			//assign rect if unassigned
			light_instance->light_directional_index = directional_shadow.current_light;
			light_instance->last_scene_shadow_pass = scene_pass;
			directional_shadow.current_light++;

			if (directional_shadow.light_count == 1) {
				light_instance->directional_rect = Rect2(0, 0, directional_shadow.size, directional_shadow.size);
			} else if (directional_shadow.light_count == 2) {
				light_instance->directional_rect = Rect2(0, 0, directional_shadow.size, directional_shadow.size / 2);
				if (light_instance->light_directional_index == 1) {
					light_instance->directional_rect.position.y += light_instance->directional_rect.size.y;
				}
			} else { //3 and 4
				light_instance->directional_rect = Rect2(0, 0, directional_shadow.size / 2, directional_shadow.size / 2);
				if (light_instance->light_directional_index & 1) {
					light_instance->directional_rect.position.x += light_instance->directional_rect.size.x;
				}
				if (light_instance->light_directional_index / 2) {
					light_instance->directional_rect.position.y += light_instance->directional_rect.size.y;
				}
			}
		}

		light_projection = light_instance->shadow_transform[p_pass].camera;
		light_transform = light_instance->shadow_transform[p_pass].transform;

		x = light_instance->directional_rect.position.x;
		y = light_instance->directional_rect.position.y;
		width = light_instance->directional_rect.size.x;
		height = light_instance->directional_rect.size.y;

		if (light->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_3_SPLITS || light->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_4_SPLITS) {
			width /= 2;
			height /= 2;

			if (p_pass == 1) {
				x += width;
			} else if (p_pass == 2) {
				y += height;
			} else if (p_pass == 3) {
				x += width;
				y += height;
			}

		} else if (light->directional_shadow_mode == VS::LIGHT_DIRECTIONAL_SHADOW_PARALLEL_2_SPLITS) {
			height /= 2;

			if (p_pass == 0) {
			} else {
				y += height;
			}
		}

		float bias_mult = Math::lerp(1.0f, light_instance->shadow_transform[p_pass].bias_scale, light->param[VS::LIGHT_PARAM_SHADOW_BIAS_SPLIT_SCALE]);
		zfar = light->param[VS::LIGHT_PARAM_RANGE];
		bias = light->param[VS::LIGHT_PARAM_SHADOW_BIAS] * bias_mult;
		normal_bias = light->param[VS::LIGHT_PARAM_SHADOW_NORMAL_BIAS] * bias_mult;
		fbo = directional_shadow.fbo;

	} else {
		//set from shadow atlas

		ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_shadow_atlas);
		ERR_FAIL_COND(!shadow_atlas);
		ERR_FAIL_COND(!shadow_atlas->shadow_owners.has(p_light));

		fbo = shadow_atlas->fbo;

		uint32_t key = shadow_atlas->shadow_owners[p_light];

		uint32_t quadrant = (key >> ShadowAtlas::QUADRANT_SHIFT) & 0x3;
		uint32_t shadow = key & ShadowAtlas::SHADOW_INDEX_MASK;

		ERR_FAIL_INDEX((int)shadow, shadow_atlas->quadrants[quadrant].shadows.size());

		uint32_t quadrant_size = shadow_atlas->size >> 1;

		x = (quadrant & 1) * quadrant_size;
		y = (quadrant >> 1) * quadrant_size;

		uint32_t shadow_size = (quadrant_size / shadow_atlas->quadrants[quadrant].subdivision);
		x += (shadow % shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;
		y += (shadow / shadow_atlas->quadrants[quadrant].subdivision) * shadow_size;

		width = shadow_size;
		height = shadow_size;

		if (light->type == VS::LIGHT_OMNI) {
			if (light->omni_shadow_mode == VS::LIGHT_OMNI_SHADOW_CUBE) {
				int cubemap_index = shadow_cubemaps.size() - 1;

				for (int i = shadow_cubemaps.size() - 1; i >= 0; i--) {
					//find appropriate cubemap to render to
					if (shadow_cubemaps[i].size > shadow_size) {
						break;
					}

					cubemap_index = i;
				}

				fbo = shadow_cubemaps[cubemap_index].fbo_id[p_pass];
				light_projection = light_instance->shadow_transform[0].camera;
				light_transform = light_instance->shadow_transform[0].transform;
				custom_vp_size = shadow_cubemaps[cubemap_index].size;
				zfar = light->param[VS::LIGHT_PARAM_RANGE];

				current_cubemap = cubemap_index;

			} else {
				light_projection = light_instance->shadow_transform[0].camera;
				light_transform = light_instance->shadow_transform[0].transform;

				if (light->omni_shadow_detail == VS::LIGHT_OMNI_SHADOW_DETAIL_HORIZONTAL) {
					height /= 2;
					y += p_pass * height;
				} else {
					width /= 2;
					x += p_pass * width;
				}

				dp_direction = p_pass == 0 ? 1.0 : -1.0;
				flip_facing = (p_pass == 1);
				zfar = light->param[VS::LIGHT_PARAM_RANGE];
				bias = light->param[VS::LIGHT_PARAM_SHADOW_BIAS];

				state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH_DUAL_PARABOLOID, true);
			}

		} else if (light->type == VS::LIGHT_SPOT) {
			light_projection = light_instance->shadow_transform[0].camera;
			light_transform = light_instance->shadow_transform[0].transform;

			dp_direction = 1.0;
			flip_facing = false;
			zfar = light->param[VS::LIGHT_PARAM_RANGE];
			bias = light->param[VS::LIGHT_PARAM_SHADOW_BIAS];
			normal_bias = light->param[VS::LIGHT_PARAM_SHADOW_NORMAL_BIAS];
		}
	}

	render_list.clear();
	_fill_render_list(p_cull_result, p_cull_count, true, true);

	render_list.sort_by_depth(false); //shadow is front to back for performance

	glDisable(GL_BLEND);
	glDisable(GL_DITHER);
	glEnable(GL_DEPTH_TEST);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glDepthMask(true);
	glColorMask(0, 0, 0, 0);

	if (custom_vp_size) {
		glViewport(0, 0, custom_vp_size, custom_vp_size);
		glScissor(0, 0, custom_vp_size, custom_vp_size);

	} else {
		glViewport(x, y, width, height);
		glScissor(x, y, width, height);
	}

	glEnable(GL_SCISSOR_TEST);
	glClearDepth(1.0f);
	glClear(GL_DEPTH_BUFFER_BIT);
	glDisable(GL_SCISSOR_TEST);

	state.ubo_data.z_offset = bias;
	state.ubo_data.z_slope_scale = normal_bias;
	state.ubo_data.shadow_dual_paraboloid_render_side = dp_direction;
	state.ubo_data.shadow_dual_paraboloid_render_zfar = zfar;
	state.ubo_data.opaque_prepass_threshold = 0.1;

	if (storage->config.async_compilation_enabled) {
		// Avoid GL UB message id 131222 caused by shadow samplers not properly set up in the ubershader
		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 6);
		glBindTexture(GL_TEXTURE_2D, storage->resources.depth_tex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, (shadow_filter_mode == SHADOW_FILTER_PCSS) ? GL_NONE : GL_COMPARE_REF_TO_TEXTURE);
	}

	_setup_environment(nullptr, light_projection, light_transform);

	state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, true);

	if (light->reverse_cull) {
		flip_facing = !flip_facing;
	}
	_render_list(render_list.elements, render_list.element_count, light_transform, light_projection, nullptr, flip_facing, false, true, false, false);

	state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH, false);
	state.scene_shader.set_conditional(SceneShaderGLES3::RENDER_DEPTH_DUAL_PARABOLOID, false);

	if (light->type == VS::LIGHT_OMNI && light->omni_shadow_mode == VS::LIGHT_OMNI_SHADOW_CUBE && p_pass == 5) {
		//convert the chosen cubemap to dual paraboloid!

		ShadowAtlas *shadow_atlas = shadow_atlas_owner.getornull(p_shadow_atlas);

		glBindFramebuffer(GL_FRAMEBUFFER, shadow_atlas->fbo);
		state.cube_to_dp_shader.bind();

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_CUBE_MAP, shadow_cubemaps[current_cubemap].cubemap);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_COMPARE_MODE, GL_NONE);
		glDisable(GL_CULL_FACE);

		for (int i = 0; i < 2; i++) {
			state.cube_to_dp_shader.set_uniform(CubeToDpShaderGLES3::Z_FLIP, i == 1);
			state.cube_to_dp_shader.set_uniform(CubeToDpShaderGLES3::Z_NEAR, light_projection.get_z_near());
			state.cube_to_dp_shader.set_uniform(CubeToDpShaderGLES3::Z_FAR, light_projection.get_z_far());
			state.cube_to_dp_shader.set_uniform(CubeToDpShaderGLES3::BIAS, light->param[VS::LIGHT_PARAM_SHADOW_BIAS]);

			uint32_t local_width = width, local_height = height;
			uint32_t local_x = x, local_y = y;
			if (light->omni_shadow_detail == VS::LIGHT_OMNI_SHADOW_DETAIL_HORIZONTAL) {
				local_height /= 2;
				local_y += i * local_height;
			} else {
				local_width /= 2;
				local_x += i * local_width;
			}

			glViewport(local_x, local_y, local_width, local_height);
			glScissor(local_x, local_y, local_width, local_height);
			glEnable(GL_SCISSOR_TEST);
			glClearDepth(1.0f);
			glClear(GL_DEPTH_BUFFER_BIT);
			glDisable(GL_SCISSOR_TEST);
			//glDisable(GL_DEPTH_TEST);
			glDisable(GL_BLEND);

			_copy_screen();
		}
	}

	glColorMask(1, 1, 1, 1);
}

void RasterizerSceneGLES3::set_scene_pass(uint64_t p_pass) {
	scene_pass = p_pass;
}

bool RasterizerSceneGLES3::free(RID p_rid) {
	if (light_instance_owner.owns(p_rid)) {
		LightInstance *light_instance = light_instance_owner.getptr(p_rid);

		// Make sure first_directional_light is invalidated
		if (p_rid == first_directional_light) {
			first_directional_light = RID();
		}

		//remove from shadow atlases..
		for (Set<RID>::Element *E = light_instance->shadow_atlases.front(); E; E = E->next()) {
			ShadowAtlas *shadow_atlas = shadow_atlas_owner.get(E->get());
			ERR_CONTINUE(!shadow_atlas->shadow_owners.has(p_rid));
			uint32_t key = shadow_atlas->shadow_owners[p_rid];
			uint32_t q = (key >> ShadowAtlas::QUADRANT_SHIFT) & 0x3;
			uint32_t s = key & ShadowAtlas::SHADOW_INDEX_MASK;

			shadow_atlas->quadrants[q].shadows.write[s].owner = RID();
			shadow_atlas->shadow_owners.erase(p_rid);
		}

		light_instance_owner.free(p_rid);
		memdelete(light_instance);

	} else if (shadow_atlas_owner.owns(p_rid)) {
		ShadowAtlas *shadow_atlas = shadow_atlas_owner.get(p_rid);
		shadow_atlas_set_size(p_rid, 0);
		shadow_atlas_owner.free(p_rid);
		memdelete(shadow_atlas);
	} else if (reflection_atlas_owner.owns(p_rid)) {
		ReflectionAtlas *reflection_atlas = reflection_atlas_owner.get(p_rid);
		reflection_atlas_set_size(p_rid, 0);
		reflection_atlas_owner.free(p_rid);
		memdelete(reflection_atlas);
	} else if (reflection_probe_instance_owner.owns(p_rid)) {
		ReflectionProbeInstance *reflection_instance = reflection_probe_instance_owner.get(p_rid);

		reflection_probe_release_atlas_index(p_rid);
		reflection_probe_instance_owner.free(p_rid);
		memdelete(reflection_instance);

	} else if (environment_owner.owns(p_rid)) {
		Environment *environment = environment_owner.get(p_rid);

		environment_owner.free(p_rid);
		memdelete(environment);

	} else if (gi_probe_instance_owner.owns(p_rid)) {
		GIProbeInstance *gi_probe_instance = gi_probe_instance_owner.get(p_rid);

		gi_probe_instance_owner.free(p_rid);
		memdelete(gi_probe_instance);

	} else {
		return false;
	}

	return true;
}

void RasterizerSceneGLES3::set_debug_draw_mode(VS::ViewportDebugDraw p_debug_draw) {
	state.debug_draw = p_debug_draw;
}

void RasterizerSceneGLES3::_run_rts_pass_and_bind(bool p_dir_only) {
	if (!rts_active_for_scene || !storage->frame.current_rt) {
		return;
	}
	RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
	GLuint depth_id = (rt->external.fbo != 0 && rt->external.depth != 0) ? rt->external.depth : rt->depth;
	if (depth_id == 0) {
		return;
	}

	uint64_t rt_key = (uint64_t)rt->texture.get_id();
	if (p_dir_only) {
		GL43RTShadows::TraceResult dres = GL43RTShadows::get_singleton()->trace_directional_only(
				storage, rt_key, (uint32_t)depth_id, rt->width, rt->height,
				rts_cam_transform, rts_cam_projection, rts_dir_light);
		if (dres.valid) {
			rts_result.dir_tex_id = dres.dir_tex_id;
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 5);
			glBindTexture(GL_TEXTURE_2D, (GLuint)dres.dir_tex_id);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		}
	} else {
		rts_result = GL43RTShadows::get_singleton()->trace_scene(
				storage, rt_key, (uint32_t)depth_id, rt->width, rt->height,
				rts_cam_transform, rts_cam_projection,
				rts_has_dir_light ? &rts_dir_light : nullptr,
				rts_local_lights.data(), (int)rts_local_lights.size());
		if (rts_result.valid) {
			rts_traced_dir_index = 0;
			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 5);
			glBindTexture(GL_TEXTURE_2D, (GLuint)rts_result.dir_tex_id);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

			WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 6);
			glBindTexture(GL_TEXTURE_2D, (GLuint)rts_result.local_tex_id);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		}
	}
}

void RasterizerSceneGLES3::initialize() {
	render_pass = 0;

	state.scene_shader.init();

	{
		//default material and shader

		default_shader = RID_PRIME(storage->shader_create());
		storage->shader_set_code(default_shader, "shader_type spatial;\n");
		default_material = RID_PRIME(storage->material_create());
		storage->material_set_shader(default_material, default_shader);

		default_shader_twosided = RID_PRIME(storage->shader_create());
		default_material_twosided = RID_PRIME(storage->material_create());
		storage->shader_set_code(default_shader_twosided, "shader_type spatial; render_mode cull_disabled;\n");
		storage->material_set_shader(default_material_twosided, default_shader_twosided);

		//default for shaders using world coordinates (typical for triplanar)

		default_worldcoord_shader = RID_PRIME(storage->shader_create());
		storage->shader_set_code(default_worldcoord_shader, "shader_type spatial; render_mode world_vertex_coords;\n");
		default_worldcoord_material = RID_PRIME(storage->material_create());
		storage->material_set_shader(default_worldcoord_material, default_worldcoord_shader);

		default_worldcoord_shader_twosided = RID_PRIME(storage->shader_create());
		default_worldcoord_material_twosided = RID_PRIME(storage->material_create());
		storage->shader_set_code(default_worldcoord_shader_twosided, "shader_type spatial; render_mode cull_disabled,world_vertex_coords;\n");
		storage->material_set_shader(default_worldcoord_material_twosided, default_worldcoord_shader_twosided);
	}

	{
		//default material and shader

		default_overdraw_shader = RID_PRIME(storage->shader_create());
		// Use relatively low opacity so that more "layers" of overlapping objects can be distinguished.
		storage->shader_set_code(default_overdraw_shader, "shader_type spatial;\nrender_mode blend_add,unshaded;\n void fragment() { ALBEDO=vec3(0.4,0.8,0.8); ALPHA=0.1; }");
		default_overdraw_material = RID_PRIME(storage->material_create());
		storage->material_set_shader(default_overdraw_material, default_overdraw_shader);
	}

	glGenBuffers(1, &state.scene_ubo);
	glBindBuffer(GL_UNIFORM_BUFFER, state.scene_ubo);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(State::SceneDataUBO), &state.scene_ubo, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	glGenBuffers(1, &state.env_radiance_ubo);
	glBindBuffer(GL_UNIFORM_BUFFER, state.env_radiance_ubo);
	glBufferData(GL_UNIFORM_BUFFER, sizeof(State::EnvironmentRadianceUBO), &state.env_radiance_ubo, GL_DYNAMIC_DRAW);
	glBindBuffer(GL_UNIFORM_BUFFER, 0);

	render_list.max_elements = GLOBAL_DEF_RST("rendering/limits/rendering/max_renderable_elements", (int)RenderList::DEFAULT_MAX_ELEMENTS);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/limits/rendering/max_renderable_elements", PropertyInfo(Variant::INT, "rendering/limits/rendering/max_renderable_elements", PROPERTY_HINT_RANGE, "1024,65536,1"));
	render_list.max_lights = GLOBAL_DEF("rendering/limits/rendering/max_renderable_lights", (int)RenderList::DEFAULT_MAX_LIGHTS);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/limits/rendering/max_renderable_lights", PropertyInfo(Variant::INT, "rendering/limits/rendering/max_renderable_lights", PROPERTY_HINT_RANGE, "16,4096,1"));
	render_list.max_reflections = GLOBAL_DEF("rendering/limits/rendering/max_renderable_reflections", (int)RenderList::DEFAULT_MAX_REFLECTIONS);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/limits/rendering/max_renderable_reflections", PropertyInfo(Variant::INT, "rendering/limits/rendering/max_renderable_reflections", PROPERTY_HINT_RANGE, "8,1024,1"));
	render_list.max_lights_per_object = GLOBAL_DEF_RST("rendering/limits/rendering/max_lights_per_object", (int)RenderList::DEFAULT_MAX_LIGHTS_PER_OBJECT);
	ProjectSettings::get_singleton()->set_custom_property_info("rendering/limits/rendering/max_lights_per_object", PropertyInfo(Variant::INT, "rendering/limits/rendering/max_lights_per_object", PROPERTY_HINT_RANGE, "8,1024,1"));

	{
		//quad buffers

		glGenBuffers(1, &state.sky_verts);
		glBindBuffer(GL_ARRAY_BUFFER, state.sky_verts);
		glBufferData(GL_ARRAY_BUFFER, sizeof(Vector3) * 8, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0); //unbind

		glGenVertexArrays(1, &state.sky_array);
		glBindVertexArray(state.sky_array);
		glBindBuffer(GL_ARRAY_BUFFER, state.sky_verts);
		glVertexAttribPointer(VS::ARRAY_VERTEX, 3, GL_FLOAT, GL_FALSE, sizeof(Vector3) * 2, nullptr);
		glEnableVertexAttribArray(VS::ARRAY_VERTEX);
		glVertexAttribPointer(VS::ARRAY_TEX_UV, 3, GL_FLOAT, GL_FALSE, sizeof(Vector3) * 2, CAST_INT_TO_UCHAR_PTR(sizeof(Vector3)));
		glEnableVertexAttribArray(VS::ARRAY_TEX_UV);
		glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0); //unbind
	}
	render_list.init();
	state.cube_to_dp_shader.init();

	shadow_atlas_realloc_tolerance_msec = 500;

	int max_shadow_cubemap_sampler_size = MIN(int(GLOBAL_GET("rendering/quality/shadow_atlas/cubemap_size")), storage->config.max_cubemap_texture_size);

	int cube_size = max_shadow_cubemap_sampler_size;

	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);

	while (cube_size >= 32) {
		ShadowCubeMap cube;
		cube.size = cube_size;

		glGenTextures(1, &cube.cubemap);
		glBindTexture(GL_TEXTURE_CUBE_MAP, cube.cubemap);
		//gen cubemap first
		for (int i = 0; i < 6; i++) {
			glTexImage2D(_cube_side_enum[i], 0, GL_DEPTH_COMPONENT24, cube.size, cube.size, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
		}

		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		// Remove artifact on the edges of the shadowmap
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

		//gen renderbuffers second, because it needs a complete cubemap
		for (int i = 0; i < 6; i++) {
			glGenFramebuffers(1, &cube.fbo_id[i]);
			glBindFramebuffer(GL_FRAMEBUFFER, cube.fbo_id[i]);
			glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, _cube_side_enum[i], cube.cubemap, 0);

			GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
			ERR_CONTINUE(status != GL_FRAMEBUFFER_COMPLETE);
		}

		shadow_cubemaps.push_back(cube);

		cube_size >>= 1;
	}

	directional_shadow_create();

	{
		//spot and omni ubos

		// SPECIAL CASE for GL_MAX_UNIFORM_BLOCK_SIZE.
		// Under ANGLE, in some situations this will return INT32_MAX + 1
		// (or very high values).
		// This seems to be because ANGLE supports system memory backing,
		// but the true hardware GPU max may be lower.
		// Afaik we have no way of querying this hardware supported value.
		// We also ideally want to take advantage of GPUs that *do* support large uniform
		// blocks in hardware (although this is probably not taken advantage of in Godot 3.x currently).

		// This logic is thus a compromise.
		int max_ubo_size = RasterizerStorageGLES3::safe_gl_get_integer(GL_MAX_UNIFORM_BLOCK_SIZE);

		// Some maximum we are likely to currently need, currently 1 meg.
		// Not really necessary but provides a small guard against excessive sizes.
		max_ubo_size = MIN(max_ubo_size, 1024 * 1024);

		const int ubo_light_size = 304;
		state.ubo_light_size = ubo_light_size;
		state.max_ubo_lights = MIN(render_list.max_lights, max_ubo_size / ubo_light_size);

		state.spot_array_tmp = (uint8_t *)memalloc(ubo_light_size * state.max_ubo_lights);
		state.omni_array_tmp = (uint8_t *)memalloc(ubo_light_size * state.max_ubo_lights);

		glGenBuffers(1, &state.spot_array_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, state.spot_array_ubo);
		glBufferData(GL_UNIFORM_BUFFER, ubo_light_size * state.max_ubo_lights, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);

		glGenBuffers(1, &state.omni_array_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, state.omni_array_ubo);
		glBufferData(GL_UNIFORM_BUFFER, ubo_light_size * state.max_ubo_lights, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);

		glGenBuffers(1, &state.directional_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, state.directional_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(LightDataUBO), nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);

		state.max_forward_lights_per_object = MIN(state.max_ubo_lights, render_list.max_lights_per_object);

		state.scene_shader.add_custom_define("#define MAX_LIGHT_DATA_STRUCTS " + itos(state.max_ubo_lights) + "\n");
		state.scene_shader.add_custom_define("#define MAX_FORWARD_LIGHTS " + itos(state.max_forward_lights_per_object) + "\n");

		state.max_ubo_reflections = MIN(render_list.max_reflections, max_ubo_size / (int)sizeof(ReflectionProbeDataUBO));

		state.reflection_array_tmp = (uint8_t *)memalloc(sizeof(ReflectionProbeDataUBO) * state.max_ubo_reflections);

		glGenBuffers(1, &state.reflection_array_ubo);
		glBindBuffer(GL_UNIFORM_BUFFER, state.reflection_array_ubo);
		glBufferData(GL_UNIFORM_BUFFER, sizeof(ReflectionProbeDataUBO) * state.max_ubo_reflections, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_UNIFORM_BUFFER, 0);

		state.scene_shader.add_custom_define("#define MAX_REFLECTION_DATA_STRUCTS " + itos(state.max_ubo_reflections) + "\n");

		state.max_skeleton_bones = MIN(2048, max_ubo_size / (12 * sizeof(float)));
		state.scene_shader.add_custom_define("#define MAX_SKELETON_BONES " + itos(state.max_skeleton_bones) + "\n");
	}

	shadow_filter_mode = ShadowFilterMode(int(GLOBAL_GET("rendering/quality/shadows/filter_mode")));
	shadow_use_dithering = false;

	{ //reflection cubemaps
		int max_reflection_cubemap_sampler_size = 512;

		int rcube_size = max_reflection_cubemap_sampler_size;

		WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0);

		bool use_float = true;

		GLenum internal_format = use_float ? GL_RGBA16F : GL_RGB10_A2;
		GLenum format = GL_RGBA;
		GLenum type = use_float ? GL_HALF_FLOAT : GL_UNSIGNED_INT_2_10_10_10_REV;

		while (rcube_size >= 32) {
			ReflectionCubeMap cube;
			cube.size = rcube_size;

			glGenTextures(1, &cube.depth);
			glBindTexture(GL_TEXTURE_2D, cube.depth);
			glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, cube.size, cube.size, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

			glGenTextures(1, &cube.cubemap);
			glBindTexture(GL_TEXTURE_CUBE_MAP, cube.cubemap);
			//gen cubemap first
			for (int i = 0; i < 6; i++) {
				glTexImage2D(_cube_side_enum[i], 0, internal_format, cube.size, cube.size, 0, format, type, nullptr);
			}

			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
			// Remove artifact on the edges of the reflectionmap
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

			//gen renderbuffers second, because it needs a complete cubemap
			for (int i = 0; i < 6; i++) {
				glGenFramebuffers(1, &cube.fbo_id[i]);
				glBindFramebuffer(GL_FRAMEBUFFER, cube.fbo_id[i]);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, _cube_side_enum[i], cube.cubemap, 0);
				glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, cube.depth, 0);

				GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
				ERR_CONTINUE(status != GL_FRAMEBUFFER_COMPLETE);
			}

			reflection_cubemaps.push_back(cube);

			rcube_size >>= 1;
		}
	}

	{
		uint32_t immediate_buffer_size = GLOBAL_DEF("rendering/limits/buffers/immediate_buffer_size_kb", 2048);
		ProjectSettings::get_singleton()->set_custom_property_info("rendering/limits/buffers/immediate_buffer_size_kb", PropertyInfo(Variant::INT, "rendering/limits/buffers/immediate_buffer_size_kb", PROPERTY_HINT_RANGE, "0,8192,1,or_greater"));

		glGenBuffers(1, &state.immediate_buffer);
		glBindBuffer(GL_ARRAY_BUFFER, state.immediate_buffer);
		glBufferData(GL_ARRAY_BUFFER, immediate_buffer_size * 1024, nullptr, GL_DYNAMIC_DRAW);
		glBindBuffer(GL_ARRAY_BUFFER, 0);

		glGenVertexArrays(1, &state.immediate_array);
	}

#ifdef GLES_OVER_GL
	//"desktop" opengl needs this.
	glEnable(GL_PROGRAM_POINT_SIZE);

#endif

	state.resolve_shader.init();
	state.ssr_shader.init();
	state.effect_blur_shader.init();
	state.sss_shader.init();
	state.ssao_minify_shader.init();
	state.ssao_shader.init();
	state.ssao_blur_shader.init();
	state.exposure_shader.init();
	state.tonemap_shader.init();

	{
		GLOBAL_DEF("rendering/quality/subsurface_scattering/quality", 1);
		ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/subsurface_scattering/quality", PropertyInfo(Variant::INT, "rendering/quality/subsurface_scattering/quality", PROPERTY_HINT_ENUM, "Low,Medium,High"));
		GLOBAL_DEF("rendering/quality/subsurface_scattering/scale", 1.0);
		ProjectSettings::get_singleton()->set_custom_property_info("rendering/quality/subsurface_scattering/scale", PropertyInfo(Variant::INT, "rendering/quality/subsurface_scattering/scale", PROPERTY_HINT_RANGE, "0.01,8,0.01"));
		GLOBAL_DEF("rendering/quality/subsurface_scattering/follow_surface", false);
		GLOBAL_DEF("rendering/quality/subsurface_scattering/weight_samples", true);

		GLOBAL_DEF("rendering/quality/voxel_cone_tracing/high_quality", false);
	}

	exposure_shrink_size = 243;
	int max_exposure_shrink_size = exposure_shrink_size;

	while (max_exposure_shrink_size > 0) {
		RasterizerStorageGLES3::RenderTarget::Exposure e;

		glGenFramebuffers(1, &e.fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, e.fbo);

		glGenTextures(1, &e.color);
		glBindTexture(GL_TEXTURE_2D, e.color);

		if (storage->config.framebuffer_float_supported) {
			glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, max_exposure_shrink_size, max_exposure_shrink_size, 0, GL_RED, GL_FLOAT, nullptr);
		} else if (storage->config.framebuffer_half_float_supported) {
			glTexImage2D(GL_TEXTURE_2D, 0, GL_R16F, max_exposure_shrink_size, max_exposure_shrink_size, 0, GL_RED, GL_HALF_FLOAT, nullptr);
		} else {
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB10_A2, max_exposure_shrink_size, max_exposure_shrink_size, 0, GL_RED, GL_UNSIGNED_INT_2_10_10_10_REV, nullptr);
		}

		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, e.color, 0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		exposure_shrink.push_back(e);
		max_exposure_shrink_size /= 3;

		GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
		ERR_CONTINUE(status != GL_FRAMEBUFFER_COMPLETE);
	}

	state.debug_draw = VS::VIEWPORT_DEBUG_DRAW_DISABLED;

	glFrontFace(GL_CW);

	if (storage->config.async_compilation_enabled) {
		state.scene_shader.init_async_compilation();
	}

	GL43RTShadows::get_singleton()->initialize();
}


void RasterizerSceneGLES3::_init_projector_array() {
	if (projector_array != 0) {
		return;
	}

	glGenTextures(1, &projector_array);
	glBindTexture(GL_TEXTURE_2D_ARRAY, projector_array);

	GLint min_filter = GL_LINEAR;
	GLint mag_filter = GL_LINEAR;

	switch (projector_filter_mode) {
		case 0: // Nearest
			min_filter = GL_NEAREST;
			mag_filter = GL_NEAREST;
			break;
		case 1: // Bilinear
			min_filter = GL_LINEAR;
			mag_filter = GL_LINEAR;
			break;
		case 2: // Mipmapped Bilinear
			min_filter = GL_LINEAR_MIPMAP_NEAREST;
			mag_filter = GL_LINEAR;
			break;
		case 3: // Trilinear
			min_filter = GL_LINEAR_MIPMAP_LINEAR;
			mag_filter = GL_LINEAR;
			break;
	}

	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA16F, projector_base_size, projector_base_size, max_projector_lights, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
	if (projector_filter_mode >= 2) {
		glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	}

	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, min_filter);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, mag_filter);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D_ARRAY, 0);

	glGenFramebuffers(1, &projector_draw_fbo);
	glGenFramebuffers(1, &projector_read_fbo);

	for (int i = 0; i < max_projector_lights; i++) {
		projector_slots[i].texture = RID();
		projector_slots[i].last_frame = 0;
		projector_slots[i].version = 0;
	}
}

void RasterizerSceneGLES3::_update_projector_layer(int p_slot, RasterizerStorageGLES3::Texture *p_tex, RID p_texture) {
	if (!p_tex || p_tex->width <= 0 || p_tex->height <= 0) {
		return;
	}

	// =========================================================================
	// FAST PATH: GPU-to-GPU Direct Blit (ViewportTexture / Uncompressed Textures)
	// Zero CPU readback, zero pipeline stalls.
	// =========================================================================
	if (p_tex->active && p_tex->tex_id != 0 && !p_tex->compressed) {
		GLint prev_read_fbo = 0;
		GLint prev_draw_fbo = 0;
		glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prev_read_fbo);
		glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prev_draw_fbo);

		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, projector_draw_fbo);
		glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, projector_array, 0, p_slot);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, projector_read_fbo);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, p_tex->tex_id, 0);

		if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE &&
				glCheckFramebufferStatus(GL_READ_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {

			GLboolean scissor_was_enabled = glIsEnabled(GL_SCISSOR_TEST);
			if (scissor_was_enabled) {
				glDisable(GL_SCISSOR_TEST);
			}

			glReadBuffer(GL_COLOR_ATTACHMENT0);
			GLenum draw_buf = GL_COLOR_ATTACHMENT0;
			glDrawBuffers(1, &draw_buf);

			// Viewport orientation: Godot Viewports render upside down unless VFLIP is enabled
			int dst_y0 = 0;
			int dst_y1 = projector_base_size;
			if (p_tex->render_target) {
				if (!p_tex->render_target->flags[RasterizerStorage::RENDER_TARGET_VFLIP]) {
					dst_y0 = projector_base_size;
					dst_y1 = 0;
				}
			} else {
				// Regular images: match standard UV coordinates
				dst_y0 = projector_base_size;
				dst_y1 = 0;
			}

			GLenum blit_filter = (projector_resize_filter == 0) ? GL_NEAREST : GL_LINEAR;
			glBlitFramebuffer(0, 0, p_tex->width, p_tex->height, 0, dst_y0, projector_base_size, dst_y1, GL_COLOR_BUFFER_BIT, blit_filter);

			if (scissor_was_enabled) {
				glEnable(GL_SCISSOR_TEST);
			}

			glBindFramebuffer(GL_READ_FRAMEBUFFER, prev_read_fbo);
			glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prev_draw_fbo);

			if (projector_filter_mode >= 2) {
				glBindTexture(GL_TEXTURE_2D_ARRAY, projector_array);
				glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
			}
			return;
		}

		// If FBO attachment was not supported for this specific format, restore and fall through
		glBindFramebuffer(GL_READ_FRAMEBUFFER, prev_read_fbo);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prev_draw_fbo);
	}

	// =========================================================================
	// FALLBACK: CPU Texture Readback (Compressed disk formats like VRAM ETC2/BPTC)
	// =========================================================================
	Ref<Image> img = storage->texture_get_data(p_texture);
	if (!img.is_valid() || img->empty()) {
		return;
	}

	Ref<Image> copy = img->duplicate();
	if (copy->is_compressed()) {
		copy->decompress();
	}
	if (copy->get_format() != Image::FORMAT_RGBAH) {
		copy->convert(Image::FORMAT_RGBAH);
	}
	if (copy->get_width() != projector_base_size || copy->get_height() != projector_base_size) {
		Image::Interpolation interp = Image::Interpolation(CLAMP(projector_resize_filter, 0, 4));
		copy->resize(projector_base_size, projector_base_size, interp);
	}
	copy->flip_y();

	PoolVector<uint8_t>::Read r = copy->get_data().read();
	WRAPPED_GL_ACTIVE_TEXTURE(GL_TEXTURE0 + storage->config.max_texture_image_units - 11);
	glBindTexture(GL_TEXTURE_2D_ARRAY, projector_array);
	glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, p_slot, projector_base_size, projector_base_size, 1, GL_RGBA, GL_HALF_FLOAT, r.ptr());
	if (projector_filter_mode >= 2) {
		glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
	}
}

int RasterizerSceneGLES3::_get_projector_layer(RID p_texture) {
	if (!p_texture.is_valid()) {
		return -1;
	}

	RasterizerStorageGLES3::Texture *tex = storage->texture_owner.getornull(p_texture);
	if (!tex) {
		return -1;
	}

	// Automatically unwrap ViewportTexture proxies down to the RenderTarget texture
	tex = tex->get_ptr();

	_init_projector_array();

	bool is_dynamic = (tex->render_target != nullptr);

	// 1. Check if this texture is already cached in a layer
	int target_slot = -1;
	for (int i = 0; i < max_projector_lights; i++) {
		if (projector_slots[i].texture == p_texture) {
			target_slot = i;
			break;
		}
	}

	if (target_slot != -1) {
		if (is_dynamic) {
			// Dynamic / ViewportTexture: Update once per frame across all lights
			if (projector_slots[target_slot].last_frame != storage->frame.count) {
				_update_projector_layer(target_slot, tex, p_texture);
				projector_slots[target_slot].last_frame = storage->frame.count;
			}
			return target_slot;
		} else {
			// Static texture: Update immediately if modified in editor / via code
			if (projector_slots[target_slot].version != tex->version) {
				_update_projector_layer(target_slot, tex, p_texture);
				projector_slots[target_slot].version = tex->version;
			}
			projector_slots[target_slot].last_frame = storage->frame.count;
			return target_slot;
		}
	}

	// 2. Find an empty slot, or an LRU slot that hasn't been claimed yet THIS frame
	uint64_t oldest_frame = storage->frame.count; // Must strictly be older than current frame
	for (int i = 0; i < max_projector_lights; i++) {
		if (!projector_slots[i].texture.is_valid() || !storage->texture_owner.owns(projector_slots[i].texture)) {
			target_slot = i;
			break;
		}
		// Protect slots in active use this frame from being overwritten
		if (projector_slots[i].last_frame < oldest_frame) {
			oldest_frame = projector_slots[i].last_frame;
			target_slot = i;
		}
	}

	// 3. If all slots are in active use by other visible lights this frame, gracefully abort
	if (target_slot == -1) {
		WARN_PRINT_ONCE(vformat("Exceeded light texture projector limit (%d). Projector textures may switch abruptly and be buggy in general.", max_projector_lights));
		return -1;
	}

	// 4. Upload and cache
	_update_projector_layer(target_slot, tex, p_texture);

	projector_slots[target_slot].texture = p_texture;
	projector_slots[target_slot].last_frame = storage->frame.count;
	projector_slots[target_slot].version = tex->version;

	return target_slot;
}

void RasterizerSceneGLES3::iteration() {
	GL43RTShadows::get_singleton()->sync_settings();
	GL43RTShadows::get_singleton()->step_gl_init();
	GL43EffectHelpers::begin_rt_shader_init_frame();

	ShadowFilterMode prev_shadow_filter_mode = shadow_filter_mode;
	shadow_filter_mode = ShadowFilterMode(GLOBAL_GET_CACHED(int32_t, "rendering/quality/shadows/filter_mode"));
	if ((prev_shadow_filter_mode == SHADOW_FILTER_PCSS) != (shadow_filter_mode == SHADOW_FILTER_PCSS)) {
		_update_shadow_map_filter_modes();
	}
	if (ProjectSettings::get_singleton()->has_setting("rendering/quality/shadows/dither_mode")) {
		shadow_dither_mode = int(GLOBAL_GET("rendering/quality/shadows/dither_mode"));
	}
	if (ProjectSettings::get_singleton()->has_setting("rendering/quality/shadows/temporal_dither")) {
		shadow_temporal_dither = bool(GLOBAL_GET("rendering/quality/shadows/temporal_dither"));
	}

	int new_max_projector_lights = GLOBAL_GET("rendering/quality/light_projectors/max_projector_lights");
	int new_projector_base_size = GLOBAL_GET("rendering/quality/light_projectors/base_size");
	int new_projector_filter_mode = GLOBAL_GET("rendering/quality/light_projectors/filter_mode");
	int new_projector_resize_filter = GLOBAL_GET("rendering/quality/light_projectors/resize_filter");

	if (new_projector_resize_filter != projector_resize_filter) {
		projector_resize_filter = new_projector_resize_filter;
		// Invalidate versions so cached slots re-upload with the new interpolation algorithm
		for (int i = 0; i < max_projector_lights; i++) {
			projector_slots[i].version = 0;
		}
	}

	if (new_max_projector_lights != max_projector_lights || new_projector_base_size != projector_base_size || new_projector_filter_mode != projector_filter_mode) {
		max_projector_lights = new_max_projector_lights;
		projector_base_size = new_projector_base_size;
		projector_filter_mode = new_projector_filter_mode;

		_free_projector_array();
		if (projector_slots) {
			memdelete_arr(projector_slots);
		}
		projector_slots = memnew_arr(ProjectorSlot, max_projector_lights);
		for (int i = 0; i < max_projector_lights; i++) {
			projector_slots[i].texture = RID();
			projector_slots[i].last_frame = 0;
			projector_slots[i].version = 0;
		}
	}

	const int directional_shadow_size_new = int(GLOBAL_GET("rendering/quality/directional_shadow/size"));

	const bool directional_shadow_16_bits_new = bool(GLOBAL_GET("rendering/quality/directional_shadow/16_bits"));
	if (directional_shadow_size != directional_shadow_size_new || directional_shadow_16_bits_new != directional_shadow_16_bits) {
		directional_shadow_size = directional_shadow_size_new;
		directional_shadow_16_bits = directional_shadow_16_bits_new;
		directional_shadow_create();
	}

	shadow_use_dithering = bool(GLOBAL_GET("rendering/quality/shadows/use_dithering"));

	subsurface_scatter_follow_surface = GLOBAL_GET_CACHED(bool, "rendering/quality/subsurface_scattering/follow_surface");
	subsurface_scatter_weight_samples = GLOBAL_GET_CACHED(bool, "rendering/quality/subsurface_scattering/weight_samples");
	subsurface_scatter_quality = SubSurfaceScatterQuality(int(GLOBAL_GET_CACHED(int32_t, "rendering/quality/subsurface_scattering/quality")));
	subsurface_scatter_size = GLOBAL_GET_CACHED(float, "rendering/quality/subsurface_scattering/scale");

	storage->config.use_lightmap_filter_bicubic = GLOBAL_GET_CACHED(bool, "rendering/quality/lightmapping/use_bicubic_sampling");
	state.scene_shader.set_conditional(SceneShaderGLES3::USE_LIGHTMAP_FILTER_BICUBIC, storage->config.use_lightmap_filter_bicubic);
	state.scene_shader.set_conditional(SceneShaderGLES3::VCT_QUALITY_HIGH, GLOBAL_GET_CACHED(bool, "rendering/quality/voxel_cone_tracing/high_quality"));
}

void RasterizerSceneGLES3::_free_projector_array() {
	if (projector_array) {
		glDeleteTextures(1, &projector_array);
		projector_array = 0;
	}
	if (projector_draw_fbo) {
		glDeleteFramebuffers(1, &projector_draw_fbo);
		projector_draw_fbo = 0;
	}
	if (projector_read_fbo) {
		glDeleteFramebuffers(1, &projector_read_fbo);
		projector_read_fbo = 0;
	}
}

bool RasterizerSceneGLES3::_run_gl43_scene_hooks(int p_stage, const CameraMatrix &p_cam_projection, GLuint p_color_tex_id) {
	RasterizerStorageGLES3::RenderTarget *rt = storage->frame.current_rt;
	if (!rt || p_color_tex_id == 0) {
		return false;
	}
	GL43EffectHelpers::SceneHookStage stage = (GL43EffectHelpers::SceneHookStage)p_stage;
	if (!GL43EffectHelpers::has_scene_hooks(stage)) {
		return false;
	}

	if (!state.prepared_depth_texture && rt->buffers.active) {
		_prepare_depth_texture();
	}

	GLuint depth_id = (rt->external.fbo != 0 && rt->external.depth != 0) ? rt->external.depth : rt->depth;
	if (depth_id == 0) {
		return false;
	}

	GL43EffectHelpers::SceneHookContext ctx;
	ctx.color_tex_rid = rt->texture;
	ctx.color_tex_id = (uint32_t)p_color_tex_id;
	ctx.depth_tex_id = (uint32_t)depth_id;
	ctx.width = rt->width;
	ctx.height = rt->height;
	ctx.hdr = rt->flags[RasterizerStorage::RENDER_TARGET_HDR];
	ctx.keep_3d_linear = rt->flags[RasterizerStorage::RENDER_TARGET_KEEP_3D_LINEAR];
	CameraMatrix inv_proj = p_cam_projection.inverse();
	for (int c = 0; c < 4; c++) {
		for (int r = 0; r < 4; r++) {
			ctx.inv_proj_mat[c * 4 + r] = (float)inv_proj.matrix[c][r];
		}
	}

	if (!GL43EffectHelpers::invoke_scene_hooks(stage, ctx)) {
		return false;
	}

	GLuint restore_fbo = rt->buffers.active ? rt->buffers.fbo : rt->effects.mip_maps[0].sizes[0].fbo;
	glBindFramebuffer(GL_FRAMEBUFFER, restore_fbo);
	glViewport(0, 0, rt->width, rt->height);
	return true;
}

void RasterizerSceneGLES3::finalize() {
	if (glow_streak_scratch.color) {
		glDeleteTextures(1, &glow_streak_scratch.color);
		glow_streak_scratch.color = 0;
	}
	if (glow_streak_scratch.fbo) {
		glDeleteFramebuffers(1, &glow_streak_scratch.fbo);
		glow_streak_scratch.fbo = 0;
	}
	for (int k = 0; k < 2; k++) {
		if (lens_flare_buffers.color[k]) {
			glDeleteTextures(1, &lens_flare_buffers.color[k]);
			lens_flare_buffers.color[k] = 0;
		}
		if (lens_flare_buffers.fbo[k]) {
			glDeleteFramebuffers(1, &lens_flare_buffers.fbo[k]);
			lens_flare_buffers.fbo[k] = 0;
		}
	}
	GL43RTShadows::get_singleton()->finalize();
	if (!s_raw_compute_material_states.empty() && SharedGL43Context::get_singleton() && SharedGL43Context::get_singleton()->is_available()) {
		SharedGL43Context::ScopedScope gl43;
		if (gl43.is_active()) {
			for (Map<uintptr_t, RawComputeMaterialState>::Element *E = s_raw_compute_material_states.front(); E; E = E->next()) {
				for (Map<StringName, RawComputeMaterialState::AutoSSBO>::Element *B = E->get().auto_ssbos.front(); B; B = B->next()) {
					if (B->get().buffer) {
						glDeleteBuffers(1, &B->get().buffer);
					}
				}
			}
		}
	}
	for (Map<TessFeedbackKey, TessFeedbackRecord>::Element *E = s_tess_feedback_cache.front(); E; E = E->next()) {
		if (E->get().main_vao) {
			glDeleteVertexArrays(1, &E->get().main_vao);
			E->get().main_vao = 0;
		}
	}
	if (SharedGL43Context::get_singleton() && SharedGL43Context::get_singleton()->is_available()) {
		SharedGL43Context::ScopedScope gl43;
		if (gl43.is_active()) {
			s_raw_gl43_bridge.cleanup();
			for (Map<TessFeedbackKey, TessFeedbackRecord>::Element *E = s_tess_feedback_cache.front(); E; E = E->next()) {
				TessFeedbackRecord &rec = E->get();
				if (rec.tf_id) {
					uint32_t id = (uint32_t)rec.tf_id;
					SharedGL43Context::get_singleton()->delete_transform_feedbacks(1, &id);
				}
				if (rec.tf_vbo) glDeleteBuffers(1, &rec.tf_vbo);
				if (rec.gl43_vao) glDeleteVertexArrays(1, &rec.gl43_vao);
				if (rec.query_id) glDeleteQueries(1, &rec.query_id);
			}
		}
	}
	s_tess_feedback_cache.clear();
	s_raw_compute_material_states.clear();
	s_raw_image_convert_cache.cleanup();
	GL43EffectHelpers::shutdown_scene_hooks();
	_free_projector_array();
	if (projector_slots) {
		memdelete_arr(projector_slots);
		projector_slots = nullptr;
	}
}

RasterizerSceneGLES3::RasterizerSceneGLES3() {
	projector_array = 0;
	projector_draw_fbo = 0;
	projector_read_fbo = 0;

	max_projector_lights = GLOBAL_GET("rendering/quality/light_projectors/max_projector_lights");
	projector_base_size = GLOBAL_GET("rendering/quality/light_projectors/base_size");
	projector_filter_mode = GLOBAL_GET("rendering/quality/light_projectors/filter_mode");
	projector_resize_filter = GLOBAL_GET("rendering/quality/light_projectors/resize_filter");

	projector_slots = memnew_arr(ProjectorSlot, max_projector_lights);
	for (int i = 0; i < max_projector_lights; i++) {
		projector_slots[i].texture = RID();
		projector_slots[i].last_frame = 0;
		projector_slots[i].version = 0;
	}

	shadow_filter_mode = ShadowFilterMode(int(GLOBAL_GET("rendering/quality/shadows/filter_mode")));
	directional_shadow_size = int(GLOBAL_GET("rendering/quality/directional_shadow/size"));

	directional_shadow_16_bits = bool(GLOBAL_GET("rendering/quality/directional_shadow/16_bits"));

	shadow_dither_mode = 0;
	if (ProjectSettings::get_singleton()->has_setting("rendering/quality/shadows/dither_mode")) {
		shadow_dither_mode = int(GLOBAL_GET("rendering/quality/shadows/dither_mode"));
	}
	shadow_temporal_dither = false;
	if (ProjectSettings::get_singleton()->has_setting("rendering/quality/shadows/temporal_dither")) {
		shadow_temporal_dither = bool(GLOBAL_GET("rendering/quality/shadows/temporal_dither"));
	}
}

RasterizerSceneGLES3::~RasterizerSceneGLES3() {
	storage->free(default_material);
	default_material = RID();
	storage->free(default_material_twosided);
	default_material_twosided = RID();
	storage->free(default_shader);
	default_shader = RID();
	storage->free(default_shader_twosided);
	default_shader_twosided = RID();

	storage->free(default_worldcoord_material);
	default_worldcoord_material = RID();
	storage->free(default_worldcoord_material_twosided);
	default_worldcoord_material_twosided = RID();
	storage->free(default_worldcoord_shader);
	default_worldcoord_shader = RID();
	storage->free(default_worldcoord_shader_twosided);
	default_worldcoord_shader_twosided = RID();

	storage->free(default_overdraw_material);
	default_overdraw_material = RID();
	storage->free(default_overdraw_shader);
	default_overdraw_shader = RID();

	memfree(state.spot_array_tmp);
	memfree(state.omni_array_tmp);
	memfree(state.reflection_array_tmp);
}
