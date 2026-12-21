#include "python_api.h"

#include "python_language.h"
#include "python_bindings.h"
#include "python_script.h"

#include "core/class_db.h"
#include "core/engine.h"
#include "core/global_constants.h"
#include "core/io/resource_loader.h"
#include "core/os/dir_access.h"
#include "core/os/file_access.h"
#include "core/os/os.h"
#include "scene/main/node.h"

PythonLanguage *PythonLanguage::singleton = nullptr;
bool PythonLanguage::initialized = false;

static PyThreadState *main_thread_state = nullptr;

PythonLanguage::PythonLanguage() {
	ERR_FAIL_COND(singleton != nullptr);
	singleton = this;
}

PythonLanguage::~PythonLanguage() {
	if (singleton == this) {
		singleton = nullptr;
	}
}

void PythonLanguage::init() {
	if (initialized) {
		return;
	}

	if (PyImport_AppendInittab("godot", PyInit_godot) == -1) {
		ERR_PRINT("PythonLanguage::init(): PyImport_AppendInittab failed");
		return;
	}

	PyPreConfig preconfig;
	PyPreConfig_InitPythonConfig(&preconfig);
	preconfig.use_environment = 1;
	PyStatus pre_status = Py_PreInitialize(&preconfig);
	if (PyStatus_Exception(pre_status)) {
		String msg = pre_status.err_msg ? String::utf8(pre_status.err_msg) : String("Unknown pre-init error");
		ERR_PRINT("PythonLanguage::init(): Py_PreInitialize failed: " + msg);
		return;
	}

	PyConfig config;
	PyConfig_InitPythonConfig(&config);
	config.install_signal_handlers = 0;
	config.parse_argv = 0;
	config.write_bytecode = 0;

	auto append_path = [&](const String &p_path) {
		CharString utf8 = p_path.utf8();
		wchar_t *wpath = Py_DecodeLocale(utf8.get_data(), nullptr);
		if (wpath) {
			PyWideStringList_Append(&config.module_search_paths, wpath);
			PyMem_RawFree(wpath);
		}
	};

	auto set_home = [&](const String &p_home) {
		CharString utf8 = p_home.utf8();
		PyConfig_SetBytesString(&config, &config.home, utf8.get_data());
	};

	String exec_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	String zip_linux = exec_dir.plus_file("lib/python312.zip");
	String dynload_linux = exec_dir.plus_file("lib/python3.12/lib-dynload");
	String zip_win = exec_dir.plus_file("python312.zip");
	String dlls_win = exec_dir.plus_file("DLLs");

	if (FileAccess::exists(zip_linux) || DirAccess::exists(dynload_linux)) {
		config.module_search_paths_set = 1;
		config.use_environment = 0;
		set_home(exec_dir.plus_file("lib"));
		if (FileAccess::exists(zip_linux)) {
			append_path(zip_linux);
		}
		if (DirAccess::exists(dynload_linux)) {
			append_path(dynload_linux);
		}
		if (DirAccess::exists("/usr/lib/python3.12")) {
			append_path("/usr/lib/python3.12");
		}
	} else if (FileAccess::exists(zip_win) || DirAccess::exists(dlls_win)) {
		config.module_search_paths_set = 1;
		config.use_environment = 0;
		set_home(exec_dir);
		if (FileAccess::exists(zip_win)) {
			append_path(zip_win);
		}
		if (DirAccess::exists(dlls_win)) {
			append_path(dlls_win);
		}
	}

	const char *argv_buf[] = { "godot" };
	PyConfig_SetBytesString(&config, &config.program_name, argv_buf[0]);
	PyConfig_SetBytesArgv(&config, 1, const_cast<char **>(argv_buf));

	PyStatus status = Py_InitializeFromConfig(&config);
	PyConfig_Clear(&config);

	if (PyStatus_Exception(status) || !Py_IsInitialized()) {
		String msg = status.err_msg ? String::utf8(status.err_msg) : String("Unknown init error");
		ERR_PRINT("PythonLanguage::init(): Py_InitializeFromConfig failed: " + msg);
		return;
	}

	initialized = true;
	godot_py_init_bindings();

	main_thread_state = PyEval_SaveThread();
}

void PythonLanguage::finish() {
	if (!initialized) {
		return;
	}

	if (main_thread_state) {
		PyEval_RestoreThread(main_thread_state);
		main_thread_state = nullptr;
	}

	godot_py_finish_bindings();
	initialized = false;
	Py_FinalizeEx();
}

Error PythonLanguage::execute_file(const String &p_path) {
	if (!initialized) {
		return ERR_UNCONFIGURED;
	}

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

	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		return ERR_UNAVAILABLE;
	}

	PyObject *code = Py_CompileStringExFlags((const char *)buf.ptr(), p_path.utf8().get_data(), Py_file_input, nullptr, -1);
	if (!code) {
		ERR_PRINT("Python execute_file syntax error in " + p_path + ":\n" + godot_py_fetch_traceback());
		return ERR_PARSE_ERROR;
	}

	PyObject *globals = PyDict_New();
	PyDict_SetItemString(globals, "__builtins__", PyEval_GetBuiltins());
	PyObject *py_file = godot_string_to_py(p_path);
	PyDict_SetItemString(globals, "__file__", py_file);
	Py_DECREF(py_file);

	PyObject *res = PyEval_EvalCode(code, globals, globals);
	Py_DECREF(code);
	Py_DECREF(globals);

	if (!res) {
		ERR_PRINT("Python execute_file runtime error in " + p_path + ":\n" + godot_py_fetch_traceback());
		return ERR_SCRIPT_FAILED;
	}
	Py_DECREF(res);
	return OK;
}

void PythonLanguage::get_reserved_words(List<String> *p_words) const {
	static const char *keywords[] = {
		"False", "None", "True", "and", "as", "assert", "async", "await",
		"break", "class", "continue", "def", "del", "elif", "else", "except",
		"finally", "for", "from", "global", "if", "import", "in", "is",
		"lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try",
		"while", "with", "yield", "self", "cls", nullptr
	};
	for (int i = 0; keywords[i]; i++) {
		p_words->push_back(keywords[i]);
	}
}

bool PythonLanguage::is_control_flow_keyword(String p_string) const {
	return p_string == "break" ||
			p_string == "continue" ||
			p_string == "elif" ||
			p_string == "else" ||
			p_string == "for" ||
			p_string == "if" ||
			p_string == "pass" ||
			p_string == "raise" ||
			p_string == "return" ||
			p_string == "try" ||
			p_string == "except" ||
			p_string == "finally" ||
			p_string == "while" ||
			p_string == "with" ||
			p_string == "yield";
}

void PythonLanguage::get_comment_delimiters(List<String> *p_delimiters) const {
	p_delimiters->push_back("#");
}

void PythonLanguage::get_string_delimiters(List<String> *p_delimiters) const {
	p_delimiters->push_back("\" \"");
	p_delimiters->push_back("' '");
	p_delimiters->push_back("\"\"\" \"\"\"");
	p_delimiters->push_back("''' '''");
}

Ref<Script> PythonLanguage::get_template(const String &p_class_name, const String &p_base_class_name) const {
	Ref<PythonScript> script;
	script.instance();

	String base = p_base_class_name.empty() ? "Node" : p_base_class_name;
	String cls = p_class_name.empty() ? "MyScript" : p_class_name;

	String code =
			"import godot\n\n\n"
			"class " + cls + "(godot." + base + "):\n"
			"    def _ready(self):\n"
			"        pass\n";

	script->set_source_code(code);
	return script;
}

bool PythonLanguage::validate(const String &p_script, int &r_line_error, int &r_col_error, String &r_test_error, const String &p_path, List<String> *r_functions, List<Warning> *r_warnings, Set<int> *r_safe_lines) const {
	if (!initialized) {
		return true;
	}

	PythonGILGuard gil;
	if (!gil.is_acquired()) {
		return true;
	}

	PythonASTInfo ast_info;
	if (godot_py_inspect_ast(p_script, ast_info)) {
		if (!ast_info.ok) {
			r_line_error = ast_info.error_line;
			r_col_error = ast_info.error_col;
			r_test_error = ast_info.error_msg;
			return false;
		}
		if (r_functions) {
			for (int i = 0; i < ast_info.symbols.size(); i++) {
				const PythonASTSymbol &s = ast_info.symbols[i];
				if (s.kind == PythonASTSymbol::SYMBOL_FUNCTION) {
					String fn = s.class_name.empty() ? s.name : (s.class_name + "." + s.name);
					r_functions->push_back(fn + ":" + itos(s.line));
				}
			}
		}
		return true;
	}

	String path = p_path.empty() ? "<validate>" : p_path;
	PyObject *code = Py_CompileStringExFlags(p_script.utf8().get_data(), path.utf8().get_data(), Py_file_input, nullptr, -1);
	if (!code) {
		PyObject *ptype = nullptr;
		PyObject *pvalue = nullptr;
		PyObject *ptb = nullptr;
		PyErr_Fetch(&ptype, &pvalue, &ptb);
		PyErr_NormalizeException(&ptype, &pvalue, &ptb);

		if (pvalue) {
			PyObject *lineno = PyObject_GetAttrString(pvalue, "lineno");
			PyObject *offset = PyObject_GetAttrString(pvalue, "offset");
			PyObject *msg = PyObject_GetAttrString(pvalue, "msg");
			r_line_error = (lineno && PyLong_Check(lineno)) ? (int)PyLong_AsLong(lineno) : 1;
			r_col_error = (offset && PyLong_Check(offset)) ? (int)PyLong_AsLong(offset) : 1;
			r_test_error = msg ? godot_py_to_string(msg) : godot_py_to_string(pvalue);
			Py_XDECREF(lineno);
			Py_XDECREF(offset);
			Py_XDECREF(msg);
		}

		Py_XDECREF(ptype);
		Py_XDECREF(pvalue);
		Py_XDECREF(ptb);
		PyErr_Clear();
		return false;
	}

	Py_DECREF(code);
	return true;
}

Script *PythonLanguage::create_script() const {
	return memnew(PythonScript);
}

int PythonLanguage::find_function(const String &p_function, const String &p_code) const {
	Vector<String> lines = p_code.split("\n");
	String fn_name = p_function.find(".") != -1 ? p_function.get_slice(".", 1) : p_function;
	String target = "def " + fn_name + "(";
	for (int i = 0; i < lines.size(); i++) {
		if (lines[i].strip_edges().begins_with(target)) {
			return i + 1;
		}
	}
	return -1;
}

String PythonLanguage::make_function(const String &p_class, const String &p_name, const PoolStringArray &p_args) const {
	String s = "    def " + p_name + "(self";
	for (int i = 0; i < p_args.size(); i++) {
		String arg = p_args[i].get_slice(":", 0).strip_edges();
		if (!arg.empty()) {
			s += ", " + arg;
		}
	}
	s += "):\n        pass\n";
	return s;
}

void PythonLanguage::auto_indent_code(String &p_code, int p_from_line, int p_to_line) const {
	Vector<String> lines = p_code.split("\n");
	if (lines.empty()) {
		return;
	}

	int from = CLAMP(p_from_line, 0, lines.size() - 1);
	int to = CLAMP(p_to_line, from, lines.size() - 1);

	int current_indent = 0;
	for (int i = 0; i < lines.size(); i++) {
		String stripped = lines[i].strip_edges();

		if (i > 0) {
			String prev = lines[i - 1];
			// Strip trailing # comment to check if previous line ended with ':'
			int hash_pos = prev.find("#");
			if (hash_pos != -1) {
				prev = prev.substr(0, hash_pos);
			}
			prev = prev.strip_edges();

			if (!prev.empty()) {
				int prev_spaces = 0;
				while (prev_spaces < lines[i - 1].length() && lines[i - 1][prev_spaces] == ' ') {
					prev_spaces++;
				}
				current_indent = prev_spaces;
				if (prev.ends_with(":")) {
					current_indent += 4;
				} else if (prev == "pass" || prev == "break" || prev == "continue" || prev.begins_with("return ") || prev == "return") {
					current_indent = MAX(0, current_indent - 4);
				}
			}
		}

		if (i >= from && i <= to && !stripped.empty()) {
			String indent_str;
			for (int s = 0; s < current_indent; s++) {
				indent_str += " ";
			}
			lines.write[i] = indent_str + stripped;
		}
	}

	p_code = String("\n").join(lines);
}

// ============================================================================
// Code Completion & Symbol Lookup Helpers
// ============================================================================

static bool _is_ident_char(CharType c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

static String _format_type_name(const PropertyInfo &p_info) {
	if (p_info.type == Variant::OBJECT && p_info.class_name != StringName()) {
		return String(p_info.class_name);
	}
	if (p_info.type == Variant::NIL) {
		return "Variant";
	}
	return Variant::get_type_name(p_info.type);
}

static String _format_method_call_hint(const MethodInfo &p_mi) {
	String hint = p_mi.name + "(";
	int arg_count = p_mi.arguments.size();
	int def_count = p_mi.default_arguments.size();
	int idx = 0;
	for (const List<PropertyInfo>::Element *E = p_mi.arguments.front(); E; E = E->next(), idx++) {
		if (idx > 0) {
			hint += ", ";
		}
		hint += E->get().name + ": " + _format_type_name(E->get());
		int def_idx = idx - (arg_count - def_count);
		if (def_idx >= 0 && def_idx < def_count) {
			hint += " = " + String(p_mi.default_arguments[def_idx]);
		}
	}
	hint += ")";
	if (p_mi.return_val.type != Variant::NIL) {
		hint += " -> " + _format_type_name(p_mi.return_val);
	}
	return hint;
}

static void _add_classdb_completions(const StringName &p_class, List<ScriptCodeCompletionOption> *r_options, bool p_include_properties, bool p_include_methods, bool p_include_signals, bool p_include_constants) {
	if (!ClassDB::class_exists(p_class)) {
		return;
	}

	if (p_include_methods) {
		List<MethodInfo> methods;
		ClassDB::get_method_list(p_class, &methods);
		Set<String> seen;
		for (const List<MethodInfo>::Element *E = methods.front(); E; E = E->next()) {
			const String &mname = E->get().name;
			if (mname.begins_with("_") && mname != "_init" && mname != "_ready" && mname != "_process" && mname != "_physics_process" && mname != "_input" && mname != "_unhandled_input" && mname != "_enter_tree" && mname != "_exit_tree") {
				continue;
			}
			if (seen.has(mname)) {
				continue;
			}
			seen.insert(mname);
			ScriptCodeCompletionOption opt(mname, ScriptCodeCompletionOption::KIND_FUNCTION);
			opt.insert_text = mname + "(";
			r_options->push_back(opt);
		}
	}

	if (p_include_properties) {
		List<PropertyInfo> props;
		ClassDB::get_property_list(p_class, &props);
		for (const List<PropertyInfo>::Element *E = props.front(); E; E = E->next()) {
			if (E->get().usage & (PROPERTY_USAGE_GROUP | PROPERTY_USAGE_CATEGORY)) {
				continue;
			}
			if (E->get().name.find("/") != -1) {
				continue;
			}
			r_options->push_back(ScriptCodeCompletionOption(E->get().name, ScriptCodeCompletionOption::KIND_MEMBER));
		}
	}

	if (p_include_signals) {
		List<MethodInfo> sigs;
		ClassDB::get_signal_list(p_class, &sigs);
		for (const List<MethodInfo>::Element *E = sigs.front(); E; E = E->next()) {
			r_options->push_back(ScriptCodeCompletionOption(E->get().name, ScriptCodeCompletionOption::KIND_SIGNAL));
		}
	}

	if (p_include_constants) {
		List<String> consts;
		ClassDB::get_integer_constant_list(p_class, &consts);
		for (const List<String>::Element *E = consts.front(); E; E = E->next()) {
			r_options->push_back(ScriptCodeCompletionOption(E->get(), ScriptCodeCompletionOption::KIND_CONSTANT));
		}
	}
}

static Variant::Type _name_to_variant_type(const String &p_name) {
	static const Variant::Type types[] = {
		Variant::VECTOR2, Variant::RECT2, Variant::VECTOR3, Variant::TRANSFORM2D,
		Variant::PLANE, Variant::QUAT, Variant::AABB, Variant::BASIS,
		Variant::TRANSFORM, Variant::COLOR, Variant::NODE_PATH, Variant::_RID
	};
	for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
		if (Variant::get_type_name(types[i]) == p_name) {
			return types[i];
		}
	}
	return Variant::NIL;
}

static StringName _resolve_script_base_class(const String &p_code, Object *p_owner) {
	if (p_owner) {
		return p_owner->get_class_name();
	}
	if (PythonLanguage::is_python_initialized()) {
		PythonGILGuard gil;
		PythonASTInfo ast_info;
		if (godot_py_inspect_ast(p_code, ast_info) && ast_info.ok) {
			for (int i = 0; i < ast_info.symbols.size(); i++) {
				if (ast_info.symbols[i].kind == PythonASTSymbol::SYMBOL_CLASS && !ast_info.symbols[i].base_class.empty()) {
					return StringName(ast_info.symbols[i].base_class);
				}
			}
		}
	}
	return "Object";
}

static void _collect_node_paths(Node *p_root, Node *p_curr, List<ScriptCodeCompletionOption> *r_options) {
	for (int i = 0; i < p_curr->get_child_count(); i++) {
		Node *child = p_curr->get_child(i);
		String rel = String(p_root->get_path_to(child));
		r_options->push_back(ScriptCodeCompletionOption(rel, ScriptCodeCompletionOption::KIND_NODE_PATH));
		_collect_node_paths(p_root, child, r_options);
	}
}

Error PythonLanguage::complete_code(const String &p_code, const String &p_path, Object *p_owner, List<ScriptCodeCompletionOption> *r_options, bool &r_force, String &r_call_hint) {
	r_force = false;
	r_call_hint = "";

	int cursor = p_code.find_char(0xFFFF);
	String before = (cursor != -1) ? p_code.substr(0, cursor) : p_code;
	String clean_code = p_code.replace(String::chr(0xFFFF), "");

	int line_start = before.rfind("\n");
	String line_prefix = (line_start != -1) ? before.substr(line_start + 1) : before;

	// Strip trailing identifier prefix being typed
	int word_start = line_prefix.length();
	while (word_start > 0 && _is_ident_char(line_prefix[word_start - 1])) {
		word_start--;
	}
	String expr_prefix = line_prefix.substr(0, word_start).strip_edges(false, true);

	StringName base_class = _resolve_script_base_class(clean_code, p_owner);

	// Collect current script AST symbols
	PythonASTInfo ast_info;
	if (initialized) {
		PythonGILGuard gil;
		godot_py_inspect_ast(clean_code, ast_info);
	}

	// Check for open '(' to supply call hints
	int paren_depth = 0;
	int open_paren = -1;
	for (int i = line_prefix.length() - 1; i >= 0; i--) {
		CharType c = line_prefix[i];
		if (c == ')') {
			paren_depth++;
		} else if (c == '(') {
			if (paren_depth == 0) {
				open_paren = i;
				break;
			}
			paren_depth--;
		}
	}

	if (open_paren > 0) {
		String call_left = line_prefix.substr(0, open_paren).strip_edges(false, true);
		int fn_start = call_left.length();
		while (fn_start > 0 && _is_ident_char(call_left[fn_start - 1])) {
			fn_start--;
		}
		String fn_name = call_left.substr(fn_start);
		String call_obj = call_left.substr(0, fn_start).strip_edges(false, true);

		// String literal completions inside get_node(" / emit_signal(" / connect("
		String quote_part = line_prefix.substr(open_paren + 1).strip_edges(true, false);
		if (quote_part.begins_with("\"") || quote_part.begins_with("'")) {
			if ((fn_name == "get_node" || fn_name == "get_node_or_null" || fn_name == "has_node") && p_owner) {
				Node *owner_node = Object::cast_to<Node>(p_owner);
				if (owner_node) {
					_collect_node_paths(owner_node, owner_node, r_options);
					r_force = true;
					return OK;
				}
			} else if (fn_name == "emit_signal" || fn_name == "connect") {
				for (int i = 0; i < ast_info.symbols.size(); i++) {
					if (ast_info.symbols[i].kind == PythonASTSymbol::SYMBOL_SIGNAL) {
						r_options->push_back(ScriptCodeCompletionOption(ast_info.symbols[i].name, ScriptCodeCompletionOption::KIND_SIGNAL));
					}
				}
				_add_classdb_completions(base_class, r_options, false, false, true, false);
				r_force = true;
				return OK;
			}
		}

		// Populate r_call_hint
		StringName target_cls = base_class;
		if (call_obj.ends_with(".")) {
			String recv = call_obj.substr(0, call_obj.length() - 1);
			if (recv.begins_with("godot.")) {
				String sub = recv.substr(6);
				if (Engine::get_singleton()->has_singleton(sub)) {
					Object *sptr = Engine::get_singleton()->get_singleton_object(sub);
					if (sptr) {
						target_cls = sptr->get_class_name();
					}
				} else if (ClassDB::class_exists(sub)) {
					target_cls = sub;
				}
			}
		}

		if (ClassDB::class_exists(target_cls)) {
			List<MethodInfo> methods;
			ClassDB::get_method_list(target_cls, &methods);
			for (const List<MethodInfo>::Element *E = methods.front(); E; E = E->next()) {
				if (E->get().name == fn_name) {
					r_call_hint = _format_method_call_hint(E->get());
					break;
				}
			}
		}
		if (r_call_hint.empty() && ast_info.ok) {
			for (int i = 0; i < ast_info.symbols.size(); i++) {
				if (ast_info.symbols[i].kind == PythonASTSymbol::SYMBOL_FUNCTION && ast_info.symbols[i].name == fn_name) {
					String h = fn_name + "(";
					for (int a = 0; a < ast_info.symbols[i].args.size(); a++) {
						if (a > 0) {
							h += ", ";
						}
						h += ast_info.symbols[i].args[a];
					}
					h += ")";
					r_call_hint = h;
					break;
				}
			}
		}
	}

	// Dot completion
	if (expr_prefix.ends_with(".")) {
		r_force = true;
		String lhs = expr_prefix.substr(0, expr_prefix.length() - 1);
		// Isolate rightmost chained expression after spaces/operators/delimiters
		int chain_start = lhs.length();
		while (chain_start > 0) {
			CharType c = lhs[chain_start - 1];
			if (_is_ident_char(c) || c == '.') {
				chain_start--;
			} else {
				break;
			}
		}
		String chain = lhs.substr(chain_start);

		if (chain == "godot") {
			// All ClassDB classes
			List<StringName> classes;
			ClassDB::get_class_list(&classes);
			for (const List<StringName>::Element *E = classes.front(); E; E = E->next()) {
				r_options->push_back(ScriptCodeCompletionOption(String(E->get()), ScriptCodeCompletionOption::KIND_CLASS));
			}
			// Variant value types
			static const char *vtypes[] = {
				"Vector2", "Rect2", "Vector3", "Transform2D", "Plane", "Quat",
				"AABB", "Basis", "Transform", "Color", "NodePath", "RID", nullptr
			};
			for (int i = 0; vtypes[i]; i++) {
				r_options->push_back(ScriptCodeCompletionOption(vtypes[i], ScriptCodeCompletionOption::KIND_CLASS));
			}
			// Engine singletons
			List<Engine::Singleton> singletons;
			Engine::get_singleton()->get_singletons(&singletons);
			for (const List<Engine::Singleton>::Element *E = singletons.front(); E; E = E->next()) {
				r_options->push_back(ScriptCodeCompletionOption(E->get().name, ScriptCodeCompletionOption::KIND_CONSTANT));
			}
			// Module functions
			static const char *mod_fns[] = { "export", "signal", "tool", "print", "print_err", "load", nullptr };
			for (int i = 0; mod_fns[i]; i++) {
				ScriptCodeCompletionOption opt(mod_fns[i], ScriptCodeCompletionOption::KIND_FUNCTION);
				if (String(mod_fns[i]) != "tool") {
					opt.insert_text = String(mod_fns[i]) + "(";
				}
				r_options->push_back(opt);
			}
			// GlobalConstants
			int gc = GlobalConstants::get_global_constant_count();
			for (int i = 0; i < gc; i++) {
				r_options->push_back(ScriptCodeCompletionOption(GlobalConstants::get_global_constant_name(i), ScriptCodeCompletionOption::KIND_CONSTANT));
			}
			return OK;
		}

		if (chain == "self") {
			if (ast_info.ok) {
				for (int i = 0; i < ast_info.symbols.size(); i++) {
					const PythonASTSymbol &s = ast_info.symbols[i];
					if (s.kind == PythonASTSymbol::SYMBOL_FUNCTION) {
						ScriptCodeCompletionOption opt(s.name, ScriptCodeCompletionOption::KIND_FUNCTION);
						opt.insert_text = s.name + "(";
						r_options->push_back(opt);
					} else if (s.kind == PythonASTSymbol::SYMBOL_PROPERTY) {
						r_options->push_back(ScriptCodeCompletionOption(s.name, ScriptCodeCompletionOption::KIND_MEMBER));
					} else if (s.kind == PythonASTSymbol::SYMBOL_SIGNAL) {
						r_options->push_back(ScriptCodeCompletionOption(s.name, ScriptCodeCompletionOption::KIND_SIGNAL));
					}
				}
			}
			_add_classdb_completions(base_class, r_options, true, true, true, true);
			return OK;
		}

		if (chain.begins_with("godot.")) {
			String target = chain.substr(6);
			Variant::Type vtype = _name_to_variant_type(target);
			if (vtype != Variant::NIL) {
				List<StringName> consts;
				Variant::get_constants_for_type(vtype, &consts);
				for (const List<StringName>::Element *E = consts.front(); E; E = E->next()) {
					r_options->push_back(ScriptCodeCompletionOption(String(E->get()), ScriptCodeCompletionOption::KIND_CONSTANT));
				}
				return OK;
			}
			if (Engine::get_singleton()->has_singleton(target)) {
				Object *sobj = Engine::get_singleton()->get_singleton_object(target);
				if (sobj) {
					_add_classdb_completions(sobj->get_class_name(), r_options, true, true, true, true);
					return OK;
				}
			}
			if (ClassDB::class_exists(target)) {
				_add_classdb_completions(target, r_options, false, true, false, true);
				return OK;
			}
		}

		return OK;
	}

	// General identifier completions
	r_options->push_back(ScriptCodeCompletionOption("godot", ScriptCodeCompletionOption::KIND_CONSTANT));
	r_options->push_back(ScriptCodeCompletionOption("self", ScriptCodeCompletionOption::KIND_PLAIN_TEXT));

	List<String> keywords;
	get_reserved_words(&keywords);
	for (const List<String>::Element *E = keywords.front(); E; E = E->next()) {
		r_options->push_back(ScriptCodeCompletionOption(E->get(), ScriptCodeCompletionOption::KIND_PLAIN_TEXT));
	}

	if (ast_info.ok) {
		for (int i = 0; i < ast_info.symbols.size(); i++) {
			const PythonASTSymbol &s = ast_info.symbols[i];
			ScriptCodeCompletionOption::Kind k = ScriptCodeCompletionOption::KIND_PLAIN_TEXT;
			if (s.kind == PythonASTSymbol::SYMBOL_CLASS) {
				k = ScriptCodeCompletionOption::KIND_CLASS;
			} else if (s.kind == PythonASTSymbol::SYMBOL_FUNCTION) {
				k = ScriptCodeCompletionOption::KIND_FUNCTION;
			} else if (s.kind == PythonASTSymbol::SYMBOL_PROPERTY) {
				k = ScriptCodeCompletionOption::KIND_MEMBER;
			} else if (s.kind == PythonASTSymbol::SYMBOL_SIGNAL) {
				k = ScriptCodeCompletionOption::KIND_SIGNAL;
			}
			r_options->push_back(ScriptCodeCompletionOption(s.name, k));
		}
	}

	return OK;
}

Error PythonLanguage::lookup_code(const String &p_code, const String &p_symbol, const String &p_path, Object *p_owner, LookupResult &r_result) {
	if (p_symbol.empty()) {
		return ERR_INVALID_PARAMETER;
	}

	// 1. Check current script AST symbols (functions, classes, exported properties, signals)
	if (initialized) {
		PythonGILGuard gil;
		PythonASTInfo ast_info;
		if (godot_py_inspect_ast(p_code, ast_info) && ast_info.ok) {
			for (int i = 0; i < ast_info.symbols.size(); i++) {
				if (ast_info.symbols[i].name == p_symbol) {
					r_result.type = LookupResult::RESULT_SCRIPT_LOCATION;
					r_result.location = ast_info.symbols[i].line;
					return OK;
				}
			}
		}
	}

	// 2. Check ClassDB class
	if (ClassDB::class_exists(p_symbol)) {
		r_result.type = LookupResult::RESULT_CLASS;
		r_result.class_name = p_symbol;
		return OK;
	}

	// 3. Check Engine singleton
	if (Engine::get_singleton()->has_singleton(p_symbol)) {
		Object *sobj = Engine::get_singleton()->get_singleton_object(p_symbol);
		if (sobj) {
			r_result.type = LookupResult::RESULT_CLASS;
			r_result.class_name = sobj->get_class_name();
			return OK;
		}
	}

	// 4. Check GlobalConstants
	int gc = GlobalConstants::get_global_constant_count();
	for (int i = 0; i < gc; i++) {
		if (p_symbol == GlobalConstants::get_global_constant_name(i)) {
			r_result.type = LookupResult::RESULT_CLASS_CONSTANT;
			r_result.class_name = "@GlobalScope";
			r_result.class_member = p_symbol;
			return OK;
		}
	}

	// 5. Check method/property/constant/signal on script's base class
	StringName base_class = _resolve_script_base_class(p_code, p_owner);
	if (ClassDB::class_exists(base_class)) {
		if (ClassDB::has_method(base_class, p_symbol)) {
			r_result.type = LookupResult::RESULT_CLASS_METHOD;
			r_result.class_name = String(base_class);
			r_result.class_member = p_symbol;
			return OK;
		}
		if (ClassDB::has_property(base_class, p_symbol)) {
			r_result.type = LookupResult::RESULT_CLASS_PROPERTY;
			r_result.class_name = String(base_class);
			r_result.class_member = p_symbol;
			return OK;
		}
		bool c_ok = false;
		ClassDB::get_integer_constant(base_class, p_symbol, &c_ok);
		if (c_ok) {
			r_result.type = LookupResult::RESULT_CLASS_CONSTANT;
			r_result.class_name = String(base_class);
			r_result.class_member = p_symbol;
			return OK;
		}
	}

	return ERR_CANT_RESOLVE;
}

void PythonLanguage::add_global_constant(const StringName &p_variable, const Variant &p_value) {
	if (!initialized) {
		return;
	}
	PythonGILGuard gil;
	godot_py_inject_global(p_variable, p_value);
}

void PythonLanguage::add_named_global_constant(const StringName &p_name, const Variant &p_value) {
	if (!initialized) {
		return;
	}
	PythonGILGuard gil;
	godot_py_inject_global(p_name, p_value);
}

void PythonLanguage::remove_named_global_constant(const StringName &p_name) {
	if (!initialized) {
		return;
	}
	PythonGILGuard gil;
	godot_py_remove_global(p_name);
}

void PythonLanguage::reload_all_scripts() {
	List<Ref<Resource>> resources;
	ResourceCache::get_cached_resources(&resources);
	for (List<Ref<Resource>>::Element *E = resources.front(); E; E = E->next()) {
		Ref<PythonScript> ps = E->get();
		if (ps.is_valid()) {
			ps->reload(true);
		}
	}
}

void PythonLanguage::reload_tool_script(const Ref<Script> &p_script, bool p_soft_reload) {
	Ref<PythonScript> ps = p_script;
	if (ps.is_valid()) {
		ps->reload(p_soft_reload);
	}
}

void PythonLanguage::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("py");
}
