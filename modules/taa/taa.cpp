// SPDX-License-Identifier: MPL-2.0
#include "taa.h"
#include "taa_shaders.h"

#include "core/engine.h"
#include "core/math/math_funcs.h"
#include "core/os/os.h"
#include "core/project_settings.h"
#include "drivers/gles3/rasterizer_storage_gles3.h"
#include "drivers/gles3/shared_gl43_context.h"
#include "scene/3d/camera.h"
#include "scene/gui/viewport_container.h"
#include "scene/main/scene_tree.h"
#include "scene/main/viewport.h"
#include "servers/visual/visual_server_globals.h"
#include "servers/visual_server.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_node.h"
#include "editor/plugins/spatial_editor_plugin.h"
#endif

#ifndef GL_SHADER_IMAGE_ACCESS_BARRIER_BIT
#define GL_SHADER_IMAGE_ACCESS_BARRIER_BIT 0x00000020
#endif
#ifndef GL_TEXTURE_FETCH_BARRIER_BIT
#define GL_TEXTURE_FETCH_BARRIER_BIT 0x00000008
#endif
#ifndef GL_READ_ONLY
#define GL_READ_ONLY 0x88B8
#endif
#ifndef GL_WRITE_ONLY
#define GL_WRITE_ONLY 0x88B9
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_RGBA16F
#define GL_RGBA16F 0x881A
#endif
#ifndef GL_FRAMEBUFFER_SRGB
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#endif
#ifndef GL_READ_FRAMEBUFFER
#define GL_READ_FRAMEBUFFER 0x8CA8
#endif
#ifndef GL_DRAW_FRAMEBUFFER
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#endif

namespace {

static float halton_seq(int p_index, int p_base) {
	float f = 1.0f;
	float r = 0.0f;
	int i = p_index;
	while (i > 0) {
		f /= (float)p_base;
		r += f * (float)(i % p_base);
		i /= p_base;
	}
	return r;
}

static void find_all_active_viewports(std::vector<std::pair<Viewport *, Camera *>> &r_out) {
	r_out.clear();
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree || !tree->get_root()) {
		return;
	}

	bool in_editor = Engine::get_singleton()->is_editor_hint();
	Node *edited_scene = nullptr;
	Viewport *scene_root_vp = nullptr;
#ifdef TOOLS_ENABLED
	if (in_editor && EditorNode::get_singleton()) {
		edited_scene = EditorNode::get_singleton()->get_edited_scene();
		scene_root_vp = EditorNode::get_singleton()->get_scene_root();
	}
#endif

	struct VpFinder {
		static void visit(Node *p_node, Viewport *p_scene_root, Node *p_edited_root, bool p_editor, std::vector<std::pair<Viewport *, Camera *>> &out) {
			if (Viewport *v = Object::cast_to<Viewport>(p_node)) {
				if (v->get_camera() != nullptr && GL43EffectHelpers::viewport_renders_effects(v) && v->get_update_mode() != Viewport::UPDATE_ONCE) {
					Size2 sz = v->get_size();
					if (p_editor) {
						ViewportContainer *vc = Object::cast_to<ViewportContainer>(v->get_parent());
						bool is_editor_vp = false;
						bool is_scene_sub_vp = false;
#ifdef TOOLS_ENABLED
						for (Node *p = vc ? vc->get_parent() : nullptr; p; p = p->get_parent()) {
							if (Object::cast_to<SpatialEditorViewport>(p)) {
								is_editor_vp = true;
								break;
							}
						}
						if (!is_editor_vp && v != p_scene_root && p_edited_root && (v == p_edited_root || p_edited_root->is_a_parent_of(v))) {
							is_scene_sub_vp = true;
						}
#endif
						if ((is_editor_vp && vc && vc->is_visible_in_tree() && sz.x >= 16 && sz.y >= 16) ||
								(is_scene_sub_vp && v->get_update_mode() != Viewport::UPDATE_DISABLED && sz.x >= 4 && sz.y >= 4)) {
							out.push_back({ v, v->get_camera() });
						}
					} else {
						if (v->get_update_mode() != Viewport::UPDATE_DISABLED && sz.x >= 4 && sz.y >= 4) {
							out.push_back({ v, v->get_camera() });
						}
					}
				}
			}
			for (int i = 0; i < p_node->get_child_count(); i++) {
				visit(p_node->get_child(i), p_scene_root, p_edited_root, p_editor, out);
			}
		}
	};

	VpFinder::visit(tree->get_root(), scene_root_vp, edited_scene, in_editor, r_out);
}

} // namespace

TAA *TAA::singleton = nullptr;

TAA::TAA() {
	singleton = this;
}

TAA::~TAA() {
	_restore_all_camera_jitters();
	if (idle_connected && SceneTree::get_singleton() && SceneTree::get_singleton()->is_connected("idle_frame", this, "_on_idle_frame")) {
		SceneTree::get_singleton()->disconnect("idle_frame", this, "_on_idle_frame");
		idle_connected = false;
	}
	if (VisualServer::get_singleton()) {
		if (VisualServer::get_singleton()->is_connected("frame_pre_draw", this, "_on_frame_pre_draw")) {
			VisualServer::get_singleton()->disconnect("frame_pre_draw", this, "_on_frame_pre_draw");
		}
		if (VisualServer::get_singleton()->is_connected("frame_post_draw", this, "_on_frame_post_draw")) {
			VisualServer::get_singleton()->disconnect("frame_post_draw", this, "_on_frame_post_draw");
		}
	}
	_unregister_scene_hook();
	_cleanup_gl_resources();
	if (singleton == this) {
		singleton = nullptr;
	}
}

void TAA::initialize() {
	_register_scene_hook();
	if (VisualServer::get_singleton()) {
		if (!VisualServer::get_singleton()->is_connected("frame_pre_draw", this, "_on_frame_pre_draw")) {
			VisualServer::get_singleton()->connect("frame_pre_draw", this, "_on_frame_pre_draw");
		}
		if (!VisualServer::get_singleton()->is_connected("frame_post_draw", this, "_on_frame_post_draw")) {
			VisualServer::get_singleton()->connect("frame_post_draw", this, "_on_frame_post_draw");
		}
	}
}

void TAA::_bind_methods() {
	ClassDB::bind_method(D_METHOD("reset_history"), &TAA::reset_history);
	ClassDB::bind_method(D_METHOD("_ensure_idle_connected"), &TAA::_ensure_idle_connected);
	ClassDB::bind_method(D_METHOD("_on_idle_frame"), &TAA::_on_idle_frame);
	ClassDB::bind_method(D_METHOD("_on_frame_pre_draw"), &TAA::_on_frame_pre_draw);
	ClassDB::bind_method(D_METHOD("_on_frame_post_draw"), &TAA::_on_frame_post_draw);
}

void TAA::_sync_project_settings() {
	bool new_enabled = GLOBAL_GET_CACHED(bool, "rendering/taa/enabled");
	bool new_editor_preview = GLOBAL_GET_CACHED(bool, "rendering/taa/editor_preview");

	if (!new_enabled && enabled) {
		_restore_all_camera_jitters();
		_detach_all_viewports();
		reset_history();
	}
	enabled = new_enabled;

	if (!new_editor_preview && editor_preview && Engine::get_singleton()->is_editor_hint()) {
		_restore_all_camera_jitters();
		_detach_all_viewports();
		reset_history();
	}
	editor_preview = new_editor_preview;

	jitter_pattern = JitterPattern(CLAMP((int)GLOBAL_GET_CACHED(int32_t, "rendering/taa/jitter_pattern"), 0, 2));
	jitter_scale = CLAMP((float)GLOBAL_GET_CACHED(float, "rendering/taa/jitter_scale"), 0.0f, 2.0f);
	history_blend = CLAMP((float)GLOBAL_GET_CACHED(float, "rendering/taa/history_blend"), 0.0f, 0.97f);
	motion_rejection = CLAMP((float)GLOBAL_GET_CACHED(float, "rendering/taa/motion_rejection"), 0.0f, 1.0f);
	variance_clipping = GLOBAL_GET_CACHED(bool, "rendering/taa/variance_clipping");
	variance_gamma = CLAMP((float)GLOBAL_GET_CACHED(float, "rendering/taa/variance_gamma"), 0.5f, 2.5f);
	catmull_rom_history = GLOBAL_GET_CACHED(bool, "rendering/taa/catmull_rom_history");
	sharpen_intensity = CLAMP((float)GLOBAL_GET_CACHED(float, "rendering/taa/sharpen_intensity"), 0.0f, 1.0f);
	alpha_scissor_support = GLOBAL_GET_CACHED(bool, "rendering/taa/alpha_scissor_support");
	cull_mask = (uint32_t)(int64_t)GLOBAL_GET_CACHED(int64_t, "rendering/taa/cull_mask");
	debug_mode = DebugMode(CLAMP((int)GLOBAL_GET_CACHED(int32_t, "rendering/taa/debug_mode"), 0, 3));
}

void TAA::_register_scene_hook() {
	if (hook_registered) {
		return;
	}
	GL43EffectHelpers::register_scene_hook(this, GL43EffectHelpers::HOOK_PRE_POST_PROCESS, 10, [this](const GL43EffectHelpers::SceneHookContext &p_ctx) {
		_on_scene_hook(p_ctx);
	});
	hook_registered = true;
}

void TAA::_unregister_scene_hook() {
	if (!hook_registered) {
		return;
	}
	GL43EffectHelpers::unregister_scene_hooks(this);
	hook_registered = false;
	_detach_all_viewports();
}

void TAA::_detach_all_viewports() {
	MutexLock lock(scene_mutex);
	for (auto &kv : viewport_states) {
		kv.second.active_composite = false;
		kv.second.history_valid = false;
	}
}

TAA::ViewportRenderState &TAA::_get_or_create_vp_state(Viewport *p_vp) {
	uint32_t key = p_vp->get_viewport_rid().get_id();
	auto it = viewport_states.find(key);
	if (it == viewport_states.end()) {
		ViewportRenderState st;
		st.velocity_texture.instance();
		it = viewport_states.emplace(key, std::move(st)).first;
	}
	if (VisualServer::get_singleton()) {
		it->second.color_tex_rid = VisualServer::get_singleton()->viewport_get_texture(p_vp->get_viewport_rid(), VS::VIEWPORT_TEXTURE_BUFFER_COLOR);
	}
	it->second.active_composite = true;
	it->second.last_seen = vp_collect_counter;
	return it->second;
}

void TAA::_prune_stale_viewports() {
	bool gl_on_thread = gl_ready && gl_thread_id == Thread::get_caller_id();
	velocity_handler.prune_stale_viewports(vp_collect_counter, gl_on_thread);

	for (auto it = viewport_states.begin(); it != viewport_states.end(); ) {
		if (it->second.last_seen != vp_collect_counter) {
			_restore_camera_jitter(it->second);
			it->second.active_composite = false;
			it->second.history_valid = false;
			if (vp_collect_counter - it->second.last_seen > 60ULL) {
				if (gl_on_thread) {
					SharedGL43Context::ScopedScope gl43;
					if (gl43.is_active()) {
						for (int h = 0; h < 2; h++) {
							if (it->second.history_tex[h]) {
								GLuint t = (GLuint)it->second.history_tex[h];
								glDeleteTextures(1, &t);
							}
						}
					}
				}
				it = viewport_states.erase(it);
				continue;
			}
		}
		++it;
	}
}

Vector2 TAA::_compute_jitter_px(uint64_t p_frame_idx) const {
	if (jitter_scale <= 0.0001f) {
		return Vector2(0.0f, 0.0f);
	}
	float jx = 0.0f;
	float jy = 0.0f;
	if (jitter_pattern == JITTER_R2) {
		float n = (float)((p_frame_idx % 64ULL) + 1ULL);
		jx = Math::fmod(n * 0.7548776662466927f, 1.0f) - 0.5f;
		jy = Math::fmod(n * 0.5698402909980532f, 1.0f) - 0.5f;
	} else {
		int period = (jitter_pattern == JITTER_HALTON_8) ? 8 : 16;
		int idx = (int)(p_frame_idx % (uint64_t)period) + 1;
		jx = halton_seq(idx, 2) - 0.5f;
		jy = halton_seq(idx, 3) - 0.5f;
	}
	return Vector2(jx * jitter_scale, jy * jitter_scale);
}

void TAA::_apply_camera_jitter(ViewportRenderState &r_state, Camera *p_cam, const Size2 &p_vp_size, const Vector2 &p_jitter_px) {
	if (!p_cam || !VisualServer::get_singleton() || p_vp_size.x < 4 || p_vp_size.y < 4) {
		return;
	}
	RID cam_rid = p_cam->get_camera();
	if (!cam_rid.is_valid()) {
		return;
	}

	if (r_state.jittered_cam_rid.is_valid() && r_state.jittered_cam_rid != cam_rid) {
		_restore_camera_jitter(r_state);
	}

	bool is_ortho = (p_cam->get_projection() == Camera::PROJECTION_ORTHOGONAL);
	float aspect = (float)(p_vp_size.x / p_vp_size.y);
	bool flip_fov = (p_cam->get_keep_aspect_mode() == Camera::KEEP_WIDTH);
	float znear = MAX(p_cam->get_znear(), 0.001f);
	float zfar = MAX(p_cam->get_zfar(), znear + 0.1f);

	r_state.jittered_cam_rid = cam_rid;
	r_state.jittered_was_ortho = is_ortho;
	r_state.jittered_fov = p_cam->get_fov();
	r_state.jittered_size = p_cam->get_size();
	r_state.jittered_near = znear;
	r_state.jittered_far = zfar;
	r_state.jittered_base_xf = p_cam->get_camera_transform();

	if (is_ortho) {
		float world_w = flip_fov ? r_state.jittered_size : (r_state.jittered_size * aspect);
		float world_h = flip_fov ? (r_state.jittered_size / MAX(aspect, 0.001f)) : r_state.jittered_size;
		Transform jxf = r_state.jittered_base_xf;
		jxf.origin += jxf.basis.get_axis(0) * (p_jitter_px.x * world_w / (float)p_vp_size.x);
		jxf.origin += jxf.basis.get_axis(1) * (p_jitter_px.y * world_h / (float)p_vp_size.y);
		VisualServer::get_singleton()->camera_set_transform(cam_rid, jxf);
	} else if (p_cam->get_projection() == Camera::PROJECTION_PERSPECTIVE) {
		float frustum_size = 2.0f * znear * Math::tan(Math::deg2rad(r_state.jittered_fov) * 0.5f);
		float near_w = flip_fov ? frustum_size : (frustum_size * aspect);
		float near_h = flip_fov ? (frustum_size / MAX(aspect, 0.001f)) : frustum_size;
		Vector2 offset(
				p_jitter_px.x * (near_w / (float)p_vp_size.x),
				p_jitter_px.y * (near_h / (float)p_vp_size.y));
		VisualServer::get_singleton()->camera_set_frustum(cam_rid, frustum_size, offset, znear, zfar);
	}
}

void TAA::_restore_camera_jitter(ViewportRenderState &r_state) {
	if (!r_state.jittered_cam_rid.is_valid() || !VisualServer::get_singleton()) {
		r_state.jittered_cam_rid = RID();
		return;
	}
	if (r_state.jittered_was_ortho) {
		VisualServer::get_singleton()->camera_set_transform(r_state.jittered_cam_rid, r_state.jittered_base_xf);
	} else {
		VisualServer::get_singleton()->camera_set_perspective(r_state.jittered_cam_rid, r_state.jittered_fov, r_state.jittered_near, r_state.jittered_far);
	}
	r_state.jittered_cam_rid = RID();
}

void TAA::_restore_all_camera_jitters() {
	for (auto &kv : viewport_states) {
		_restore_camera_jitter(kv.second);
	}
}

void TAA::_collect_scene_snapshot() {
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree || !tree->get_root()) {
		return;
	}

	vp_collect_counter++;
	std::vector<std::pair<Viewport *, Camera *>> active_vps;
	find_all_active_viewports(active_vps);
	if (active_vps.empty()) {
		MutexLock lock(scene_mutex);
		_restore_all_camera_jitters();
		_prune_stale_viewports();
		velocity_handler.reset_history();
		return;
	}

	Vector2 jitter_px = _compute_jitter_px(jitter_index++);
	Node *search_root = (Node *)tree->get_root();
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint() && EditorNode::get_singleton() && EditorNode::get_singleton()->get_scene_root()) {
		search_root = (Node *)EditorNode::get_singleton()->get_scene_root();
	}
#endif

	MutexLock lock(scene_mutex);
	velocity_handler.begin_collection();

	for (size_t vi = 0; vi < active_vps.size(); vi++) {
		Viewport *vp = active_vps[vi].first;
		Camera *vcam = active_vps[vi].second;
		Size2 vsz = vp->get_size();
		int w = (int)vsz.x;
		int h = (int)vsz.y;

		ViewportRenderState &vst = _get_or_create_vp_state(vp);
		if (vst.tex_w != w || vst.tex_h != h) {
			vst.tex_w = w;
			vst.tex_h = h;
			vst.history_valid = false;

			Ref<Image> vimg;
			vimg.instance();
			vimg->create(w, h, false, Image::FORMAT_RGBAH);
			vimg->fill(Color(0.0f, 0.0f, 0.0f, 0.0f));
			vst.velocity_texture->create_from_image(vimg, 0);
		}

		_apply_camera_jitter(vst, vcam, vsz, jitter_px);
		vst.jitter_px = jitter_px;

		velocity_handler.add_viewport_target(
				vp->get_viewport_rid().get_id(),
				vcam,
				vsz,
				w,
				h,
				true,
				1.0f,
				0.0f,
				vst.velocity_texture->get_rid(),
				vp_collect_counter);
	}
	_prune_stale_viewports();

	velocity_handler.collect_scene_meshes(search_root, cull_mask, alpha_scissor_support, true, true);
	velocity_handler.end_collection(true);
}

bool TAA::_init_gl_resources() {
	if (gl_attempted) return gl_ready;
	gl_attempted = true;
	gl_thread_id = Thread::get_caller_id();

	if (!SharedGL43Context::get_singleton() || !SharedGL43Context::get_singleton()->is_available()) {
		ERR_PRINT("TAA: Shared OpenGL 4.3 context not available.");
		return false;
	}

	if (!velocity_handler.init_gl("TAA")) {
		return false;
	}

	resolve_program = GL43EffectHelpers::link_compute_program(TAAShaders::TAA_RESOLVE_COMPUTE_GLSL, "TAA", "ResolveCompute");
	if (!resolve_program) {
		return false;
	}

	GLuint fbo = 0;
	glGenFramebuffers(1, &fbo);
	copy_read_fbo = (uint32_t)fbo;

	gl_ready = true;
	return true;
}

void TAA::_cleanup_gl_resources() {
	if (!gl_ready || gl_thread_id != Thread::get_caller_id()) {
		return;
	}

	SharedGL43Context::ScopedScope gl43;
	if (!gl43.is_active()) {
		return;
	}

	if (frame_fence) {
		SharedGL43Context::get_singleton()->delete_fence(frame_fence);
		frame_fence = nullptr;
	}

	velocity_handler.cleanup_gl();

	for (auto &kv : viewport_states) {
		for (int h = 0; h < 2; h++) {
			if (kv.second.history_tex[h]) {
				GLuint t = (GLuint)kv.second.history_tex[h];
				glDeleteTextures(1, &t);
				kv.second.history_tex[h] = 0;
			}
		}
	}

	if (copy_read_fbo) {
		GLuint f = (GLuint)copy_read_fbo;
		glDeleteFramebuffers(1, &f);
		copy_read_fbo = 0;
	}
	if (resolve_program) {
		glDeleteProgram((GLuint)resolve_program);
		resolve_program = 0;
	}

	gl_ready = false;
	gl_attempted = false;
}

void TAA::_ensure_history_textures(ViewportRenderState &r_state, int p_w, int p_h) {
	if (r_state.alloc_hist_w == p_w && r_state.alloc_hist_h == p_h && r_state.history_tex[0] != 0 && r_state.history_tex[1] != 0) {
		return;
	}
	r_state.alloc_hist_w = p_w;
	r_state.alloc_hist_h = p_h;
	r_state.history_valid = false;
	r_state.history_idx = 0;

	glActiveTexture(GL_TEXTURE0);
	GL43EffectHelpers::ensure_rgba16f_texture(r_state.history_tex[0], p_w, p_h, GL_LINEAR);
	GL43EffectHelpers::ensure_rgba16f_texture(r_state.history_tex[1], p_w, p_h, GL_LINEAR);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void TAA::_on_scene_hook(const GL43EffectHelpers::SceneHookContext &p_ctx) {
	bool in_editor = Engine::get_singleton()->is_editor_hint();
	if (!enabled || (in_editor && !editor_preview) || !gl_ready || resolve_program == 0) {
		return;
	}

	RasterizerStorageGLES3 *rs = dynamic_cast<RasterizerStorageGLES3 *>(VSG::storage);
	if (!rs) return;

	uint32_t vp_key = 0;
	RID vel_rid;
	uint32_t read_hist_tex = 0;
	uint32_t write_hist_tex = 0;
	bool hist_valid = false;
	Vector2 jpx;
	{
		MutexLock lock(scene_mutex);
		if (!velocity_handler.is_valid()) return;
		for (auto &kv : viewport_states) {
			if (kv.second.color_tex_rid == p_ctx.color_tex_rid && kv.second.active_composite && kv.second.velocity_texture.is_valid()) {
				vp_key = kv.first;
				vel_rid = kv.second.velocity_texture->get_rid();
				_ensure_history_textures(kv.second, p_ctx.width, p_ctx.height);
				read_hist_tex = kv.second.history_tex[kv.second.history_idx];
				write_hist_tex = kv.second.history_tex[1 - kv.second.history_idx];
				hist_valid = kv.second.history_valid;
				jpx = kv.second.jitter_px;
				break;
			}
		}
	}
	if (!vel_rid.is_valid() || write_hist_tex == 0) return;

	RasterizerStorageGLES3::Texture *vel_tex = rs->texture_owner.getornull(vel_rid);
	if (!vel_tex || vel_tex->tex_id == 0) return;

	SharedGL43Context *gl43_ctx = SharedGL43Context::get_singleton();

	glUseProgram((GLuint)resolve_program);
	gl43_ctx->bind_image_texture(0, write_hist_tex, 0, false, 0, GL_WRITE_ONLY, GL_RGBA16F);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, (GLuint)p_ctx.color_tex_id);
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uSceneTex"), 0);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, (GLuint)(hist_valid ? read_hist_tex : p_ctx.color_tex_id));
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uHistoryTex"), 1);

	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D, vel_tex->tex_id);
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uVelocityTex"), 2);

	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uHistoryValid"), hist_valid ? 1 : 0);
	glUniform1f(glGetUniformLocation((GLuint)resolve_program, "uHistoryBlend"), history_blend);
	glUniform1f(glGetUniformLocation((GLuint)resolve_program, "uMotionRejection"), motion_rejection);
	glUniform1f(glGetUniformLocation((GLuint)resolve_program, "uVarianceGamma"), variance_gamma);
	glUniform1f(glGetUniformLocation((GLuint)resolve_program, "uSharpenIntensity"), sharpen_intensity);
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uCatmullRom"), catmull_rom_history ? 1 : 0);
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uVarianceClipping"), variance_clipping ? 1 : 0);
	glUniform2f(glGetUniformLocation((GLuint)resolve_program, "uJitterPx"), (float)jpx.x, (float)jpx.y);
	glUniform1i(glGetUniformLocation((GLuint)resolve_program, "uDebugMode"), (int)debug_mode);

	GLuint gx = (GLuint)((p_ctx.width + 7) / 8);
	GLuint gy = (GLuint)((p_ctx.height + 7) / 8);
	gl43_ctx->dispatch_compute(gx, gy, 1);
	gl43_ctx->memory_barrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

	gl43_ctx->bind_image_texture(0, 0, 0, false, 0, GL_READ_ONLY, GL_RGBA8);

	if (hist_valid || debug_mode != DEBUG_NONE) {
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_FRAMEBUFFER_SRGB);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)copy_read_fbo);
		glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, (GLuint)write_hist_tex, 0);
		glReadBuffer(GL_COLOR_ATTACHMENT0);

		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)p_ctx.gl43_fbo);
		GLenum db = GL_COLOR_ATTACHMENT0;
		glDrawBuffers(1, &db);

		glBlitFramebuffer(0, 0, p_ctx.width, p_ctx.height, 0, 0, p_ctx.width, p_ctx.height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

		glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)p_ctx.gl43_fbo);
	}

	MutexLock lock(scene_mutex);
	auto it = viewport_states.find(vp_key);
	if (it != viewport_states.end()) {
		if (debug_mode == DEBUG_NONE) {
			it->second.history_idx = 1 - it->second.history_idx;
			it->second.history_valid = true;
		} else {
			it->second.history_valid = false;
		}
	}
}

void TAA::_ensure_idle_connected() {
	if (idle_connected || !SceneTree::get_singleton()) {
		return;
	}
	if (!SceneTree::get_singleton()->is_connected("idle_frame", this, "_on_idle_frame")) {
		SceneTree::get_singleton()->connect("idle_frame", this, "_on_idle_frame");
	}
	idle_connected = true;
}

void TAA::_on_idle_frame() {
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
	_sync_project_settings();
	if (!enabled) {
		return;
	}
	_collect_scene_snapshot();
}

void TAA::_on_frame_pre_draw() {
	if (!hook_registered) {
		return;
	}

	bool in_editor = Engine::get_singleton()->is_editor_hint();
	bool separate_rt = (!in_editor && OS::get_singleton()->get_render_thread_mode() == OS::RENDER_SEPARATE_THREAD);

	if (separate_rt) {
		if (!idle_connected) {
			call_deferred("_ensure_idle_connected");
		}
		if (!enabled) {
			return;
		}
	} else {
		_sync_project_settings();
		if (!enabled || (in_editor && !editor_preview)) {
			_restore_all_camera_jitters();
			_detach_all_viewports();
			return;
		}
		_collect_scene_snapshot();
	}

	RasterizerStorageGLES3 *rs = dynamic_cast<RasterizerStorageGLES3 *>(VSG::storage);
	if (!rs) return;

	MutexLock lock(scene_mutex);
	if (!velocity_handler.is_valid() || velocity_handler.get_viewport_targets().empty()) return;

	SharedGL43Context::ScopedScope gl43;
	if (!gl43.is_active()) {
		return;
	}

	if (frame_fence) {
		if (!SharedGL43Context::get_singleton()->wait_fence(frame_fence, 16000000ULL)) {
			return;
		}
		frame_fence = nullptr;
	}

	if (!_init_gl_resources()) {
		return;
	}

	velocity_handler.render_velocities(rs);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	glBindVertexArray(0);
	glUseProgram(0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	frame_fence = SharedGL43Context::get_singleton()->create_fence();
}

void TAA::_on_frame_post_draw() {
	if (!enabled) {
		return;
	}
	if (Engine::get_singleton()->is_editor_hint() && !editor_preview) {
		return;
	}
	if (OS::get_singleton()->get_render_thread_mode() != OS::RENDER_SEPARATE_THREAD) {
		MutexLock lock(scene_mutex);
		_restore_all_camera_jitters();
	}
}

void TAA::reset_history() {
	MutexLock lock(scene_mutex);
	for (auto &kv : viewport_states) {
		kv.second.history_valid = false;
	}
	jitter_index = 0;
	velocity_handler.reset_history();
}
