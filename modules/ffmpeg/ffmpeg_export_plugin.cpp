// SPDX-License-Identifier: MPL-2.0

#include "ffmpeg_export_plugin.h"

#ifdef TOOLS_ENABLED

#include "core/os/dir_access.h"
#include "core/os/os.h"
#include "core/print_string.h"
#include "core/project_settings.h"
#include "editor/editor_settings.h"

EditorExportFFmpeg::EditorExportFFmpeg() {
}

void EditorExportFFmpeg::_export_begin(const Set<String> &p_features, bool p_debug, const String &p_path, int p_flags) {
	if (p_path.empty()) {
		return;
	}

	String target_dir = p_path.get_base_dir();
	bool is_windows = p_features.has("Windows") || p_features.has("windows");
	bool is_linux = p_features.has("X11") || p_features.has("x11") || p_features.has("Server") || p_features.has("server") || p_features.has("linuxbsd");

	if (!is_windows && !is_linux) {
		return;
	}

	Vector<String> search_dirs;

	// 1. Directory of the running editor binary (bin/lib/ and bin/)
	String exec_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	if (!exec_dir.empty()) {
		search_dirs.push_back(exec_dir.plus_file("lib"));
		search_dirs.push_back(exec_dir);
	}

	// 2. Export templates directory
	if (EditorSettings::get_singleton()) {
		String templates_dir = EditorSettings::get_singleton()->get_templates_dir();
		if (!templates_dir.empty()) {
			search_dirs.push_back(templates_dir);
		}
	}

	// 3. FFMPEG_DIR environment variable (if set in CI or locally)
	String ffmpeg_env = OS::get_singleton()->get_environment("FFMPEG_DIR");
	if (!ffmpeg_env.empty()) {
		search_dirs.push_back(ffmpeg_env.plus_file("bin"));
		search_dirs.push_back(ffmpeg_env.plus_file("lib"));
		search_dirs.push_back(ffmpeg_env);
	}

	// 4. Project root and res://bin
	search_dirs.push_back(ProjectSettings::get_singleton()->globalize_path("res://"));
	search_dirs.push_back(ProjectSettings::get_singleton()->globalize_path("res://bin"));

	Error err;
	Set<String> copied_files;

	for (int d = 0; d < search_dirs.size(); d++) {
		String sdir = search_dirs[d];
		DirAccess *da = DirAccess::open(sdir, &err);
		if (!da) {
			continue;
		}

		da->list_dir_begin();
		String fname = da->get_next();
		while (!fname.empty()) {
			if (!da->current_is_dir() && !copied_files.has(fname)) {
				bool should_copy = false;

				if (is_windows) {
					String fn_lower = fname.to_lower();
					if (fn_lower.ends_with(".dll")) {
						if (fn_lower.begins_with("av") || fn_lower.begins_with("sw") ||
								fn_lower.begins_with("libass") || fn_lower.begins_with("ass") ||
								fn_lower.begins_with("postproc")) {
							should_copy = true;
						}
					}
				} else if (is_linux) {
					if (fname.find(".so") != -1) {
						if (fname.begins_with("libav") || fname.begins_with("libsw") ||
								fname.begins_with("libass") || fname.begins_with("libpostproc")) {
							should_copy = true;
						}
					}
				}

				if (should_copy) {
					String dst_dir = is_linux ? target_dir.plus_file("lib") : target_dir;
					if (is_linux && !da->dir_exists(dst_dir)) {
						da->make_dir_recursive(dst_dir);
					}

					String src_file = sdir.plus_file(fname);
					String dst_file = dst_dir.plus_file(fname);

					if (src_file != dst_file) {
						Error copy_err = da->copy(src_file, dst_file);
						if (copy_err == OK) {
							copied_files.insert(fname);
							print_line(vformat("[FFmpeg Export] Copied %s to %s", fname, dst_dir));
						} else {
							WARN_PRINT(vformat("[FFmpeg Export] Failed to copy %s to %s", src_file, dst_file));
						}
					}
				}
			}
			fname = da->get_next();
		}
		da->list_dir_end();
		memdelete(da);
	}
}

#endif // TOOLS_ENABLED
