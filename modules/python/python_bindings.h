#ifndef PYTHON_BINDINGS_H
#define PYTHON_BINDINGS_H

#include "core/list.h"
#include "core/map.h"
#include "core/object.h"
#include "core/string_name.h"
#include "core/variant.h"

struct _object;
typedef struct _object PyObject;

// Module initialization hook for PyImport_AppendInittab("godot", ...).
extern "C" PyObject *PyInit_godot();

// Called during PythonLanguage::init() / finish().
void godot_py_init_bindings();
void godot_py_finish_bindings();

// Global constants / singletons / autoloads exposed in `import godot`.
void godot_py_inject_global(const StringName &p_name, const Variant &p_value);
void godot_py_remove_global(const StringName &p_name);

// Variant <-> PyObject conversions (caller must hold the GIL).
PyObject *godot_variant_to_pyobject(const Variant &p_var, int p_depth = 0);
Variant godot_pyobject_to_variant(PyObject *p_obj, bool *r_ok = nullptr, int p_depth = 0);

// Helpers for Godot strings <-> PyObject (caller must hold the GIL).
PyObject *godot_string_to_py(const String &p_str);
String godot_py_to_string(PyObject *p_obj);
String godot_py_fetch_traceback();

// Script class / instance helpers (caller must hold the GIL).
struct PythonScriptMeta {
	bool valid = false;
	bool is_tool = false;
	StringName base_type;
	PyObject *py_class = nullptr; // borrowed during extraction, caller may INCREF
	List<PropertyInfo> properties_order;
	Map<StringName, PropertyInfo> properties_info;
	Map<StringName, Variant> property_defaults;
	Map<StringName, MethodInfo> methods;
	Map<StringName, MethodInfo> signals;
	Map<StringName, Variant> constants;
};

struct PythonASTSymbol {
	enum Kind {
		SYMBOL_CLASS,
		SYMBOL_FUNCTION,
		SYMBOL_PROPERTY,
		SYMBOL_SIGNAL,
	};
	Kind kind = SYMBOL_FUNCTION;
	String name;
	String class_name;
	String base_class;
	Vector<String> args;
	int line = 1;
};

struct PythonASTInfo {
	bool ok = false;
	int error_line = 1;
	int error_col = 1;
	String error_msg;
	Vector<PythonASTSymbol> symbols;
};

bool godot_py_inspect_ast(const String &p_source, PythonASTInfo &r_info);
bool godot_py_extract_script_meta(PyObject *p_module_dict, const String &p_path, PythonScriptMeta &r_meta);
PyObject *godot_py_create_script_instance_object(PyObject *p_py_class, Object *p_owner, const PythonScriptMeta &p_meta, class PythonScriptInstance *p_psi);
void godot_py_detach_script_instance_object(PyObject *p_py_instance);

// Returns true if p_obj has a Godot Reference holder or needs refcount transition.
void godot_py_on_refcount_incremented(PyObject *p_py_instance, class PythonScriptInstance *p_psi);
bool godot_py_on_refcount_decremented(PyObject *p_py_instance, class PythonScriptInstance *p_psi);

// Direct Python-side property get/set without triggering tp_getattro/tp_setattro recursion.
bool godot_py_instance_set(PyObject *p_py_instance, const StringName &p_name, const Variant &p_value, bool p_is_script_prop);
bool godot_py_instance_get(PyObject *p_py_instance, const StringName &p_name, Variant &r_ret);

// Check if a method name is defined on the Python script MRO (not native C++ Godot base).
bool godot_py_has_script_method(PyObject *p_py_instance, const StringName &p_method);
PyObject *godot_py_get_script_method(PyObject *p_py_instance, const StringName &p_method);

#endif // PYTHON_BINDINGS_H
