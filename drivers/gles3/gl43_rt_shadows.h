// SPDX-License-Identifier: MPL-2.0
#ifndef GL43_RT_SHADOWS_H
#define GL43_RT_SHADOWS_H

#include "core/math/aabb.h"
#include "core/math/camera_matrix.h"
#include "core/math/transform.h"
#include "core/object.h"
#include "core/os/mutex.h"
#include "core/os/thread.h"
#include "drivers/gles3/gl43_bvh_helper.h"
#include "drivers/gles3/gl43_raytracer.h"
#include "scene/resources/material.h"
#include "scene/resources/mesh.h"
#include "scene/resources/texture.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

class MeshInstance;
class RasterizerStorageGLES3;

class GL43RTShadows : public Object {
	GDCLASS(GL43RTShadows, Object);

public:
	enum {
		MAX_LOCAL_LIGHTS = 32,
	};

	struct LightSpec {
		enum Type {
			LIGHT_DIRECTIONAL = 0,
			LIGHT_OMNI = 1,
			LIGHT_SPOT = 2,
		};

		Type type = LIGHT_DIRECTIONAL;
		Vector3 pos;
		Vector3 dir; // Directional: vector toward light; Spot: forward beam direction
		float range = 10.0f;
		float spot_cos_cutoff = 0.5f;
		float light_size = 0.0f;
		float shadow_blur = 1.0f;
		float max_distance = 120.0f;
		uint32_t shadow_cull_mask = 0xFFFFFFFF;
		bool is_square = false;
		bool is_tube = false;
	};

	struct TraceResult {
		bool valid = false;
		uint32_t dir_tex_id = 0;   // RGBA16F: rgb = directional shadow transmittance, a = linearZ
		uint32_t local_tex_id = 0; // RGBA8: 2D tile grid of 4 local lights per tile
		int trace_w = 0;
		int trace_h = 0;
		int tiles_x = 1;
		int tiles_y = 1;
		int grid_w = 0;
		int grid_h = 0;
	};

	struct GpuMaterial {
		float albedo_alpha[4];    // rgb = linear tint for alpha shadow transmission, a = base_alpha
		float uv_scale_offset[4]; // xy = uv1_scale, zw = uv1_offset
		int32_t flags[4];         // x = albedo_layer, y = alpha_mode (0=opaque,1=scissor,2=transp), z = cull_mode, w = float_bits(alpha_scissor)
	};

	struct GpuLight {
		float pos_range[4];       // xyz = world pos, w = range (or max_distance for directional)
		float dir_radius[4];      // xyz = dir (toward light for dir, beam dir for spot), w = soft radius / angle
		float params[4];          // x = type, y = spot_cos_cutoff, z = shape_flags (1=square, 2=tube), w = slot
		uint32_t masks[4];        // x = shadow_cull_mask
	};

private:
	struct RenderTargetHistory {
		uint32_t dir_work_a = 0;
		uint32_t dir_work_b = 0;
		uint32_t dir_hist[2] = { 0, 0 };

		uint32_t local_work_a = 0;
		uint32_t local_work_b = 0;
		uint32_t local_hist[2] = { 0, 0 };

		uint32_t prev_linear_depth = 0;

		int trace_w = 0;
		int trace_h = 0;
		int grid_w = 0;
		int grid_h = 0;
		int tiles_x = 0;
		int tiles_y = 0;

		bool history_valid = false;
		int history_idx = 0;
		float prev_vp_mat[16] = {};
		uint64_t last_seen_frame = 0;
	};

	static GL43RTShadows *singleton;

	// Cached ProjectSettings
	bool enabled = false;
	bool editor_preview = true;
	float resolution_scale = 1.0f;
	int samples_per_pixel = 1;
	float soft_shadow_scale = 1.0f;
	bool temporal_accumulation = true;
	float temporal_blend = 0.18f;
	int spatial_denoise_passes = 2;
	bool alpha_shadow_transmission = true;
	bool respect_material_cull_mode = true;
	float normal_bias = 0.005f;
	float ray_bias = 0.005f;
	int max_local_lights = 16;
	float mesh_cull_distance = 80.0f;
	float mesh_cull_min_angle = 0.008f;
	int max_tlas_instances = 0;
	int blas_builds_per_frame = 0;
	bool skinned_meshes = true;
	bool mesh_simplification = false;
	float mesh_simplification_ratio = 0.5f;

	struct ViewportState {
		GL43Raytracer raytracer;
		std::vector<GpuMaterial> materials;
		RenderTargetHistory hist;
		bool snapshot_valid = false;
		uint64_t last_seen_collect = 0;
	};

	// Scene snapshot & BVH state
	Mutex scene_mutex;
	GL43TextureArrayPool tex_pool;
	uint64_t collect_counter = 0;
	bool idle_connected = false;
	bool settings_registered = false;
	bool initialized = false;

	// OpenGL 4.3 resources
	bool gl_failed = false;
	bool gl_ready = false;
	int gl_init_step = 0;
	Thread::ID gl_thread_id = 0;
	uint64_t frame_counter = 0;

	uint32_t trace_program = 0;
	uint32_t temporal_program = 0;
	uint32_t denoise_program = 0;
	uint32_t dummy_white_tex = 0;

	uint32_t ssbo_materials = 0;
	uint32_t ssbo_lights = 0;

	std::unordered_map<uint64_t, ViewportState> vp_states;

	GL43Raytracer::SimplificationConfig _get_simplification_config() const;
	bool _init_gl_resources();
	void _cleanup_gl_resources();
	void _ensure_rt_textures(RenderTargetHistory &r_hist, int p_trace_w, int p_trace_h, int p_tiles_x, int p_tiles_y);
	void _delete_rt_textures(RenderTargetHistory &r_hist);
	void _prune_stale_viewports_gl();

	void _ensure_idle_connected();
	void _on_idle_frame();

protected:
	static void _bind_methods();

public:
	static GL43RTShadows *get_singleton();
	static void register_project_settings();

	GL43RTShadows();
	~GL43RTShadows();

	void initialize();
	void finalize();
	void sync_settings();
	void collect_scene_snapshot();
	void invalidate_geometry();
	void reset_history();

	bool is_active() const;
	bool is_ready() const { return is_active() && gl_ready; }
	void step_gl_init();
	int get_max_local_lights() const { return max_local_lights; }
	float get_resolution_scale() const { return resolution_scale; }

	TraceResult trace_scene(
			RasterizerStorageGLES3 *p_storage,
			uint64_t p_rt_key,
			uint32_t p_scene_depth_tex_id,
			int p_width,
			int p_height,
			const Transform &p_cam_transform,
			const CameraMatrix &p_cam_projection,
			const LightSpec *p_dir_light,
			const LightSpec *p_local_lights,
			int p_local_light_count);

	TraceResult trace_directional_only(
			RasterizerStorageGLES3 *p_storage,
			uint64_t p_rt_key,
			uint32_t p_scene_depth_tex_id,
			int p_width,
			int p_height,
			const Transform &p_cam_transform,
			const CameraMatrix &p_cam_projection,
			const LightSpec &p_dir_light);
};

#endif // GL43_RT_SHADOWS_H
