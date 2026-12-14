// SPDX-License-Identifier: MPL-2.0

#include "register_types.h"

#include "core/class_db.h"
#include "core/io/resource_loader.h"
#include "video_stream_ffmpeg.h"

static Ref<ResourceFormatLoaderFFmpeg> resource_loader_ffmpeg;

void register_ffmpeg_types() {
	resource_loader_ffmpeg.instance();
	ResourceLoader::add_resource_format_loader(resource_loader_ffmpeg);

	ClassDB::register_class<VideoStreamFFmpeg>();
}

void unregister_ffmpeg_types() {
	ResourceLoader::remove_resource_format_loader(resource_loader_ffmpeg);
	resource_loader_ffmpeg.unref();
}
