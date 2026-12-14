// SPDX-License-Identifier: MPL-2.0
#include "shared_gl43_context.h"

#include "core/os/dir_access.h"
#include "core/os/file_access.h"
#include "core/os/os.h"
#include "core/print_string.h"
#include "core/project_settings.h"
#include "drivers/gles3/rasterizer_storage_gles3.h"

#if defined(WINDOWS_ENABLED)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifndef WGL_CONTEXT_MAJOR_VERSION_ARB
#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#endif
#ifndef WGL_CONTEXT_MINOR_VERSION_ARB
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#endif
#ifndef WGL_CONTEXT_PROFILE_MASK_ARB
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
#endif
#ifndef WGL_CONTEXT_CORE_PROFILE_BIT_ARB
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001
#endif

typedef HGLRC(WINAPI *PFN_wglCreateContextAttribsARB)(HDC hDC, HGLRC hShareContext, const int *attribList);
#elif defined(X11_ENABLED)
#include <dlfcn.h>

#define GLX_SCREEN_EXT 0x800C
#define GLX_DRAWABLE_TYPE_EXT 0x8010
#define GLX_RENDER_TYPE_EXT 0x8011
#define GLX_FBCONFIG_ID_EXT 0x8013
#define GLX_WINDOW_BIT_EXT 0x00000001
#define GLX_PBUFFER_BIT_EXT 0x00000004
#define GLX_RGBA_BIT_EXT 0x00000001
#define GLX_PBUFFER_HEIGHT_EXT 0x8040
#define GLX_PBUFFER_WIDTH_EXT 0x8041
#define GLX_CONTEXT_MAJOR_VERSION_ARB_EXT 0x2091
#define GLX_CONTEXT_MINOR_VERSION_ARB_EXT 0x2092
#define GLX_CONTEXT_PROFILE_MASK_ARB_EXT 0x9126
#define GLX_CONTEXT_CORE_PROFILE_BIT_ARB_EXT 0x00000001

typedef void *(*PFN_glXGetCurrentDisplay)(void);
typedef void *(*PFN_glXGetCurrentContext)(void);
typedef unsigned long (*PFN_glXGetCurrentDrawable)(void);
typedef unsigned long (*PFN_glXGetCurrentReadDrawable)(void);
typedef int (*PFN_glXQueryContext)(void *dpy, void *ctx, int attribute, int *value);
typedef void **(*PFN_glXChooseFBConfig)(void *dpy, int screen, const int *attrib_list, int *nelements);
typedef unsigned long (*PFN_glXCreatePbuffer)(void *dpy, void *config, const int *attrib_list);
typedef void (*PFN_glXDestroyPbuffer)(void *dpy, unsigned long pbuf);
typedef void *(*PFN_glXCreateContextAttribsARB)(void *dpy, void *config, void *share_context, int direct, const int *attrib_list);
typedef int (*PFN_glXMakeContextCurrent)(void *dpy, unsigned long draw, unsigned long read, void *ctx);
typedef void (*PFN_glXDestroyContext)(void *dpy, void *ctx);
typedef void (*(*PFN_glXGetProcAddressARB)(const unsigned char *procName))(void);
typedef int (*PFN_XFree)(void *data);
typedef int (*PFN_XSync)(void *dpy, int discard);
typedef int (*XErrorHandlerFn)(void *, void *);
typedef XErrorHandlerFn (*PFN_XSetErrorHandler)(XErrorHandlerFn handler);

static bool s_x11_ctx_error = false;
static int s_x11_ctx_error_handler(void *, void *) {
	s_x11_ctx_error = true;
	return 0;
}
#endif

#ifndef APIENTRY
#define APIENTRY
#endif

#ifndef GL_SYNC_GPU_COMMANDS_COMPLETE
#define GL_SYNC_GPU_COMMANDS_COMPLETE 0x9117
#endif
#ifndef GL_SYNC_FLUSH_COMMANDS_BIT
#define GL_SYNC_FLUSH_COMMANDS_BIT 0x00000001
#endif
#ifndef GL_TIMEOUT_EXPIRED
#define GL_TIMEOUT_EXPIRED 0x911B
#endif
#ifndef GL_TIMEOUT_IGNORED
#define GL_TIMEOUT_IGNORED 0xFFFFFFFFFFFFFFFFULL
#endif
#ifndef GL_COMPUTE_SHADER
#define GL_COMPUTE_SHADER 0x91B9
#endif
#ifndef GL_TESS_EVALUATION_SHADER
#define GL_TESS_EVALUATION_SHADER 0x8E87
#endif
#ifndef GL_TESS_CONTROL_SHADER
#define GL_TESS_CONTROL_SHADER 0x8E88
#endif
#ifndef GL_GEOMETRY_SHADER
#define GL_GEOMETRY_SHADER 0x8DD9
#endif
#ifndef GL_INTERLEAVED_ATTRIBS
#define GL_INTERLEAVED_ATTRIBS 0x8C8C
#endif
#ifndef GL_PROGRAM_BINARY_RETRIEVABLE_HINT
#define GL_PROGRAM_BINARY_RETRIEVABLE_HINT 0x8257
#endif
#ifndef GL_PROGRAM_BINARY_LENGTH
#define GL_PROGRAM_BINARY_LENGTH 0x8741
#endif
#ifndef GL_NUM_PROGRAM_BINARY_FORMATS
#define GL_NUM_PROGRAM_BINARY_FORMATS 0x87FE
#endif

typedef void(APIENTRY *PFN_glDispatchCompute)(GLuint num_groups_x, GLuint num_groups_y, GLuint num_groups_z);
typedef void(APIENTRY *PFN_glMemoryBarrier)(GLbitfield barriers);
typedef void(APIENTRY *PFN_glBindImageTexture)(GLuint unit, GLuint texture, GLint level, GLboolean layered, GLint layer, GLenum access, GLenum format);
typedef void *(APIENTRY *PFN_glFenceSync)(GLenum condition, GLbitfield flags);
typedef void(APIENTRY *PFN_glWaitSync)(void *sync, GLbitfield flags, uint64_t timeout);
typedef uint32_t(APIENTRY *PFN_glClientWaitSync)(void *sync, GLbitfield flags, uint64_t timeout);
typedef void(APIENTRY *PFN_glDeleteSync)(void *sync);
typedef void(APIENTRY *PFN_glGetProgramBinary)(GLuint program, GLsizei bufSize, GLsizei *length, GLenum *binaryFormat, void *binary);
typedef void(APIENTRY *PFN_glProgramBinary)(GLuint program, GLenum binaryFormat, const void *binary, GLsizei length);
typedef void(APIENTRY *PFN_glProgramParameteri)(GLuint program, GLenum pname, GLint value);
typedef void(APIENTRY *PFN_glPatchParameteri)(GLenum pname, GLint value);
typedef void(APIENTRY *PFN_glGenTransformFeedbacks)(GLsizei n, GLuint *ids);
typedef void(APIENTRY *PFN_glDeleteTransformFeedbacks)(GLsizei n, const GLuint *ids);
typedef void(APIENTRY *PFN_glBindTransformFeedback)(GLenum target, GLuint id);
typedef void(APIENTRY *PFN_glDrawTransformFeedback)(GLenum mode, GLuint id);

static const uint32_t GL43_CACHE_MAGIC = 0x33344C47u; // "GL43"
static const uint32_t GL43_CACHE_VERSION = 1u;

SharedGL43Context *SharedGL43Context::get_singleton() {
	static SharedGL43Context instance;
	return &instance;
}

bool SharedGL43Context::_load_gl43_procs() {
#if defined(WINDOWS_ENABLED)
	static HMODULE ogl32 = GetModuleHandleA("opengl32.dll");
	if (!ogl32) {
		ogl32 = LoadLibraryA("opengl32.dll");
	}
	auto get_proc = [&](const char *p_name) -> void * {
		void *p = (void *)wglGetProcAddress(p_name);
		if (!p && ogl32) {
			p = (void *)GetProcAddress(ogl32, p_name);
		}
		return p;
	};
#elif defined(X11_ENABLED)
	PFN_glXGetProcAddressARB glx_get_proc = (PFN_glXGetProcAddressARB)dlsym(lib_gl, "glXGetProcAddressARB");
	if (!glx_get_proc) {
		glx_get_proc = (PFN_glXGetProcAddressARB)dlsym(lib_gl, "glXGetProcAddress");
	}
	auto get_proc = [&](const char *p_name) -> void * {
		void *p = nullptr;
		if (glx_get_proc) {
			p = (void *)glx_get_proc((const unsigned char *)p_name);
		}
		if (!p && lib_gl) {
			p = dlsym(lib_gl, p_name);
		}
		return p;
	};
#else
	auto get_proc = [&](const char *) -> void * {
		return nullptr;
	};
#endif

	fn_dispatch_compute = get_proc("glDispatchCompute");
	fn_memory_barrier = get_proc("glMemoryBarrier");
	fn_bind_image_texture = get_proc("glBindImageTexture");
	fn_fence_sync = get_proc("glFenceSync");
	fn_wait_sync = get_proc("glWaitSync");
	fn_client_wait_sync = get_proc("glClientWaitSync");
	fn_delete_sync = get_proc("glDeleteSync");
	fn_get_program_binary = get_proc("glGetProgramBinary");
	fn_program_binary = get_proc("glProgramBinary");
	fn_program_parameter_i = get_proc("glProgramParameteri");
	fn_patch_parameter_i = get_proc("glPatchParameteri");
	fn_gen_transform_feedbacks = get_proc("glGenTransformFeedbacks");
	fn_delete_transform_feedbacks = get_proc("glDeleteTransformFeedbacks");
	fn_bind_transform_feedback = get_proc("glBindTransformFeedback");
	fn_draw_transform_feedback = get_proc("glDrawTransformFeedback");

	GLint num_bin_formats = 0;
	glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS, &num_bin_formats);
	program_binary_supported = (fn_get_program_binary && fn_program_binary && fn_program_parameter_i && num_bin_formats > 0);

	const char *vendor = (const char *)glGetString(GL_VENDOR);
	const char *renderer = (const char *)glGetString(GL_RENDERER);
	const char *version = (const char *)glGetString(GL_VERSION);
	driver_signature = String::utf8(vendor ? vendor : "") + "|" + String::utf8(renderer ? renderer : "") + "|" + String::utf8(version ? version : "");

	return fn_dispatch_compute && fn_memory_barrier && fn_bind_image_texture;
}

void *SharedGL43Context::_sync_before_switch() {
	void *sync_obj = nullptr;
	if (fn_fence_sync && fn_wait_sync && fn_delete_sync) {
		sync_obj = ((PFN_glFenceSync)fn_fence_sync)(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	}
	glFlush();
	return sync_obj;
}

void SharedGL43Context::_sync_after_switch(void *p_sync) {
	if (p_sync && fn_wait_sync && fn_delete_sync) {
		((PFN_glWaitSync)fn_wait_sync)(p_sync, 0, GL_TIMEOUT_IGNORED);
		((PFN_glDeleteSync)fn_delete_sync)(p_sync);
	}
}

bool SharedGL43Context::initialize() {
	if (attempted) {
		return available;
	}
	attempted = true;
	gl_thread_id = Thread::get_caller_id();

#if defined(WINDOWS_ENABLED)
	HDC hdc = wglGetCurrentDC();
	HGLRC main_rc = wglGetCurrentContext();
	if (!hdc || !main_rc) {
		ERR_PRINT("SharedGL43Context: No active WGL context to share with.");
		return false;
	}

	PFN_wglCreateContextAttribsARB create_attribs = (PFN_wglCreateContextAttribsARB)wglGetProcAddress("wglCreateContextAttribsARB");
	if (!create_attribs) {
		ERR_PRINT("SharedGL43Context: wglCreateContextAttribsARB unavailable.");
		return false;
	}

	const int attribs[] = {
		WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
		WGL_CONTEXT_MINOR_VERSION_ARB, 3,
		WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
		0
	};

	HGLRC ctx43 = create_attribs(hdc, main_rc, attribs);
	if (!ctx43) {
		ERR_PRINT("SharedGL43Context: Failed to create shared OpenGL 4.3 Core WGL context.");
		return false;
	}

	if (!wglMakeCurrent(hdc, ctx43)) {
		wglDeleteContext(ctx43);
		ERR_PRINT("SharedGL43Context: Failed to activate shared OpenGL 4.3 WGL context.");
		return false;
	}

	bool procs_ok = _load_gl43_procs();
	wglMakeCurrent(hdc, main_rc);

	if (!procs_ok) {
		wglDeleteContext(ctx43);
		ERR_PRINT("SharedGL43Context: OpenGL 4.3 compute entry points not found.");
		return false;
	}

	gl43_rc = (void *)ctx43;
	available = true;
	print_verbose("SharedGL43Context: Created shared OpenGL 4.3 Core context (WGL).");
	return true;

#elif defined(X11_ENABLED)
	lib_gl = dlopen("libGL.so.1", RTLD_LAZY | RTLD_LOCAL);
	if (!lib_gl) lib_gl = dlopen("libGL.so", RTLD_LAZY | RTLD_LOCAL);
	if (!lib_gl) lib_gl = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_LOCAL);
	if (!lib_gl) {
		ERR_PRINT("SharedGL43Context: Unable to open libGL.");
		return false;
	}

	lib_x11 = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
	if (!lib_x11) lib_x11 = dlopen("libX11.so", RTLD_LAZY | RTLD_LOCAL);

	PFN_glXGetCurrentDisplay fn_get_dpy = (PFN_glXGetCurrentDisplay)dlsym(lib_gl, "glXGetCurrentDisplay");
	PFN_glXGetCurrentContext fn_get_ctx = (PFN_glXGetCurrentContext)dlsym(lib_gl, "glXGetCurrentContext");
	PFN_glXGetCurrentDrawable fn_get_draw = (PFN_glXGetCurrentDrawable)dlsym(lib_gl, "glXGetCurrentDrawable");
	PFN_glXGetCurrentReadDrawable fn_get_read = (PFN_glXGetCurrentReadDrawable)dlsym(lib_gl, "glXGetCurrentReadDrawable");
	PFN_glXQueryContext fn_query_ctx = (PFN_glXQueryContext)dlsym(lib_gl, "glXQueryContext");
	PFN_glXChooseFBConfig fn_choose_fbc = (PFN_glXChooseFBConfig)dlsym(lib_gl, "glXChooseFBConfig");
	PFN_glXCreatePbuffer fn_create_pbuf = (PFN_glXCreatePbuffer)dlsym(lib_gl, "glXCreatePbuffer");
	PFN_glXDestroyPbuffer fn_destroy_pbuf = (PFN_glXDestroyPbuffer)dlsym(lib_gl, "glXDestroyPbuffer");
	PFN_glXMakeContextCurrent fn_make_current = (PFN_glXMakeContextCurrent)dlsym(lib_gl, "glXMakeContextCurrent");
	PFN_glXDestroyContext fn_destroy_ctx = (PFN_glXDestroyContext)dlsym(lib_gl, "glXDestroyContext");
	PFN_glXGetProcAddressARB fn_get_proc = (PFN_glXGetProcAddressARB)dlsym(lib_gl, "glXGetProcAddressARB");
	if (!fn_get_proc) fn_get_proc = (PFN_glXGetProcAddressARB)dlsym(lib_gl, "glXGetProcAddress");

	PFN_XFree fn_xfree = (PFN_XFree)(lib_x11 ? dlsym(lib_x11, "XFree") : dlsym(RTLD_DEFAULT, "XFree"));
	PFN_XSync fn_xsync = (PFN_XSync)(lib_x11 ? dlsym(lib_x11, "XSync") : dlsym(RTLD_DEFAULT, "XSync"));
	PFN_XSetErrorHandler fn_set_err = (PFN_XSetErrorHandler)(lib_x11 ? dlsym(lib_x11, "XSetErrorHandler") : dlsym(RTLD_DEFAULT, "XSetErrorHandler"));

	if (!fn_get_dpy || !fn_get_ctx || !fn_get_draw || !fn_choose_fbc || !fn_make_current || !fn_destroy_ctx || !fn_get_proc) {
		ERR_PRINT("SharedGL43Context: Required GLX symbols missing.");
		return false;
	}

	PFN_glXCreateContextAttribsARB fn_create_attribs = (PFN_glXCreateContextAttribsARB)fn_get_proc((const unsigned char *)"glXCreateContextAttribsARB");
	if (!fn_create_attribs) {
		ERR_PRINT("SharedGL43Context: glXCreateContextAttribsARB unavailable.");
		return false;
	}

	void *dpy = fn_get_dpy();
	void *main_ctx = fn_get_ctx();
	unsigned long draw_drawable = fn_get_draw();
	unsigned long read_drawable = fn_get_read ? fn_get_read() : draw_drawable;
	if (!dpy || !main_ctx || !draw_drawable) {
		ERR_PRINT("SharedGL43Context: No active GLX context to share with.");
		return false;
	}

	int screen = 0;
	int fbconfig_id = 0;
	if (fn_query_ctx) {
		fn_query_ctx(dpy, main_ctx, GLX_SCREEN_EXT, &screen);
		if (fn_query_ctx(dpy, main_ctx, GLX_FBCONFIG_ID_EXT, &fbconfig_id) != 0) {
			fbconfig_id = 0;
		}
	}

	void **configs = nullptr;
	int n_configs = 0;
	if (fbconfig_id != 0) {
		const int fb_id_attribs[] = {
			GLX_FBCONFIG_ID_EXT, fbconfig_id,
			0
		};
		configs = fn_choose_fbc(dpy, screen, fb_id_attribs, &n_configs);
	}
	if (!configs || n_configs == 0) {
		const int fb_fallback_attribs[] = {
			GLX_RENDER_TYPE_EXT, GLX_RGBA_BIT_EXT,
			GLX_DRAWABLE_TYPE_EXT, GLX_WINDOW_BIT_EXT | GLX_PBUFFER_BIT_EXT,
			0
		};
		configs = fn_choose_fbc(dpy, screen, fb_fallback_attribs, &n_configs);
	}
	if (!configs || n_configs == 0) {
		ERR_PRINT("SharedGL43Context: Failed to find matching GLXFBConfig.");
		return false;
	}

	void *chosen_cfg = configs[0];
	if (fn_xfree) {
		fn_xfree(configs);
	}

	const int ctx_attribs[] = {
		GLX_CONTEXT_MAJOR_VERSION_ARB_EXT, 4,
		GLX_CONTEXT_MINOR_VERSION_ARB_EXT, 3,
		GLX_CONTEXT_PROFILE_MASK_ARB_EXT, GLX_CONTEXT_CORE_PROFILE_BIT_ARB_EXT,
		0
	};

	s_x11_ctx_error = false;
	XErrorHandlerFn prev_handler = fn_set_err ? fn_set_err(s_x11_ctx_error_handler) : nullptr;
	void *ctx43 = fn_create_attribs(dpy, chosen_cfg, main_ctx, 1, ctx_attribs);
	if (fn_xsync) {
		fn_xsync(dpy, 0);
	}
	if (fn_set_err) {
		fn_set_err(prev_handler);
	}

	if (!ctx43 || s_x11_ctx_error) {
		if (ctx43) {
			fn_destroy_ctx(dpy, ctx43);
		}
		ERR_PRINT("SharedGL43Context: Failed to create shared OpenGL 4.3 Core GLX context.");
		return false;
	}

	bool bound = false;
	if (fn_create_pbuf) {
		const int pbuf_attribs[] = {
			GLX_PBUFFER_WIDTH_EXT, 1,
			GLX_PBUFFER_HEIGHT_EXT, 1,
			0
		};
		pbuffer = fn_create_pbuf(dpy, chosen_cfg, pbuf_attribs);
		if (pbuffer) {
			use_pbuffer = true;
			bound = (fn_make_current(dpy, pbuffer, pbuffer, ctx43) != 0);
			if (!bound) {
				use_pbuffer = false;
				if (fn_destroy_pbuf) {
					fn_destroy_pbuf(dpy, pbuffer);
				}
				pbuffer = 0;
			}
		}
	}
	if (!bound) {
		unsigned long test_draw = draw_drawable;
		unsigned long test_read = read_drawable;
		bound = (fn_make_current(dpy, test_draw, test_read, ctx43) != 0);
	}

	if (!bound) {
		fn_make_current(dpy, draw_drawable, read_drawable, main_ctx);
		if (pbuffer && fn_destroy_pbuf) {
			fn_destroy_pbuf(dpy, pbuffer);
			pbuffer = 0;
		}
		fn_destroy_ctx(dpy, ctx43);
		ERR_PRINT("SharedGL43Context: Failed to activate shared OpenGL 4.3 GLX context.");
		return false;
	}

	bool procs_ok = _load_gl43_procs();
	fn_make_current(dpy, draw_drawable, read_drawable, main_ctx);

	if (!procs_ok) {
		if (pbuffer && fn_destroy_pbuf) {
			fn_destroy_pbuf(dpy, pbuffer);
			pbuffer = 0;
		}
		fn_destroy_ctx(dpy, ctx43);
		ERR_PRINT("SharedGL43Context: OpenGL 4.3 compute entry points not found.");
		return false;
	}

	x_display = dpy;
	gl43_ctx = ctx43;
	available = true;
	print_verbose("SharedGL43Context: Created shared OpenGL 4.3 Core context (GLX).");
	return true;
#else
	ERR_PRINT("SharedGL43Context: Not supported on this platform.");
	return false;
#endif
}

void SharedGL43Context::shutdown() {
	if (!available) {
		return;
	}
#if defined(WINDOWS_ENABLED)
	if (gl43_rc) {
		wglDeleteContext((HGLRC)gl43_rc);
		gl43_rc = nullptr;
	}
#elif defined(X11_ENABLED)
	if (lib_gl && x_display) {
		PFN_glXDestroyContext fn_destroy_ctx = (PFN_glXDestroyContext)dlsym(lib_gl, "glXDestroyContext");
		PFN_glXDestroyPbuffer fn_destroy_pbuf = (PFN_glXDestroyPbuffer)dlsym(lib_gl, "glXDestroyPbuffer");
		if (gl43_ctx && fn_destroy_ctx) {
			fn_destroy_ctx(x_display, gl43_ctx);
			gl43_ctx = nullptr;
		}
		if (pbuffer && fn_destroy_pbuf) {
			fn_destroy_pbuf(x_display, pbuffer);
			pbuffer = 0;
		}
	}
	if (lib_gl) {
		dlclose(lib_gl);
		lib_gl = nullptr;
	}
	if (lib_x11) {
		dlclose(lib_x11);
		lib_x11 = nullptr;
	}
#endif
	{
		MutexLock lock(cache_mutex);
		program_binary_cache.clear();
	}
	available = false;
	attempted = false;
	nest_depth = 0;
}

bool SharedGL43Context::begin() {
	if (!attempted) {
		initialize();
	}
	if (!available || Thread::get_caller_id() != gl_thread_id) {
		return false;
	}

	if (nest_depth == 0) {
#if defined(WINDOWS_ENABLED)
		HDC cur_dc = wglGetCurrentDC();
		HGLRC cur_rc = wglGetCurrentContext();
		if (!cur_dc || !cur_rc) {
			return false;
		}
		saved_dc = (void *)cur_dc;
		saved_rc = (void *)cur_rc;

		if (cur_rc != (HGLRC)gl43_rc) {
			void *sync_obj = _sync_before_switch();
			if (!wglMakeCurrent(cur_dc, (HGLRC)gl43_rc)) {
				return false;
			}
			_sync_after_switch(sync_obj);
		}
#elif defined(X11_ENABLED)
		PFN_glXGetCurrentDisplay fn_get_dpy = (PFN_glXGetCurrentDisplay)dlsym(lib_gl, "glXGetCurrentDisplay");
		PFN_glXGetCurrentContext fn_get_ctx = (PFN_glXGetCurrentContext)dlsym(lib_gl, "glXGetCurrentContext");
		PFN_glXGetCurrentDrawable fn_get_draw = (PFN_glXGetCurrentDrawable)dlsym(lib_gl, "glXGetCurrentDrawable");
		PFN_glXGetCurrentReadDrawable fn_get_read = (PFN_glXGetCurrentReadDrawable)dlsym(lib_gl, "glXGetCurrentReadDrawable");
		PFN_glXMakeContextCurrent fn_make_current = (PFN_glXMakeContextCurrent)dlsym(lib_gl, "glXMakeContextCurrent");

		void *cur_dpy = fn_get_dpy ? fn_get_dpy() : x_display;
		void *cur_ctx = fn_get_ctx ? fn_get_ctx() : nullptr;
		unsigned long cur_draw = fn_get_draw ? fn_get_draw() : 0;
		unsigned long cur_read = fn_get_read ? fn_get_read() : cur_draw;
		if (!cur_dpy || !cur_ctx || !fn_make_current) {
			return false;
		}

		saved_display = cur_dpy;
		saved_draw = cur_draw;
		saved_read = cur_read;
		saved_ctx = cur_ctx;

		if (cur_ctx != gl43_ctx) {
			void *sync_obj = _sync_before_switch();
			unsigned long target_draw = use_pbuffer ? pbuffer : cur_draw;
			unsigned long target_read = use_pbuffer ? pbuffer : cur_read;
			if (!fn_make_current(x_display, target_draw, target_read, gl43_ctx)) {
				return false;
			}
			_sync_after_switch(sync_obj);
		}
#endif
	}

	nest_depth++;
	return true;
}

void SharedGL43Context::end() {
	if (nest_depth <= 0) {
		return;
	}
	nest_depth--;
	if (nest_depth > 0) {
		return;
	}

#if defined(WINDOWS_ENABLED)
	if (saved_rc && saved_rc != gl43_rc) {
		void *sync_obj = _sync_before_switch();
		wglMakeCurrent((HDC)saved_dc, (HGLRC)saved_rc);
		_sync_after_switch(sync_obj);
	}
	saved_dc = nullptr;
	saved_rc = nullptr;
#elif defined(X11_ENABLED)
	if (saved_ctx && saved_ctx != gl43_ctx) {
		PFN_glXMakeContextCurrent fn_make_current = (PFN_glXMakeContextCurrent)dlsym(lib_gl, "glXMakeContextCurrent");
		if (fn_make_current) {
			void *sync_obj = _sync_before_switch();
			fn_make_current(saved_display ? saved_display : x_display, saved_draw, saved_read, saved_ctx);
			_sync_after_switch(sync_obj);
		}
	}
	saved_display = nullptr;
	saved_draw = 0;
	saved_read = 0;
	saved_ctx = nullptr;
#endif
}

void SharedGL43Context::dispatch_compute(uint32_t p_groups_x, uint32_t p_groups_y, uint32_t p_groups_z) const {
	if (fn_dispatch_compute) {
		((PFN_glDispatchCompute)fn_dispatch_compute)(p_groups_x, p_groups_y, p_groups_z);
	}
}

void SharedGL43Context::memory_barrier(uint32_t p_barriers) const {
	if (fn_memory_barrier) {
		((PFN_glMemoryBarrier)fn_memory_barrier)(p_barriers);
	}
}

void SharedGL43Context::bind_image_texture(uint32_t p_unit, uint32_t p_texture, int32_t p_level, bool p_layered, int32_t p_layer, uint32_t p_access, uint32_t p_format) const {
	if (fn_bind_image_texture) {
		((PFN_glBindImageTexture)fn_bind_image_texture)(p_unit, p_texture, p_level, p_layered ? GL_TRUE : GL_FALSE, p_layer, p_access, p_format);
	}
}

void SharedGL43Context::patch_parameter_i(uint32_t p_pname, int32_t p_value) const {
	if (fn_patch_parameter_i) {
		((PFN_glPatchParameteri)fn_patch_parameter_i)((GLenum)p_pname, (GLint)p_value);
	}
}

void SharedGL43Context::gen_transform_feedbacks(int p_count, uint32_t *r_ids) const {
	if (fn_gen_transform_feedbacks) {
		((PFN_glGenTransformFeedbacks)fn_gen_transform_feedbacks)((GLsizei)p_count, (GLuint *)r_ids);
	}
}

void SharedGL43Context::delete_transform_feedbacks(int p_count, const uint32_t *p_ids) const {
	if (fn_delete_transform_feedbacks) {
		((PFN_glDeleteTransformFeedbacks)fn_delete_transform_feedbacks)((GLsizei)p_count, (const GLuint *)p_ids);
	}
}

void SharedGL43Context::bind_transform_feedback(uint32_t p_target, uint32_t p_id) const {
	if (fn_bind_transform_feedback) {
		((PFN_glBindTransformFeedback)fn_bind_transform_feedback)((GLenum)p_target, (GLuint)p_id);
	}
}

void SharedGL43Context::draw_transform_feedback(uint32_t p_mode, uint32_t p_id) const {
	if (fn_draw_transform_feedback) {
		((PFN_glDrawTransformFeedback)fn_draw_transform_feedback)((GLenum)p_mode, (GLuint)p_id);
	}
}

void *SharedGL43Context::create_fence() const {
	if (!fn_fence_sync) {
		return nullptr;
	}
	void *sync_obj = ((PFN_glFenceSync)fn_fence_sync)(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
	glFlush();
	return sync_obj;
}

bool SharedGL43Context::wait_fence(void *p_sync, uint64_t p_timeout_ns) const {
	if (!p_sync) {
		return true;
	}
	if (!fn_client_wait_sync) {
		if (fn_delete_sync) {
			((PFN_glDeleteSync)fn_delete_sync)(p_sync);
		}
		return true;
	}
	uint32_t res = ((PFN_glClientWaitSync)fn_client_wait_sync)(p_sync, GL_SYNC_FLUSH_COMMANDS_BIT, p_timeout_ns);
	if (res == GL_TIMEOUT_EXPIRED) {
		return false;
	}
	if (fn_delete_sync) {
		((PFN_glDeleteSync)fn_delete_sync)(p_sync);
	}
	return true;
}

void SharedGL43Context::delete_fence(void *p_sync) const {
	if (p_sync && fn_delete_sync) {
		((PFN_glDeleteSync)fn_delete_sync)(p_sync);
	}
}

bool SharedGL43Context::_is_shader_cache_enabled() const {
	if (!program_binary_supported) {
		return false;
	}
	if (ProjectSettings::get_singleton() && ProjectSettings::get_singleton()->has_setting("rendering/quality/shaders/gl43_shader_cache")) {
		return bool(ProjectSettings::get_singleton()->get("rendering/quality/shaders/gl43_shader_cache"));
	}
	return true;
}

std::string SharedGL43Context::_make_cache_key(const char *p_kind, const char *p_src_a, const char *p_src_b) const {
	String payload = driver_signature + "\n" + String::utf8(p_kind ? p_kind : "") + "\n" + String::utf8(p_src_a ? p_src_a : "");
	if (p_src_b) {
		payload += "\n---\n" + String::utf8(p_src_b);
	}
	CharString hex = payload.sha256_text().ascii();
	return std::string(hex.get_data());
}

uint32_t SharedGL43Context::_try_load_cached_program(const std::string &p_key) {
	if (!_is_shader_cache_enabled()) {
		return 0;
	}

	CachedBinary bin;
	bool found_ram = false;
	{
		MutexLock lock(cache_mutex);
		auto it = program_binary_cache.find(p_key);
		if (it != program_binary_cache.end() && !it->second.data.empty()) {
			bin = it->second;
			found_ram = true;
		}
	}

	String key_str = String::utf8(p_key.c_str());
	String file_path = "user://shader_cache/gl43/" + key_str + ".bin";

	if (!found_ram && OS::get_singleton() && !OS::get_singleton()->get_user_data_dir().empty()) {
		FileAccess *f = FileAccess::open(file_path, FileAccess::READ);
		if (f) {
			uint32_t magic = f->get_32();
			uint32_t ver = f->get_32();
			uint32_t fmt = f->get_32();
			uint32_t sz = f->get_32();
			if (magic == GL43_CACHE_MAGIC && ver == GL43_CACHE_VERSION && sz > 0 && sz <= 64u * 1024u * 1024u) {
				bin.format = fmt;
				bin.data.resize(sz);
				uint64_t got = f->get_buffer(bin.data.data(), sz);
				if (got != sz) {
					bin.data.clear();
				}
			}
			memdelete(f);

			if (!bin.data.empty()) {
				MutexLock lock(cache_mutex);
				program_binary_cache[p_key] = bin;
			}
		}
	}

	if (bin.data.empty()) {
		return 0;
	}

	GLuint prog = glCreateProgram();
	((PFN_glProgramBinary)fn_program_binary)(prog, (GLenum)bin.format, bin.data.data(), (GLsizei)bin.data.size());

	GLint ok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		glDeleteProgram(prog);
		{
			MutexLock lock(cache_mutex);
			program_binary_cache.erase(p_key);
		}
		if (OS::get_singleton() && !OS::get_singleton()->get_user_data_dir().empty()) {
			DirAccessRef dir = DirAccess::create(DirAccess::ACCESS_USERDATA);
			if (dir && dir->file_exists(file_path)) {
				dir->remove(file_path);
			}
		}
		return 0;
	}

	return (uint32_t)prog;
}

void SharedGL43Context::_store_cached_program(const std::string &p_key, uint32_t p_program) {
	if (!_is_shader_cache_enabled() || p_program == 0) {
		return;
	}

	GLint bin_len = 0;
	glGetProgramiv((GLuint)p_program, GL_PROGRAM_BINARY_LENGTH, &bin_len);
	if (bin_len <= 0) {
		return;
	}

	CachedBinary bin;
	bin.data.resize((size_t)bin_len);
	GLsizei actual_len = 0;
	GLenum bin_fmt = 0;
	((PFN_glGetProgramBinary)fn_get_program_binary)((GLuint)p_program, bin_len, &actual_len, &bin_fmt, bin.data.data());
	if (actual_len <= 0) {
		return;
	}
	bin.data.resize((size_t)actual_len);
	bin.format = (uint32_t)bin_fmt;

	{
		MutexLock lock(cache_mutex);
		program_binary_cache[p_key] = bin;
	}

	if (OS::get_singleton() && !OS::get_singleton()->get_user_data_dir().empty()) {
		DirAccessRef dir = DirAccess::create(DirAccess::ACCESS_USERDATA);
		if (dir) {
			if (!dir->dir_exists("user://shader_cache/gl43")) {
				dir->make_dir_recursive("shader_cache/gl43");
			}
			String file_path = "user://shader_cache/gl43/" + String::utf8(p_key.c_str()) + ".bin";
			FileAccess *f = FileAccess::open(file_path, FileAccess::WRITE);
			if (f) {
				f->store_32(GL43_CACHE_MAGIC);
				f->store_32(GL43_CACHE_VERSION);
				f->store_32(bin.format);
				f->store_32((uint32_t)bin.data.size());
				f->store_buffer(bin.data.data(), (uint64_t)bin.data.size());
				memdelete(f);
			}
		}
	}
}

uint32_t SharedGL43Context::link_compute_program_cached(const char *p_cs_src, const char *p_tag, const char *p_label, String *r_raw_error) {
	if (!p_cs_src) {
		return 0;
	}
	ScopedScope gl43;
	if (!gl43.is_active()) {
		return 0;
	}

	std::string key = _make_cache_key("COMP", p_cs_src, nullptr);
	uint32_t cached = _try_load_cached_program(key);
	if (cached != 0) {
		return cached;
	}

	GLuint cs = glCreateShader(GL_COMPUTE_SHADER);
	glShaderSource(cs, 1, &p_cs_src, nullptr);
	glCompileShader(cs);

	GLint ok = 0;
	glGetShaderiv(cs, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log_buf[4096];
		glGetShaderInfoLog(cs, sizeof(log_buf), nullptr, log_buf);
		glDeleteShader(cs);
		String raw = String::utf8(log_buf).strip_edges();
		if (r_raw_error) {
			*r_raw_error = raw;
		} else {
			ERR_PRINT(String(p_tag) + " " + p_label + " shader compile error:\n" + raw);
		}
		return 0;
	}

	GLuint prog = glCreateProgram();
	glAttachShader(prog, cs);
	if (_is_shader_cache_enabled()) {
		((PFN_glProgramParameteri)fn_program_parameter_i)(prog, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
	}
	glLinkProgram(prog);
	glDeleteShader(cs);

	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log_buf[4096];
		glGetProgramInfoLog(prog, sizeof(log_buf), nullptr, log_buf);
		glDeleteProgram(prog);
		String raw = String::utf8(log_buf).strip_edges();
		if (r_raw_error) {
			*r_raw_error = raw;
		} else {
			ERR_PRINT(String(p_tag) + " " + p_label + " link error:\n" + raw);
		}
		return 0;
	}

	_store_cached_program(key, (uint32_t)prog);
	return (uint32_t)prog;
}

uint32_t SharedGL43Context::link_vf_program_cached(const char *p_vs_src, const char *p_fs_src, const char *p_tag, const char *p_label, String *r_raw_error) {
	if (!p_vs_src || !p_fs_src) {
		return 0;
	}
	ScopedScope gl43;
	if (!gl43.is_active()) {
		return 0;
	}

	std::string key = _make_cache_key("VF", p_vs_src, p_fs_src);
	uint32_t cached = _try_load_cached_program(key);
	if (cached != 0) {
		return cached;
	}

	auto compile_stage = [&](GLenum p_type, const char *p_src, const char *p_stage_name) -> GLuint {
		GLuint s = glCreateShader(p_type);
		glShaderSource(s, 1, &p_src, nullptr);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			char log_buf[4096];
			glGetShaderInfoLog(s, sizeof(log_buf), nullptr, log_buf);
			glDeleteShader(s);
			String raw = String::utf8(log_buf).strip_edges();
			if (r_raw_error) {
				*r_raw_error = raw;
			} else {
				ERR_PRINT(String(p_tag) + " " + p_label + " " + p_stage_name + " compile error:\n" + raw);
			}
			return 0;
		}
		return s;
	};

	GLuint vs = compile_stage(GL_VERTEX_SHADER, p_vs_src, "vertex");
	GLuint fs = compile_stage(GL_FRAGMENT_SHADER, p_fs_src, "fragment");
	if (!vs || !fs) {
		if (vs) glDeleteShader(vs);
		if (fs) glDeleteShader(fs);
		return 0;
	}

	GLuint prog = glCreateProgram();
	glAttachShader(prog, vs);
	glAttachShader(prog, fs);
	if (_is_shader_cache_enabled()) {
		((PFN_glProgramParameteri)fn_program_parameter_i)(prog, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
	}
	glLinkProgram(prog);
	glDeleteShader(vs);
	glDeleteShader(fs);

	GLint ok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log_buf[4096];
		glGetProgramInfoLog(prog, sizeof(log_buf), nullptr, log_buf);
		glDeleteProgram(prog);
		String raw = String::utf8(log_buf).strip_edges();
		if (r_raw_error) {
			*r_raw_error = raw;
		} else {
			ERR_PRINT(String(p_tag) + " " + p_label + " link error:\n" + raw);
		}
		return 0;
	}

	_store_cached_program(key, (uint32_t)prog);
	return (uint32_t)prog;
}

uint32_t SharedGL43Context::link_graphics_program_cached(const char *p_vs_src, const char *p_tcs_src, const char *p_tes_src, const char *p_gs_src, const char *p_fs_src, const char *p_tag, const char *p_label, String *r_raw_error, int *r_failed_stage, const Vector<String> *p_tf_varyings) {
	if (r_failed_stage) {
		*r_failed_stage = -1;
	}
	if (!p_vs_src || !p_fs_src) {
		return 0;
	}
	ScopedScope gl43;
	if (!gl43.is_active()) {
		return 0;
	}

	String tf_key;
	if (p_tf_varyings && !p_tf_varyings->empty()) {
		for (int i = 0; i < p_tf_varyings->size(); i++) {
			tf_key += (*p_tf_varyings)[i] + ";";
		}
	}

	String combined_pre = String::utf8(p_vs_src) +
			"\n--TCS--\n" + String::utf8(p_tcs_src ? p_tcs_src : "") +
			"\n--TES--\n" + String::utf8(p_tes_src ? p_tes_src : "") +
			"\n--GS--\n" + String::utf8(p_gs_src ? p_gs_src : "") +
			"\n--TF--\n" + tf_key;
	CharString pre_utf8 = combined_pre.utf8();
	std::string key = _make_cache_key("GFX43", pre_utf8.get_data(), p_fs_src);
	uint32_t cached = _try_load_cached_program(key);
	if (cached != 0) {
		return cached;
	}

	auto compile_stage = [&](GLenum p_type, const char *p_src, const char *p_stage_name, int p_stage_idx) -> GLuint {
		GLuint s = glCreateShader(p_type);
		glShaderSource(s, 1, &p_src, nullptr);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		if (!ok) {
			char log_buf[4096];
			glGetShaderInfoLog(s, sizeof(log_buf), nullptr, log_buf);
			glDeleteShader(s);
			String raw = String::utf8(log_buf).strip_edges();
			if (r_failed_stage) {
				*r_failed_stage = p_stage_idx;
			}
			if (r_raw_error) {
				*r_raw_error = raw;
			} else {
				ERR_PRINT(String(p_tag) + " " + p_label + " " + p_stage_name + " compile error:\n" + raw);
			}
			return 0;
		}
		return s;
	};

	GLuint vs = compile_stage(GL_VERTEX_SHADER, p_vs_src, "vertex", 0);
	GLuint tcs = (vs && p_tcs_src && p_tcs_src[0]) ? compile_stage(GL_TESS_CONTROL_SHADER, p_tcs_src, "tess_control", 1) : 0;
	GLuint tes = (vs && (!p_tcs_src || tcs) && p_tes_src && p_tes_src[0]) ? compile_stage(GL_TESS_EVALUATION_SHADER, p_tes_src, "tess_eval", 2) : 0;
	GLuint gs = (vs && (!p_tcs_src || tcs) && (!p_tes_src || tes) && p_gs_src && p_gs_src[0]) ? compile_stage(GL_GEOMETRY_SHADER, p_gs_src, "geometry", 3) : 0;
	GLuint fs = (vs && (!p_tcs_src || tcs) && (!p_tes_src || tes) && (!p_gs_src || gs)) ? compile_stage(GL_FRAGMENT_SHADER, p_fs_src, "fragment", 4) : 0;

	if (!vs || (p_tcs_src && p_tcs_src[0] && !tcs) || (p_tes_src && p_tes_src[0] && !tes) || (p_gs_src && p_gs_src[0] && !gs) || !fs) {
		if (vs) glDeleteShader(vs);
		if (tcs) glDeleteShader(tcs);
		if (tes) glDeleteShader(tes);
		if (gs) glDeleteShader(gs);
		if (fs) glDeleteShader(fs);
		return 0;
	}

	GLuint prog = glCreateProgram();
	glAttachShader(prog, vs);
	if (tcs) glAttachShader(prog, tcs);
	if (tes) glAttachShader(prog, tes);
	if (gs) glAttachShader(prog, gs);
	glAttachShader(prog, fs);
	if (p_tf_varyings && !p_tf_varyings->empty()) {
		Vector<CharString> utf8_names;
		Vector<const char *> ptrs;
		utf8_names.resize(p_tf_varyings->size());
		ptrs.resize(p_tf_varyings->size());
		for (int i = 0; i < p_tf_varyings->size(); i++) {
			utf8_names.write[i] = (*p_tf_varyings)[i].utf8();
			ptrs.write[i] = utf8_names[i].get_data();
		}
		glTransformFeedbackVaryings(prog, ptrs.size(), ptrs.ptr(), GL_INTERLEAVED_ATTRIBS);
	}
	if (_is_shader_cache_enabled()) {
		((PFN_glProgramParameteri)fn_program_parameter_i)(prog, GL_PROGRAM_BINARY_RETRIEVABLE_HINT, GL_TRUE);
	}
	glLinkProgram(prog);
	glDeleteShader(vs);
	if (tcs) glDeleteShader(tcs);
	if (tes) glDeleteShader(tes);
	if (gs) glDeleteShader(gs);
	glDeleteShader(fs);

	GLint ok = 0;
	glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log_buf[4096];
		glGetProgramInfoLog(prog, sizeof(log_buf), nullptr, log_buf);
		glDeleteProgram(prog);
		String raw = String::utf8(log_buf).strip_edges();
		if (r_failed_stage) {
			*r_failed_stage = 5;
		}
		if (r_raw_error) {
			*r_raw_error = raw;
		} else {
			ERR_PRINT(String(p_tag) + " " + p_label + " link error:\n" + raw);
		}
		return 0;
	}

	_store_cached_program(key, (uint32_t)prog);
	return (uint32_t)prog;
}

void SharedGL43Context::clear_shader_cache() {
	{
		MutexLock lock(cache_mutex);
		program_binary_cache.clear();
	}
	if (OS::get_singleton() && !OS::get_singleton()->get_user_data_dir().empty()) {
		DirAccessRef dir = DirAccess::open("user://shader_cache/gl43");
		if (dir) {
			dir->list_dir_begin();
			String fn = dir->get_next();
			while (!fn.empty()) {
				if (!dir->current_is_dir() && fn.ends_with(".bin")) {
					dir->remove(fn);
				}
				fn = dir->get_next();
			}
			dir->list_dir_end();
		}
	}
}
