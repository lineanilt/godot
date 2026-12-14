// SPDX-License-Identifier: MPL-2.0

#include "register_types.h"

#include "core/class_db.h"
#include "core/io/resource_loader.h"
#include "video_stream_ffmpeg.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_export.h"
#include "editor/editor_node.h"
#include "ffmpeg_export_plugin.h"

static Ref<EditorExportFFmpeg> ffmpeg_export_plugin;

static void _editor_init_ffmpeg() {
	if (!EditorExport::get_singleton()) {
		return;
	}
	ffmpeg_export_plugin.instance();
	EditorExport::get_singleton()->add_export_plugin(ffmpeg_export_plugin);
}
#endif

static Ref<ResourceFormatLoaderFFmpeg> resource_loader_ffmpeg;

void register_ffmpeg_types() {
	resource_loader_ffmpeg.instance();
	ResourceLoader::add_resource_format_loader(resource_loader_ffmpeg);

	ClassDB::register_class<VideoStreamFFmpeg>();

#ifdef TOOLS_ENABLED
	EditorNode::add_init_callback(_editor_init_ffmpeg);
#endif
}

void unregister_ffmpeg_types() {
#ifdef TOOLS_ENABLED
	if (ffmpeg_export_plugin.is_valid() && EditorExport::get_singleton()) {
		EditorExport::get_singleton()->remove_export_plugin(ffmpeg_export_plugin);
		ffmpeg_export_plugin.unref();
	}
#endif

	ResourceLoader::remove_resource_format_loader(resource_loader_ffmpeg);
	resource_loader_ffmpeg.unref();
}
