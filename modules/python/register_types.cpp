#include "register_types.h"

#include "core/class_db.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "python_language.h"
#include "python_script.h"

#ifdef TOOLS_ENABLED
#include "core/os/dir_access.h"
#include "core/os/file_access.h"
#include "editor/editor_export.h"
#include "editor/editor_node.h"
#include "editor/plugins/script_editor_plugin.h"
#include "editor/python_highlighter.h"

class EditorExportPython : public EditorExportPlugin {
	GDCLASS(EditorExportPython, EditorExportPlugin);

	void _collect_py_files(const String &p_dir, Set<String> &r_files) {
		DirAccess *da = DirAccess::open(p_dir);
		if (!da) {
			return;
		}
		da->list_dir_begin();
		String name = da->get_next();
		while (!name.empty()) {
			if (name != "." && name != ".." && name != ".import" && name != ".git") {
				String full = p_dir.plus_file(name);
				if (da->current_is_dir()) {
					_collect_py_files(full, r_files);
				} else if (name.get_extension().to_lower() == "py") {
					r_files.insert(full);
				}
			}
			name = da->get_next();
		}
		da->list_dir_end();
		memdelete(da);
	}

public:
	virtual void _export_begin(const Set<String> &p_features, bool p_debug, const String &p_path, int p_flags) {
		const Ref<EditorExportPreset> &preset = get_export_preset();
		if (preset.is_valid() && preset->get_export_filter() != EditorExportPreset::EXPORT_ALL_RESOURCES) {
			// Ensure imported helper .py modules not attached directly to scenes are still packed.
			Vector<String> already = preset->get_files_to_export();
			Set<String> already_set;
			for (int i = 0; i < already.size(); i++) {
				already_set.insert(already[i]);
			}
			Set<String> py_files;
			_collect_py_files("res://", py_files);
			for (Set<String>::Element *E = py_files.front(); E; E = E->next()) {
				if (!already_set.has(E->get())) {
					Vector<uint8_t> data = FileAccess::get_file_as_array(E->get());
					if (!data.empty()) {
						add_file(E->get(), data, false);
					}
				}
			}
		}

		// Optional: if project provides res://python_runtime/, bundle any shared libraries in it.
		if (DirAccess::exists("res://python_runtime")) {
			DirAccess *da = DirAccess::open("res://python_runtime");
			if (da) {
				da->list_dir_begin();
				String f = da->get_next();
				while (!f.empty()) {
					if (!da->current_is_dir() && (f.ends_with(".dll") || f.ends_with(".so") || f.find(".so.") != -1)) {
						Vector<String> tags;
						add_shared_object(String("res://python_runtime").plus_file(f), tags);
					}
					f = da->get_next();
				}
				da->list_dir_end();
				memdelete(da);
			}
		}
	}
};

static void _python_editor_init() {
	Ref<EditorExportPython> py_export;
	py_export.instance();
	EditorExport::get_singleton()->add_export_plugin(py_export);
}
#endif // TOOLS_ENABLED

static PythonLanguage *script_language_python = nullptr;
static Ref<ResourceFormatLoaderPythonScript> resource_loader_python;
static Ref<ResourceFormatSaverPythonScript> resource_saver_python;

void register_python_types() {
	ClassDB::register_class<PythonScript>();

	script_language_python = memnew(PythonLanguage);
	ScriptServer::register_language(script_language_python);

	resource_loader_python.instance();
	ResourceLoader::add_resource_format_loader(resource_loader_python);

	resource_saver_python.instance();
	ResourceSaver::add_resource_format_saver(resource_saver_python);

#ifdef TOOLS_ENABLED
	ScriptEditor::register_create_syntax_highlighter_function(PythonSyntaxHighlighter::create);
	EditorNode::add_init_callback(_python_editor_init);
#endif // TOOLS_ENABLED
}

void unregister_python_types() {
	if (script_language_python) {
		ScriptServer::unregister_language(script_language_python);
		memdelete(script_language_python);
		script_language_python = nullptr;
	}

	if (resource_loader_python.is_valid()) {
		ResourceLoader::remove_resource_format_loader(resource_loader_python);
		resource_loader_python.unref();
	}

	if (resource_saver_python.is_valid()) {
		ResourceSaver::remove_resource_format_saver(resource_saver_python);
		resource_saver_python.unref();
	}
}
