#include "python_api.h"

#include "python_script.h"
#include "python_language.h"

#include "core/engine.h"
#include "core/os/file_access.h"
#include "core/os/os.h"

// ============================================================================
// PythonScriptInstance
// ============================================================================

PythonScriptInstance::PythonScriptInstance(Object *p_owner, Ref<PythonScript> p_script, PyObject *p_existing_py) :
		owner(p_owner),
		script(p_script),
		py_instance(nullptr),
		owns_py_ref(false) {
	if (script.is_valid()) {
		script->instances.insert(owner);
	}

	if (p_existing_py) {
		py_instance = p_existing_py;
		owns_py_ref = false; // Created from Python; Python caller holds ref + ref_holder
		return;
	}

	PythonGILGuard gil;
	if (!gil.is_acquired() || script.is_null() || !script->py_class) {
		return;
	}

	PythonScriptMeta meta;
	meta.property_defaults = script->property_defaults;
	py_instance = godot_py_create_script_instance_object(script->py_class, owner, meta, this);
	owns_py_ref = (py_instance != nullptr);
}

PythonScriptInstance::~PythonScriptInstance() {
	if (script.is_valid() && owner) {
		script->instances.erase(owner);
	}

	if (py_instance && PythonLanguage::is_python_initialized()) {
		PythonGILGuard gil;
		PyObject *inst = py_instance;
		bool had_ref = owns_py_ref;
		py_instance = nullptr;
		owns_py_ref = false;
		godot_py_detach_script_instance_object(inst);
		if (had_ref) {
			Py_DECREF(inst);
		}
	}
}

bool PythonScriptInstance::set(const StringName &p_name, const Variant &p_value) {
	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		return false;
	}
	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		return false;
	}
	bool is_script_prop = script.is_valid() && script->properties_info.has(p_name);
	return godot_py_instance_set(py_instance, p_name, p_value, is_script_prop);
}

bool PythonScriptInstance::get(const StringName &p_name, Variant &r_ret) const {
	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		return false;
	}
	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		return false;
	}
	return godot_py_instance_get(py_instance, p_name, r_ret);
}

void PythonScriptInstance::get_property_list(List<PropertyInfo> *p_properties) const {
	if (script.is_valid()) {
		script->get_script_property_list(p_properties);
	}
}

Variant::Type PythonScriptInstance::get_property_type(const StringName &p_name, bool *r_is_valid) const {
	if (script.is_valid() && script->properties_info.has(p_name)) {
		if (r_is_valid) {
			*r_is_valid = true;
		}
		return script->properties_info[p_name].type;
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return Variant::NIL;
}

void PythonScriptInstance::get_method_list(List<MethodInfo> *p_list) const {
	if (script.is_valid()) {
		script->get_script_method_list(p_list);
	}
}

bool PythonScriptInstance::has_method(const StringName &p_method) const {
	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		return false;
	}
	PythonGILGuard gil;
	return godot_py_has_script_method(py_instance, p_method);
}

Variant PythonScriptInstance::call(const StringName &p_method, const Variant **p_args, int p_argcount, Variant::CallError &r_error) {
	r_error.error = Variant::CallError::CALL_OK;

	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		r_error.error = Variant::CallError::CALL_ERROR_INSTANCE_IS_NULL;
		return Variant();
	}

	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		r_error.error = Variant::CallError::CALL_ERROR_INSTANCE_IS_NULL;
		return Variant();
	}

	PyObject *method_obj = godot_py_get_script_method(py_instance, p_method);
	if (!method_obj) {
		r_error.error = Variant::CallError::CALL_ERROR_INVALID_METHOD;
		return Variant();
	}

	PyObject *args_tuple = PyTuple_New(p_argcount);
	if (!args_tuple) {
		Py_DECREF(method_obj);
		PyErr_Clear();
		r_error.error = Variant::CallError::CALL_ERROR_INVALID_METHOD;
		return Variant();
	}

	for (int i = 0; i < p_argcount; i++) {
		PyObject *py_arg = p_args[i] ? godot_variant_to_pyobject(*p_args[i]) : nullptr;
		if (!py_arg) {
			PyErr_Clear();
			Py_INCREF(Py_None);
			py_arg = Py_None;
		}
		PyTuple_SET_ITEM(args_tuple, i, py_arg);
	}

	PyObject *py_ret = PyObject_CallObject(method_obj, args_tuple);
	Py_DECREF(args_tuple);
	Py_DECREF(method_obj);

	if (!py_ret) {
		String tb = godot_py_fetch_traceback();
		String path = script.is_valid() ? script->get_path() : String("<python>");
		ERR_PRINT("Error calling Python method '" + String(p_method) + "' in " + path + ":\n" + tb);
		return Variant();
	}

	bool ok = true;
	Variant ret = godot_pyobject_to_variant(py_ret, &ok);
	Py_DECREF(py_ret);
	if (!ok) {
		PyErr_Clear();
	}
	return ret;
}

void PythonScriptInstance::notification(int p_notification) {
	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		return;
	}
	PythonGILGuard gil;
	if (!gil.is_acquired() || !godot_py_has_script_method(py_instance, "_notification")) {
		return;
	}
	Variant arg(p_notification);
	const Variant *argptr = &arg;
	Variant::CallError ce;
	call("_notification", &argptr, 1, ce);
}

String PythonScriptInstance::to_string(bool *r_valid) {
	if (!py_instance || !PythonLanguage::is_python_initialized()) {
		if (r_valid) {
			*r_valid = false;
		}
		return String();
	}
	PythonGILGuard gil;
	if (godot_py_has_script_method(py_instance, "_to_string")) {
		Variant::CallError ce;
		Variant ret = call("_to_string", nullptr, 0, ce);
		if (ce.error == Variant::CallError::CALL_OK) {
			if (r_valid) {
				*r_valid = true;
			}
			return String(ret);
		}
	}
	if (r_valid) {
		*r_valid = false;
	}
	return String();
}

void PythonScriptInstance::refcount_incremented() {
	if (py_instance && PythonLanguage::is_python_initialized()) {
		PythonGILGuard gil;
		godot_py_on_refcount_incremented(py_instance, this);
	}
}

bool PythonScriptInstance::refcount_decremented() {
	if (py_instance && PythonLanguage::is_python_initialized()) {
		PythonGILGuard gil;
		return godot_py_on_refcount_decremented(py_instance, this);
	}
	return true;
}

Ref<Script> PythonScriptInstance::get_script() const {
	return script;
}

ScriptLanguage *PythonScriptInstance::get_language() {
	return PythonLanguage::get_singleton();
}

// ============================================================================
// PythonScript
// ============================================================================

PythonScript::PythonScript() :
		valid(false),
		tool(false),
		py_module(nullptr),
		py_class(nullptr) {
}

PythonScript::~PythonScript() {
	_clear_py_objects();
}

void PythonScript::_clear_py_objects() {
	if (PythonLanguage::is_python_initialized()) {
		PythonGILGuard gil;
		Py_CLEAR(py_class);
		Py_CLEAR(py_module);
	} else {
		py_class = nullptr;
		py_module = nullptr;
	}
}

void PythonScript::_bind_methods() {
}

bool PythonScript::can_instance() const {
#ifdef TOOLS_ENABLED
	return valid && (tool || ScriptServer::is_scripting_enabled());
#else
	return valid;
#endif
}

bool PythonScript::inherits_script(const Ref<Script> &p_script) const {
	if (p_script == this) {
		return true;
	}
	Ref<PythonScript> other = p_script;
	if (other.is_null() || !py_class || !other->py_class) {
		return false;
	}
	PythonGILGuard gil;
	return PyType_IsSubtype((PyTypeObject *)py_class, (PyTypeObject *)other->py_class) != 0;
}

StringName PythonScript::get_instance_base_type() const {
	return base_type;
}

ScriptInstance *PythonScript::instance_create(Object *p_this) {
	if (!can_instance()) {
		return nullptr;
	}
	return memnew(PythonScriptInstance(p_this, Ref<PythonScript>(this)));
}

PythonScriptInstance *PythonScript::_create_instance_for_existing_py_object(Object *p_owner, PyObject *p_py_obj) {
	return memnew(PythonScriptInstance(p_owner, Ref<PythonScript>(this), p_py_obj));
}

PlaceHolderScriptInstance *PythonScript::placeholder_instance_create(Object *p_this) {
#ifdef TOOLS_ENABLED
	PlaceHolderScriptInstance *si = memnew(PlaceHolderScriptInstance(PythonLanguage::get_singleton(), Ref<Script>(this), p_this));
	placeholders.insert(si);
	_update_exports();
	return si;
#else
	return nullptr;
#endif
}

void PythonScript::_placeholder_erased(PlaceHolderScriptInstance *p_placeholder) {
	placeholders.erase(p_placeholder);
}

bool PythonScript::instance_has(const Object *p_this) const {
	return instances.has(const_cast<Object *>(p_this));
}

bool PythonScript::has_source_code() const {
	return !source.empty();
}

String PythonScript::get_source_code() const {
	return source;
}

void PythonScript::set_source_code(const String &p_code) {
	source = p_code;
}

Error PythonScript::reload(bool p_keep_state) {
	if (!PythonLanguage::is_python_initialized()) {
		return ERR_UNCONFIGURED;
	}

	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		return ERR_UNAVAILABLE;
	}

	valid = false;
	tool = false;
	base_type = StringName();
	properties_order.clear();
	properties_info.clear();
	property_defaults.clear();
	methods.clear();
	signals.clear();
	constants.clear();
	member_lines.clear();
	_clear_py_objects();

	String path = get_path();
	String filename = path.empty() ? "<godot_python_script>" : path;
	String mod_name = path.empty()
			? ("_godot_py_anon_" + itos((int64_t)get_instance_id()))
			: ("_godot_py_" + path.replace("res://", "").replace("/", "_").replace(".", "_"));

	CharString src_utf8 = source.utf8();
	CharString file_utf8 = filename.utf8();

	PyObject *code_obj = Py_CompileStringExFlags(src_utf8.get_data(), file_utf8.get_data(), Py_file_input, nullptr, -1);
	if (!code_obj) {
		String tb = godot_py_fetch_traceback();
		ERR_PRINT("Python syntax error in " + filename + ":\n" + tb);
		return ERR_PARSE_ERROR;
	}

	PyObject *mod = PyModule_New(mod_name.utf8().get_data());
	if (!mod) {
		Py_DECREF(code_obj);
		PyErr_Clear();
		return ERR_CANT_CREATE;
	}

	PyObject *mod_dict = PyModule_GetDict(mod); // borrowed
	PyObject *builtins = PyEval_GetBuiltins(); // borrowed
	PyDict_SetItemString(mod_dict, "__builtins__", builtins);
	PyObject *py_file = godot_string_to_py(filename);
	PyDict_SetItemString(mod_dict, "__file__", py_file);
	Py_DECREF(py_file);

	PyObject *exec_res = PyEval_EvalCode(code_obj, mod_dict, mod_dict);
	Py_DECREF(code_obj);

	if (!exec_res) {
		String tb = godot_py_fetch_traceback();
		ERR_PRINT("Python execution error in " + filename + ":\n" + tb);
		Py_DECREF(mod);
		return ERR_SCRIPT_FAILED;
	}
	Py_DECREF(exec_res);

	PythonScriptMeta meta;
	if (!godot_py_extract_script_meta(mod_dict, path, meta)) {
		ERR_PRINT("No class inheriting from a `godot` class was found in " + filename);
		Py_DECREF(mod);
		return ERR_INVALID_DATA;
	}

	py_module = mod; // takes ownership
	py_class = meta.py_class;
	Py_INCREF(py_class);

	// Stamp the Script ObjectID so instantiating `MyClass()` in Python attaches this Script.
	PyObject *sid = PyLong_FromUnsignedLongLong((uint64_t)get_instance_id());
	PyDict_SetItemString(((PyTypeObject *)py_class)->tp_dict, "__godot_script_id__", sid);
	Py_DECREF(sid);
	PyType_Modified((PyTypeObject *)py_class);

	valid = true;
	tool = meta.is_tool;
	base_type = meta.base_type;
	properties_order = meta.properties_order;
	properties_info = meta.properties_info;
	property_defaults = meta.property_defaults;
	methods = meta.methods;
	signals = meta.signals;
	constants = meta.constants;

	PythonASTInfo ast_info;
	if (godot_py_inspect_ast(source, ast_info) && ast_info.ok) {
		for (int i = 0; i < ast_info.symbols.size(); i++) {
			const PythonASTSymbol &s = ast_info.symbols[i];
			if (!member_lines.has(StringName(s.name))) {
				member_lines[StringName(s.name)] = s.line;
			}
		}
	}

	_update_exports();

	return OK;
}

void PythonScript::_update_exports() {
#ifdef TOOLS_ENABLED
	if (!valid) {
		return;
	}
	List<PropertyInfo> props;
	get_script_property_list(&props);
	for (Set<PlaceHolderScriptInstance *>::Element *E = placeholders.front(); E; E = E->next()) {
		E->get()->update(props, property_defaults);
	}
#endif
}

void PythonScript::update_exports() {
	_update_exports();
}

bool PythonScript::has_method(const StringName &p_method) const {
	return methods.has(p_method);
}

MethodInfo PythonScript::get_method_info(const StringName &p_method) const {
	if (methods.has(p_method)) {
		return methods[p_method];
	}
	return MethodInfo();
}

bool PythonScript::is_tool() const {
	return tool;
}

bool PythonScript::is_valid() const {
	return valid;
}

ScriptLanguage *PythonScript::get_language() const {
	return PythonLanguage::get_singleton();
}

bool PythonScript::has_script_signal(const StringName &p_signal) const {
	return signals.has(p_signal);
}

void PythonScript::get_script_signal_list(List<MethodInfo> *r_signals) const {
	for (const Map<StringName, MethodInfo>::Element *E = signals.front(); E; E = E->next()) {
		r_signals->push_back(E->get());
	}
}

bool PythonScript::get_property_default_value(const StringName &p_property, Variant &r_value) const {
	if (property_defaults.has(p_property)) {
		r_value = property_defaults[p_property];
		return true;
	}
	return false;
}

void PythonScript::get_script_method_list(List<MethodInfo> *p_list) const {
	for (const Map<StringName, MethodInfo>::Element *E = methods.front(); E; E = E->next()) {
		p_list->push_back(E->get());
	}
}

void PythonScript::get_script_property_list(List<PropertyInfo> *p_list) const {
	for (const List<PropertyInfo>::Element *E = properties_order.front(); E; E = E->next()) {
		p_list->push_back(E->get());
	}
}

int PythonScript::get_member_line(const StringName &p_member) const {
	if (member_lines.has(p_member)) {
		return member_lines[p_member];
	}
	return -1;
}

void PythonScript::get_constants(Map<StringName, Variant> *p_constants) {
	if (!p_constants) {
		return;
	}
	for (const Map<StringName, Variant>::Element *E = constants.front(); E; E = E->next()) {
		(*p_constants)[E->key()] = E->get();
	}
}

void PythonScript::get_members(Set<StringName> *p_members) {
	if (!p_members) {
		return;
	}
	for (const List<PropertyInfo>::Element *E = properties_order.front(); E; E = E->next()) {
		p_members->insert(E->get().name);
	}
}

Error PythonScript::load_source_code(const String &p_path) {
	Error err = OK;
	FileAccess *f = FileAccess::open(p_path, FileAccess::READ, &err);
	if (!f || err != OK) {
		if (f) {
			memdelete(f);
		}
		return err != OK ? err : ERR_CANT_OPEN;
	}

	uint64_t len = f->get_len();
	Vector<uint8_t> buf;
	buf.resize((int)len + 1);
	if (len > 0) {
		f->get_buffer(buf.ptrw(), len);
	}
	buf.write[(int)len] = 0;
	memdelete(f);

	String s;
	if (s.parse_utf8((const char *)buf.ptr(), (int)len)) {
		return ERR_PARSE_ERROR;
	}
	source = s;
	return OK;
}

// ============================================================================
// ResourceFormatLoaderPythonScript & ResourceFormatSaverPythonScript
// ============================================================================

RES ResourceFormatLoaderPythonScript::load(const String &p_path, const String &p_original_path, Error *r_error, bool p_no_subresource_cache) {
	Ref<PythonScript> script;
	script.instance();

	String local_path = p_original_path.empty() ? p_path : p_original_path;
	script->set_path(local_path);

	Error err = script->load_source_code(p_path);
	if (err != OK) {
		if (r_error) {
			*r_error = err;
		}
		return RES();
	}

	err = script->reload();
	if (r_error) {
		*r_error = err;
	}
	if (err != OK) {
		// Return script resource anyway if tools are enabled so editor can open/fix syntax errors
#ifdef TOOLS_ENABLED
		return script;
#else
		return RES();
#endif
	}

	return script;
}

void ResourceFormatLoaderPythonScript::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("py");
}

bool ResourceFormatLoaderPythonScript::handles_type(const String &p_type) const {
	return (p_type == "Script" || p_type == "PythonScript");
}

String ResourceFormatLoaderPythonScript::get_resource_type(const String &p_path) const {
	if (p_path.get_extension().to_lower() == "py") {
		return "PythonScript";
	}
	return "";
}

Error ResourceFormatSaverPythonScript::save(const String &p_path, const RES &p_resource, uint32_t p_flags) {
	Ref<PythonScript> script = p_resource;
	ERR_FAIL_COND_V(script.is_null(), ERR_INVALID_PARAMETER);

	String source = script->get_source_code();
	Error err = OK;
	FileAccess *f = FileAccess::open(p_path, FileAccess::WRITE, &err);
	if (!f || err != OK) {
		if (f) {
			memdelete(f);
		}
		return err != OK ? err : ERR_CANT_OPEN;
	}
	CharString utf8 = source.utf8();
	f->store_buffer((const uint8_t *)utf8.get_data(), utf8.length());
	memdelete(f);

	if (ScriptServer::is_reload_scripts_on_save_enabled()) {
		script->reload();
	}
	return OK;
}

void ResourceFormatSaverPythonScript::get_recognized_extensions(const RES &p_resource, List<String> *p_extensions) const {
	if (Object::cast_to<PythonScript>(*p_resource)) {
		p_extensions->push_back("py");
	}
}

bool ResourceFormatSaverPythonScript::recognize(const RES &p_resource) const {
	return Object::cast_to<PythonScript>(*p_resource) != nullptr;
}
