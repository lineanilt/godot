// SPDX-License-Identifier: MPL-2.0
#ifndef SHARED_GL43_CONTEXT_H
#define SHARED_GL43_CONTEXT_H

#include "core/os/mutex.h"
#include "core/os/thread.h"
#include "core/ustring.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class SharedGL43Context {
public:
	struct ScopedScope {
		bool active = false;

		ScopedScope() {
			active = SharedGL43Context::get_singleton()->begin();
		}

		~ScopedScope() {
			if (active) {
				SharedGL43Context::get_singleton()->end();
			}
		}

		bool is_active() const { return active; }
	};

private:
	bool attempted = false;
	bool available = false;
	Thread::ID gl_thread_id = 0;
	int nest_depth = 0;

#if defined(WINDOWS_ENABLED)
	void *gl43_rc = nullptr;
	void *saved_dc = nullptr;
	void *saved_rc = nullptr;
#elif defined(X11_ENABLED)
	void *x_display = nullptr;
	void *gl43_ctx = nullptr;
	unsigned long pbuffer = 0;
	bool use_pbuffer = false;
	void *saved_display = nullptr;
	unsigned long saved_draw = 0;
	unsigned long saved_read = 0;
	void *saved_ctx = nullptr;
	void *lib_gl = nullptr;
	void *lib_x11 = nullptr;
#endif

	struct CachedBinary {
		uint32_t format = 0;
		std::vector<uint8_t> data;
	};

	mutable Mutex cache_mutex;
	std::unordered_map<std::string, CachedBinary> program_binary_cache;
	String driver_signature;
	bool program_binary_supported = false;

	void *fn_dispatch_compute = nullptr;
	void *fn_memory_barrier = nullptr;
	void *fn_bind_image_texture = nullptr;
	void *fn_fence_sync = nullptr;
	void *fn_wait_sync = nullptr;
	void *fn_client_wait_sync = nullptr;
	void *fn_delete_sync = nullptr;
	void *fn_get_program_binary = nullptr;
	void *fn_program_binary = nullptr;
	void *fn_program_parameter_i = nullptr;
	void *fn_patch_parameter_i = nullptr;
	void *fn_gen_transform_feedbacks = nullptr;
	void *fn_delete_transform_feedbacks = nullptr;
	void *fn_bind_transform_feedback = nullptr;
	void *fn_draw_transform_feedback = nullptr;

	bool _load_gl43_procs();
	void *_sync_before_switch();
	void _sync_after_switch(void *p_sync);
	bool _is_shader_cache_enabled() const;
	std::string _make_cache_key(const char *p_kind, const char *p_src_a, const char *p_src_b) const;
	uint32_t _try_load_cached_program(const std::string &p_key);
	void _store_cached_program(const std::string &p_key, uint32_t p_program);

public:
	static SharedGL43Context *get_singleton();

	bool initialize();
	void shutdown();
	bool is_available() const { return available; }

	bool begin();
	void end();

	void dispatch_compute(uint32_t p_groups_x, uint32_t p_groups_y, uint32_t p_groups_z) const;
	void memory_barrier(uint32_t p_barriers) const;
	void bind_image_texture(uint32_t p_unit, uint32_t p_texture, int32_t p_level, bool p_layered, int32_t p_layer, uint32_t p_access, uint32_t p_format) const;
	void patch_parameter_i(uint32_t p_pname, int32_t p_value) const;
	void gen_transform_feedbacks(int p_count, uint32_t *r_ids) const;
	void delete_transform_feedbacks(int p_count, const uint32_t *p_ids) const;
	void bind_transform_feedback(uint32_t p_target, uint32_t p_id) const;
	void draw_transform_feedback(uint32_t p_mode, uint32_t p_id) const;

	void *create_fence() const;
	bool wait_fence(void *p_sync, uint64_t p_timeout_ns = 16000000ULL) const;
	void delete_fence(void *p_sync) const;

	uint32_t link_compute_program_cached(const char *p_cs_src, const char *p_tag, const char *p_label, String *r_raw_error = nullptr);
	uint32_t link_vf_program_cached(const char *p_vs_src, const char *p_fs_src, const char *p_tag, const char *p_label, String *r_raw_error = nullptr);
	uint32_t link_graphics_program_cached(const char *p_vs_src, const char *p_tcs_src, const char *p_tes_src, const char *p_gs_src, const char *p_fs_src, const char *p_tag, const char *p_label, String *r_raw_error = nullptr, int *r_failed_stage = nullptr, const Vector<String> *p_tf_varyings = nullptr);
	void clear_shader_cache();
};

#endif // SHARED_GL43_CONTEXT_H
