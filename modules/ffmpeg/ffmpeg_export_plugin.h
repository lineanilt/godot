// SPDX-License-Identifier: MPL-2.0

#ifndef FFMPEG_EXPORT_PLUGIN_H
#define FFMPEG_EXPORT_PLUGIN_H

#ifdef TOOLS_ENABLED

#include "editor/editor_export.h"

class EditorExportFFmpeg : public EditorExportPlugin {
	GDCLASS(EditorExportFFmpeg, EditorExportPlugin);

protected:
	virtual void _export_begin(const Set<String> &p_features, bool p_debug, const String &p_path, int p_flags);

public:
	EditorExportFFmpeg();
};

#endif // TOOLS_ENABLED

#endif // FFMPEG_EXPORT_PLUGIN_H
