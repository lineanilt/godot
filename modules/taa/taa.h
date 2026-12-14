// SPDX-License-Identifier: MPL-2.0
#ifndef TAA_H
#define TAA_H

#include "core/math/transform.h"
#include "core/object.h"
#include "core/os/mutex.h"
#include "core/os/thread.h"
#include "drivers/gles3/gl43_effect_helpers.h"
#include "drivers/gles3/gl43_velocity_handler.h"
#include "scene/resources/texture.h"

#include <cstdint>
#include <unordered_map>

class Camera;
class Viewport;

class TAA : public Object {
	GDCLASS(TAA, Object);

public:
	enum JitterPattern {
		JITTER_HALTON_8 = 0,
		JITTER_HALTON_16 = 1,
		JITTER_R2 = 2,
	};

	enum DebugMode {
		DEBUG_NONE = 0,
		DEBUG_VELOCITY = 1,
		DEBUG_JITTER = 2,
		DEBUG_CLIP_DIFF = 3,
	};

private:
	struct ViewportRenderState {
		RID color_tex_rid;
		bool active_composite = false;
		Vector2 jitter_px;
		Ref<ImageTexture> velocity_texture;
		uint32_t history_tex[2] = { 0, 0 };
		int history_idx = 0;
		int tex_w = 0;
		int tex_h = 0;
		int alloc_hist_w = 0;
		int alloc_hist_h = 0;

		RID jittered_cam_rid;
		bool jittered_was_ortho = false;
		float jittered_fov = 70.0f;
		float jittered_size = 1.0f;
		float jittered_near = 0.05f;
		float jittered_far = 100.0f;
		Transform jittered_base_xf;

		bool history_valid = false;
		uint64_t last_seen = 0;
	};

	static TAA *singleton;

	// Cached ProjectSettings
	bool enabled = false;
	bool editor_preview = true;
	JitterPattern jitter_pattern = JITTER_HALTON_16;
	float jitter_scale = 1.0f;
	float history_blend = 0.9f;
	float motion_rejection = 0.35f;
	bool variance_clipping = true;
	float variance_gamma = 1.25f;
	bool catmull_rom_history = true;
	float sharpen_intensity = 0.35f;
	bool alpha_scissor_support = true;
	uint32_t cull_mask = 0xFFFFFFFF;
	DebugMode debug_mode = DEBUG_NONE;

	std::unordered_map<uint32_t, ViewportRenderState> viewport_states;
	uint64_t vp_collect_counter = 0;
	bool hook_registered = false;
	bool idle_connected = false;

	uint64_t jitter_index = 0;

	Mutex scene_mutex;
	GL43VelocityHandler velocity_handler;

	bool gl_attempted = false;
	bool gl_ready = false;
	Thread::ID gl_thread_id = 0;

	uint32_t resolve_program = 0;
	uint32_t copy_read_fbo = 0;
	void *frame_fence = nullptr;

	void _sync_project_settings();
	void _register_scene_hook();
	void _unregister_scene_hook();
	void _detach_all_viewports();
	ViewportRenderState &_get_or_create_vp_state(Viewport *p_vp);
	void _prune_stale_viewports();
	void _on_scene_hook(const GL43EffectHelpers::SceneHookContext &p_ctx);

	void _apply_camera_jitter(ViewportRenderState &r_state, Camera *p_cam, const Size2 &p_vp_size, const Vector2 &p_jitter_px);
	void _restore_camera_jitter(ViewportRenderState &r_state);
	void _restore_all_camera_jitters();
	Vector2 _compute_jitter_px(uint64_t p_frame_idx) const;

	bool _init_gl_resources();
	void _cleanup_gl_resources();
	void _ensure_history_textures(ViewportRenderState &r_state, int p_w, int p_h);

	void _collect_scene_snapshot();
	void _ensure_idle_connected();
	void _on_idle_frame();
	void _on_frame_pre_draw();
	void _on_frame_post_draw();

protected:
	static void _bind_methods();

public:
	static TAA *get_singleton() { return singleton; }

	TAA();
	~TAA();

	void initialize();
	void reset_history();
};

#endif // TAA_H
