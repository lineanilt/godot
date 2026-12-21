#ifndef PYTHON_SCRIPT_H
#define PYTHON_SCRIPT_H

#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/script_language.h"
#include "python_bindings.h"

class PythonScript;

class PythonScriptInstance : public ScriptInstance {
	friend class PythonScript;

	Object *owner;
	Ref<PythonScript> script;
	PyObject *py_instance;
	bool owns_py_ref;

public:
	PyObject *get_py_instance() const { return py_instance; }
	void _clear_py_instance() {
		py_instance = nullptr;
		owns_py_ref = false;
	}
	bool _get_owns_py_ref() const { return owns_py_ref; }
	void _set_owns_py_ref(bool p_owns) { owns_py_ref = p_owns; }

	virtual bool set(const StringName &p_name, const Variant &p_value);
	virtual bool get(const StringName &p_name, Variant &r_ret) const;
	virtual void get_property_list(List<PropertyInfo> *p_properties) const;
	virtual Variant::Type get_property_type(const StringName &p_name, bool *r_is_valid = nullptr) const;

	virtual Object *get_owner() { return owner; }
	virtual void get_method_list(List<MethodInfo> *p_list) const;
	virtual bool has_method(const StringName &p_method) const;

	virtual Variant call(const StringName &p_method, const Variant **p_args, int p_argcount, Variant::CallError &r_error);
	virtual void notification(int p_notification);
	virtual String to_string(bool *r_valid);

	virtual void refcount_incremented();
	virtual bool refcount_decremented();

	virtual Ref<Script> get_script() const;

	virtual MultiplayerAPI::RPCMode get_rpc_mode(const StringName &p_method) const { return MultiplayerAPI::RPC_MODE_DISABLED; }
	virtual MultiplayerAPI::RPCMode get_rset_mode(const StringName &p_variable) const { return MultiplayerAPI::RPC_MODE_DISABLED; }

	virtual ScriptLanguage *get_language();

	PythonScriptInstance(Object *p_owner, Ref<PythonScript> p_script, PyObject *p_existing_py = nullptr);
	virtual ~PythonScriptInstance();
};

class PythonScript : public Script {
	GDCLASS(PythonScript, Script);

	friend class PythonScriptInstance;
	friend class PythonLanguage;

	String source;
	bool valid;
	bool tool;
	StringName base_type;

	PyObject *py_module;
	PyObject *py_class;

	List<PropertyInfo> properties_order;
	Map<StringName, PropertyInfo> properties_info;
	Map<StringName, Variant> property_defaults;
	Map<StringName, MethodInfo> methods;
	Map<StringName, MethodInfo> signals;
	Map<StringName, Variant> constants;
	Map<StringName, int> member_lines;

	Set<Object *> instances;
	Set<PlaceHolderScriptInstance *> placeholders;

	void _clear_py_objects();
	void _update_exports();

protected:
	virtual bool editor_can_reload_from_file() { return true; }
	virtual void _placeholder_erased(PlaceHolderScriptInstance *p_placeholder);
	static void _bind_methods();

public:
	virtual bool can_instance() const;

	virtual Ref<Script> get_base_script() const { return Ref<Script>(); }
	virtual bool inherits_script(const Ref<Script> &p_script) const;

	virtual StringName get_instance_base_type() const;
	virtual ScriptInstance *instance_create(Object *p_this);
	virtual PlaceHolderScriptInstance *placeholder_instance_create(Object *p_this);
	virtual bool instance_has(const Object *p_this) const;

	virtual bool has_source_code() const;
	virtual String get_source_code() const;
	virtual void set_source_code(const String &p_code);
	virtual Error reload(bool p_keep_state = false);

	virtual bool has_method(const StringName &p_method) const;
	virtual MethodInfo get_method_info(const StringName &p_method) const;

	virtual bool is_tool() const;
	virtual bool is_valid() const;

	virtual ScriptLanguage *get_language() const;

	virtual bool has_script_signal(const StringName &p_signal) const;
	virtual void get_script_signal_list(List<MethodInfo> *r_signals) const;

	virtual bool get_property_default_value(const StringName &p_property, Variant &r_value) const;

	virtual void update_exports();
	virtual void get_script_method_list(List<MethodInfo> *p_list) const;
	virtual void get_script_property_list(List<PropertyInfo> *p_list) const;

	virtual int get_member_line(const StringName &p_member) const;
	virtual void get_constants(Map<StringName, Variant> *p_constants);
	virtual void get_members(Set<StringName> *p_members);

	PythonScriptInstance *_create_instance_for_existing_py_object(Object *p_owner, PyObject *p_py_obj);

	Error load_source_code(const String &p_path);

	PythonScript();
	virtual ~PythonScript();
};

class ResourceFormatLoaderPythonScript : public ResourceFormatLoader {
public:
	virtual RES load(const String &p_path, const String &p_original_path = "", Error *r_error = nullptr, bool p_no_subresource_cache = false);
	virtual void get_recognized_extensions(List<String> *p_extensions) const;
	virtual bool handles_type(const String &p_type) const;
	virtual String get_resource_type(const String &p_path) const;
};

class ResourceFormatSaverPythonScript : public ResourceFormatSaver {
public:
	virtual Error save(const String &p_path, const RES &p_resource, uint32_t p_flags = 0);
	virtual void get_recognized_extensions(const RES &p_resource, List<String> *p_extensions) const;
	virtual bool recognize(const RES &p_resource) const;
};

#endif // PYTHON_SCRIPT_H
