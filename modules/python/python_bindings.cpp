#include "python_api.h"

#include "python_bindings.h"
#include "python_language.h"
#include "python_script.h"

#include "core/class_db.h"
#include "core/engine.h"
#include "core/global_constants.h"
#include "core/io/resource_loader.h"
#include "core/os/file_access.h"
#include "core/project_settings.h"
#include "core/reference.h"

#include <cstddef>

// ============================================================================
// Internal State
// ============================================================================

static PyObject *godot_module = nullptr;
static PyObject *godot_module_dict = nullptr;
static PyObject *godot_class_types = nullptr; // dict: StringName -> PyTypeObject*

static PyTypeObject *variant_type_map[Variant::VARIANT_MAX] = { nullptr };

// ============================================================================
// String & Traceback Helpers
// ============================================================================

PyObject *godot_string_to_py(const String &p_str) {
	CharString utf8 = p_str.utf8();
	return PyUnicode_FromStringAndSize(utf8.get_data(), utf8.length());
}

String godot_py_to_string(PyObject *p_obj) {
	if (!p_obj) {
		return String();
	}
	PyObject *str_obj = PyUnicode_Check(p_obj) ? p_obj : PyObject_Str(p_obj);
	if (!str_obj) {
		PyErr_Clear();
		return String();
	}
	if (str_obj != p_obj) {
		// PyObject_Str returned a new ref
	}
	Py_ssize_t len = 0;
	const char *utf8 = PyUnicode_AsUTF8AndSize(str_obj, &len);
	String res;
	if (utf8) {
		res.parse_utf8(utf8, (int)len);
	}
	if (str_obj != p_obj) {
		Py_DECREF(str_obj);
	}
	return res;
}

String godot_py_fetch_traceback() {
	if (!PyErr_Occurred()) {
		return String();
	}

	PyObject *ptype = nullptr;
	PyObject *pvalue = nullptr;
	PyObject *ptraceback = nullptr;
	PyErr_Fetch(&ptype, &pvalue, &ptraceback);
	PyErr_NormalizeException(&ptype, &pvalue, &ptraceback);

	String result;
	PyObject *tb_mod = PyImport_ImportModule("traceback");
	if (tb_mod) {
		PyObject *fmt_fn = PyObject_GetAttrString(tb_mod, "format_exception");
		if (fmt_fn) {
			PyObject *tb_list = PyObject_CallFunctionObjArgs(
					fmt_fn,
					ptype ? ptype : Py_None,
					pvalue ? pvalue : Py_None,
					ptraceback ? ptraceback : Py_None,
					nullptr);
			if (tb_list) {
				PyObject *empty = PyUnicode_FromString("");
				PyObject *joined = PyUnicode_Join(empty, tb_list);
				if (joined) {
					result = godot_py_to_string(joined);
					Py_DECREF(joined);
				}
				Py_DECREF(empty);
				Py_DECREF(tb_list);
			}
			Py_DECREF(fmt_fn);
		}
		Py_DECREF(tb_mod);
	}

	if (result.empty() && pvalue) {
		result = godot_py_to_string(pvalue);
	}

	Py_XDECREF(ptype);
	Py_XDECREF(pvalue);
	Py_XDECREF(ptraceback);
	PyErr_Clear();
	return result;
}

// ============================================================================
// PyGodotVariant: Wrapper for Godot Value Types (Vector2, Vector3, Color, etc.)
// ============================================================================

struct PyGodotVariant {
	PyObject_HEAD
	Variant *value;
	Variant::Type vtype;
};

struct PyGodotVariantMethod {
	PyObject_HEAD
	PyObject *owner; // PyGodotVariant*
	StringName *method_name;
};

static void py_variant_method_dealloc(PyGodotVariantMethod *self) {
	Py_XDECREF(self->owner);
	if (self->method_name) {
		memdelete(self->method_name);
		self->method_name = nullptr;
	}
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject *py_variant_method_call(PyGodotVariantMethod *self, PyObject *args, PyObject *kwargs) {
	if (kwargs && PyDict_Size(kwargs) > 0) {
		PyErr_SetString(PyExc_TypeError, "Godot built-in methods do not accept keyword arguments");
		return nullptr;
	}

	PyGodotVariant *owner = (PyGodotVariant *)self->owner;
	if (!owner || !owner->value) {
		PyErr_SetString(PyExc_RuntimeError, "Invalid Godot Variant");
		return nullptr;
	}

	Py_ssize_t argc = PyTuple_Size(args);
	Vector<Variant> vargs;
	vargs.resize((int)argc);
	Vector<const Variant *> argptrs;
	argptrs.resize((int)argc);

	for (Py_ssize_t i = 0; i < argc; i++) {
		bool ok = true;
		vargs.write[i] = godot_pyobject_to_variant(PyTuple_GET_ITEM(args, i), &ok);
		if (!ok) {
			if (!PyErr_Occurred()) {
				PyErr_Format(PyExc_TypeError, "Could not convert argument %zd to Godot Variant", i);
			}
			return nullptr;
		}
		argptrs.write[i] = &vargs[i];
	}

	Variant::CallError ce;
	Variant ret = owner->value->call(*self->method_name, argc > 0 ? argptrs.ptrw() : nullptr, (int)argc, ce);
	if (ce.error != Variant::CallError::CALL_OK) {
		String err = Variant::get_call_error_text(nullptr, *self->method_name, argc > 0 ? argptrs.ptrw() : nullptr, (int)argc, ce);
		PyErr_SetString(PyExc_TypeError, err.utf8().get_data());
		return nullptr;
	}

	return godot_variant_to_pyobject(ret);
}

static PyTypeObject PyGodotVariantMethod_Type = {
	PyVarObject_HEAD_INIT(nullptr, 0)
	"godot.VariantMethod",
	sizeof(PyGodotVariantMethod),
	0,
	(destructor)py_variant_method_dealloc,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	(ternaryfunc)py_variant_method_call,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	Py_TPFLAGS_DEFAULT,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	0,
};

static Variant::Type find_variant_type_for_pytype(PyTypeObject *tp) {
	for (int i = 0; i < Variant::VARIANT_MAX; i++) {
		if (variant_type_map[i] == tp) {
			return (Variant::Type)i;
		}
	}
	return Variant::NIL;
}

static void py_variant_dealloc(PyGodotVariant *self) {
	if (self->value) {
		memdelete(self->value);
		self->value = nullptr;
	}
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject *py_variant_new(PyTypeObject *type, PyObject *args, PyObject *kwargs) {
	if (kwargs && PyDict_Size(kwargs) > 0) {
		PyErr_SetString(PyExc_TypeError, "Godot value constructors do not accept keyword arguments");
		return nullptr;
	}

	Variant::Type vtype = find_variant_type_for_pytype(type);
	if (vtype == Variant::NIL) {
		PyErr_SetString(PyExc_TypeError, "Unknown Godot Variant type");
		return nullptr;
	}

	Py_ssize_t argc = PyTuple_Size(args);
	Vector<Variant> vargs;
	vargs.resize((int)argc);
	Vector<const Variant *> argptrs;
	argptrs.resize((int)argc);

	for (Py_ssize_t i = 0; i < argc; i++) {
		bool ok = true;
		vargs.write[i] = godot_pyobject_to_variant(PyTuple_GET_ITEM(args, i), &ok);
		if (!ok) {
			if (!PyErr_Occurred()) {
				PyErr_Format(PyExc_TypeError, "Invalid argument %zd for %s", i, type->tp_name);
			}
			return nullptr;
		}
		argptrs.write[i] = &vargs[i];
	}

	Variant::CallError ce;
	Variant constructed = Variant::construct(vtype, argc > 0 ? argptrs.ptrw() : nullptr, (int)argc, ce, false);
	if (ce.error != Variant::CallError::CALL_OK) {
		PyErr_Format(PyExc_TypeError, "Invalid arguments for %s constructor", type->tp_name);
		return nullptr;
	}

	PyGodotVariant *obj = (PyGodotVariant *)type->tp_alloc(type, 0);
	if (!obj) {
		return nullptr;
	}
	obj->vtype = vtype;
	obj->value = memnew(Variant(constructed));
	return (PyObject *)obj;
}

static PyObject *py_variant_repr(PyGodotVariant *self) {
	if (!self->value) {
		return PyUnicode_FromString("<GodotVariant (null)>");
	}
	String s = Variant::get_type_name(self->vtype) + "(" + String(*self->value) + ")";
	return godot_string_to_py(s);
}

static PyObject *py_variant_str(PyGodotVariant *self) {
	if (!self->value) {
		return PyUnicode_FromString("");
	}
	return godot_string_to_py(String(*self->value));
}

static Py_hash_t py_variant_hash(PyGodotVariant *self) {
	if (!self->value) {
		return 0;
	}
	Py_hash_t h = (Py_hash_t)self->value->hash();
	return h == -1 ? -2 : h;
}

static PyObject *py_variant_getattro(PyGodotVariant *self, PyObject *name) {
	PyObject *res = PyObject_GenericGetAttr((PyObject *)self, name);
	if (res) {
		return res;
	}
	if (!PyErr_ExceptionMatches(PyExc_AttributeError)) {
		return nullptr;
	}
	PyErr_Clear();

	if (!self->value) {
		PyErr_SetString(PyExc_RuntimeError, "Uninitialized Godot Variant");
		return nullptr;
	}

	StringName attr(godot_py_to_string(name));

	bool valid = false;
	Variant prop = self->value->get_named(attr, &valid);
	if (valid) {
		return godot_variant_to_pyobject(prop);
	}

	if (self->value->has_method(attr)) {
		PyGodotVariantMethod *m = PyObject_New(PyGodotVariantMethod, &PyGodotVariantMethod_Type);
		if (!m) {
			return nullptr;
		}
		Py_INCREF(self);
		m->owner = (PyObject *)self;
		m->method_name = memnew(StringName(attr));
		return (PyObject *)m;
	}

	PyErr_Format(PyExc_AttributeError, "'%s' object has no attribute '%U'", Py_TYPE(self)->tp_name, name);
	return nullptr;
}

static int py_variant_setattro(PyGodotVariant *self, PyObject *name, PyObject *value) {
	if (!value) {
		PyErr_SetString(PyExc_AttributeError, "Cannot delete attributes on Godot Variant");
		return -1;
	}
	if (!self->value) {
		PyErr_SetString(PyExc_RuntimeError, "Uninitialized Godot Variant");
		return -1;
	}

	bool ok = true;
	Variant val = godot_pyobject_to_variant(value, &ok);
	if (!ok) {
		if (!PyErr_Occurred()) {
			PyErr_SetString(PyExc_TypeError, "Cannot convert value to Godot Variant");
		}
		return -1;
	}

	StringName attr(godot_py_to_string(name));
	bool valid = false;
	self->value->set_named(attr, val, &valid);
	if (!valid) {
		PyErr_Format(PyExc_AttributeError, "'%s' object has no writable attribute '%U'", Py_TYPE(self)->tp_name, name);
		return -1;
	}
	return 0;
}

static PyObject *py_variant_binop(Variant::Operator p_op, PyObject *a, PyObject *b) {
	bool ok_a = true;
	bool ok_b = true;
	Variant va = godot_pyobject_to_variant(a, &ok_a);
	Variant vb = godot_pyobject_to_variant(b, &ok_b);
	if (!ok_a || !ok_b) {
		PyErr_Clear();
		Py_RETURN_NOTIMPLEMENTED;
	}

	Variant res;
	bool valid = false;
	Variant::evaluate(p_op, va, vb, res, valid);
	if (!valid) {
		Py_RETURN_NOTIMPLEMENTED;
	}
	return godot_variant_to_pyobject(res);
}

static PyObject *py_variant_add(PyObject *a, PyObject *b) { return py_variant_binop(Variant::OP_ADD, a, b); }
static PyObject *py_variant_sub(PyObject *a, PyObject *b) { return py_variant_binop(Variant::OP_SUBTRACT, a, b); }
static PyObject *py_variant_mul(PyObject *a, PyObject *b) { return py_variant_binop(Variant::OP_MULTIPLY, a, b); }
static PyObject *py_variant_div(PyObject *a, PyObject *b) { return py_variant_binop(Variant::OP_DIVIDE, a, b); }

static PyObject *py_variant_neg(PyObject *a) {
	bool ok = true;
	Variant va = godot_pyobject_to_variant(a, &ok);
	if (!ok) {
		PyErr_Clear();
		Py_RETURN_NOTIMPLEMENTED;
	}
	Variant res;
	bool valid = false;
	Variant::evaluate(Variant::OP_NEGATE, va, Variant(), res, valid);
	if (!valid) {
		Py_RETURN_NOTIMPLEMENTED;
	}
	return godot_variant_to_pyobject(res);
}

static PyObject *py_variant_pos(PyObject *a) {
	bool ok = true;
	Variant va = godot_pyobject_to_variant(a, &ok);
	if (!ok) {
		PyErr_Clear();
		Py_RETURN_NOTIMPLEMENTED;
	}
	Variant res;
	bool valid = false;
	Variant::evaluate(Variant::OP_POSITIVE, va, Variant(), res, valid);
	if (!valid) {
		Py_RETURN_NOTIMPLEMENTED;
	}
	return godot_variant_to_pyobject(res);
}

static int py_variant_bool(PyObject *a) {
	PyGodotVariant *self = (PyGodotVariant *)a;
	if (!self->value) {
		return 0;
	}
	return self->value->booleanize() ? 1 : 0;
}

static PyObject *py_variant_richcompare(PyObject *a, PyObject *b, int op) {
	bool ok_a = true;
	bool ok_b = true;
	Variant va = godot_pyobject_to_variant(a, &ok_a);
	Variant vb = godot_pyobject_to_variant(b, &ok_b);
	if (!ok_a || !ok_b) {
		PyErr_Clear();
		if (op == Py_EQ) {
			Py_RETURN_FALSE;
		}
		if (op == Py_NE) {
			Py_RETURN_TRUE;
		}
		Py_RETURN_NOTIMPLEMENTED;
	}

	Variant::Operator vop = Variant::OP_EQUAL;
	switch (op) {
		case Py_LT: vop = Variant::OP_LESS; break;
		case Py_LE: vop = Variant::OP_LESS_EQUAL; break;
		case Py_EQ: vop = Variant::OP_EQUAL; break;
		case Py_NE: vop = Variant::OP_NOT_EQUAL; break;
		case Py_GT: vop = Variant::OP_GREATER; break;
		case Py_GE: vop = Variant::OP_GREATER_EQUAL; break;
		default: Py_RETURN_NOTIMPLEMENTED;
	}

	Variant res;
	bool valid = false;
	Variant::evaluate(vop, va, vb, res, valid);
	if (!valid) {
		if (op == Py_EQ) {
			Py_RETURN_FALSE;
		}
		if (op == Py_NE) {
			Py_RETURN_TRUE;
		}
		Py_RETURN_NOTIMPLEMENTED;
	}
	if (res.booleanize()) {
		Py_RETURN_TRUE;
	}
	Py_RETURN_FALSE;
}

static PyNumberMethods py_variant_as_number = {
	py_variant_add, // nb_add
	py_variant_sub, // nb_subtract
	py_variant_mul, // nb_multiply
	nullptr,        // nb_remainder
	nullptr,        // nb_divmod
	nullptr,        // nb_power
	py_variant_neg, // nb_negative
	py_variant_pos, // nb_positive
	nullptr,        // nb_absolute
	py_variant_bool,// nb_bool
	nullptr,        // nb_invert
	nullptr,        // nb_lshift
	nullptr,        // nb_rshift
	nullptr,        // nb_and
	nullptr,        // nb_xor
	nullptr,        // nb_or
	nullptr,        // nb_int
	nullptr,        // nb_reserved
	nullptr,        // nb_float
	nullptr,        // nb_inplace_add
	nullptr,        // nb_inplace_subtract
	nullptr,        // nb_inplace_multiply
	nullptr,        // nb_inplace_remainder
	nullptr,        // nb_inplace_power
	nullptr,        // nb_inplace_lshift
	nullptr,        // nb_inplace_rshift
	nullptr,        // nb_inplace_and
	nullptr,        // nb_inplace_xor
	nullptr,        // nb_inplace_or
	nullptr,        // nb_floor_divide
	py_variant_div, // nb_true_divide
	nullptr,        // nb_inplace_floor_divide
	nullptr,        // nb_inplace_true_divide
	nullptr,        // nb_index
	nullptr,        // nb_matrix_multiply
	nullptr,        // nb_inplace_matrix_multiply
};

static PyTypeObject *register_variant_pytype(Variant::Type p_type, const char *p_qualname, const char *p_short_name) {
	PyTypeObject *tp = (PyTypeObject *)memalloc(sizeof(PyTypeObject));
	memset(tp, 0, sizeof(PyTypeObject));

	// Initialize PyVarObject_HEAD_INIT equivalent
	tp->ob_base.ob_base.ob_refcnt = 1;
	tp->tp_name = p_qualname;
	tp->tp_basicsize = sizeof(PyGodotVariant);
	tp->tp_dealloc = (destructor)py_variant_dealloc;
	tp->tp_repr = (reprfunc)py_variant_repr;
	tp->tp_str = (reprfunc)py_variant_str;
	tp->tp_hash = (hashfunc)py_variant_hash;
	tp->tp_as_number = &py_variant_as_number;
	tp->tp_getattro = (getattrofunc)py_variant_getattro;
	tp->tp_setattro = (setattrofunc)py_variant_setattro;
	tp->tp_flags = Py_TPFLAGS_DEFAULT;
	tp->tp_richcompare = py_variant_richcompare;
	tp->tp_new = py_variant_new;

	if (PyType_Ready(tp) < 0) {
		memfree(tp);
		return nullptr;
	}

	variant_type_map[p_type] = tp;

	// Populate type constants (Vector2.ZERO, Color.red, etc.)
	List<StringName> consts;
	Variant::get_constants_for_type(p_type, &consts);
	for (const List<StringName>::Element *E = consts.front(); E; E = E->next()) {
		bool valid = false;
		Variant cval = Variant::get_constant_value(p_type, E->get(), &valid);
		if (valid) {
			PyObject *py_cval = godot_variant_to_pyobject(cval);
			if (py_cval) {
				PyDict_SetItemString(tp->tp_dict, String(E->get()).utf8().get_data(), py_cval);
				Py_DECREF(py_cval);
			}
		}
	}
	PyType_Modified(tp);

	PyModule_AddObject(godot_module, p_short_name, (PyObject *)tp);
	return tp;
}

// ============================================================================
// PyGodotObject & PyGodotMethod: Wrapper for Godot Object & ClassDB Hierarchy
// ============================================================================

struct PyGodotObject {
	PyObject_HEAD
	PyObject *dict;
	uint64_t object_id;
	void *ref_holder; // Ref<Reference>* when Python owns a Reference refcount
	PythonScriptInstance *script_instance; // non-owning back-pointer if this IS a script's self
};

struct PyGodotMethod {
	PyObject_HEAD
	PyObject *owner; // PyGodotObject*
	StringName *method_name;
};

static Object *py_godot_object_get_ptr(PyGodotObject *self) {
	if (!self || self->object_id == 0) {
		return nullptr;
	}
	return ObjectDB::get_instance((ObjectID)self->object_id);
}

static void py_godot_method_dealloc(PyGodotMethod *self) {
	Py_XDECREF(self->owner);
	if (self->method_name) {
		memdelete(self->method_name);
		self->method_name = nullptr;
	}
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject *py_godot_method_call(PyGodotMethod *self, PyObject *args, PyObject *kwargs) {
	if (kwargs && PyDict_Size(kwargs) > 0) {
		PyErr_SetString(PyExc_TypeError, "Godot methods do not accept keyword arguments");
		return nullptr;
	}

	PyGodotObject *owner_py = (PyGodotObject *)self->owner;
	Object *obj = py_godot_object_get_ptr(owner_py);
	if (!obj) {
		PyErr_SetString(PyExc_ReferenceError, "Godot Object has been freed");
		return nullptr;
	}

	Py_ssize_t argc = PyTuple_Size(args);
	Vector<Variant> vargs;
	vargs.resize((int)argc);
	Vector<const Variant *> argptrs;
	argptrs.resize((int)argc);

	for (Py_ssize_t i = 0; i < argc; i++) {
		bool ok = true;
		vargs.write[i] = godot_pyobject_to_variant(PyTuple_GET_ITEM(args, i), &ok);
		if (!ok) {
			if (!PyErr_Occurred()) {
				PyErr_Format(PyExc_TypeError, "Could not convert argument %zd to Godot Variant", i);
			}
			return nullptr;
		}
		argptrs.write[i] = &vargs[i];
	}

	StringName method = *self->method_name;
	Variant::CallError ce;
	Variant ret;

	// Release the GIL while calling into Godot C++ to avoid reentrancy / multi-thread deadlocks.
	Py_BEGIN_ALLOW_THREADS
	ret = obj->call(method, argc > 0 ? argptrs.ptrw() : nullptr, (int)argc, ce);
	Py_END_ALLOW_THREADS

	if (ce.error != Variant::CallError::CALL_OK) {
		String err = Variant::get_call_error_text(obj, method, argc > 0 ? argptrs.ptrw() : nullptr, (int)argc, ce);
		PyErr_SetString(PyExc_RuntimeError, err.utf8().get_data());
		return nullptr;
	}

	return godot_variant_to_pyobject(ret);
}

static PyTypeObject PyGodotMethod_Type = {
	PyVarObject_HEAD_INIT(nullptr, 0)
	"godot.BoundMethod",
	sizeof(PyGodotMethod),
	0,
	(destructor)py_godot_method_dealloc,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	(ternaryfunc)py_godot_method_call,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	Py_TPFLAGS_DEFAULT,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	0,
};

static int py_godot_object_traverse(PyGodotObject *self, visitproc visit, void *arg) {
	Py_VISIT(self->dict);
	return 0;
}

static int py_godot_object_clear(PyGodotObject *self) {
	Py_CLEAR(self->dict);
	return 0;
}

static void py_godot_object_dealloc(PyGodotObject *self) {
	PyObject_GC_UnTrack(self);

	// Handle Reference resurrection if Python drops its last ref while Godot still holds a Ref<Reference>.
	if (self->ref_holder && PythonLanguage::is_python_initialized()) {
		Ref<Reference> *r = static_cast<Ref<Reference> *>(self->ref_holder);
		if (r->is_valid() && (*r)->reference_get_count() > 1 && self->script_instance) {
			Py_SET_REFCNT((PyObject *)self, 1);
			PyObject_GC_Track(self);
			self->script_instance->_set_owns_py_ref(true);
			self->ref_holder = nullptr;
			memdelete(r); // Decrements Godot refcount by 1; Godot keeps it alive.
			return;
		}
	}

	if (self->script_instance) {
		self->script_instance->_clear_py_instance();
		self->script_instance = nullptr;
	}

	if (self->ref_holder) {
		Ref<Reference> *r = static_cast<Ref<Reference> *>(self->ref_holder);
		self->ref_holder = nullptr;
		memdelete(r);
	}

	Py_CLEAR(self->dict);
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static StringName find_native_godot_class(PyTypeObject *tp) {
	PyObject *mro = tp->tp_mro;
	if (!mro || !PyTuple_Check(mro)) {
		return StringName();
	}
	Py_ssize_t n = PyTuple_GET_SIZE(mro);
	for (Py_ssize_t i = 0; i < n; i++) {
		PyObject *base = PyTuple_GET_ITEM(mro, i);
		if (PyType_Check(base)) {
			PyObject *gname = PyDict_GetItemString(((PyTypeObject *)base)->tp_dict, "__godot_class__");
			if (gname && PyUnicode_Check(gname)) {
				return StringName(godot_py_to_string(gname));
			}
		}
	}
	return StringName();
}

static PyObject *py_godot_object_new(PyTypeObject *type, PyObject *args, PyObject *kwargs) {
	StringName native_class = find_native_godot_class(type);
	if (native_class == StringName()) {
		PyErr_SetString(PyExc_TypeError, "Cannot instantiate abstract godot.Object base directly");
		return nullptr;
	}

	if (!ClassDB::can_instance(native_class)) {
		PyErr_Format(PyExc_TypeError, "Godot class '%s' cannot be instantiated", String(native_class).utf8().get_data());
		return nullptr;
	}

	Object *obj = ClassDB::instance(native_class);
	if (!obj) {
		PyErr_Format(PyExc_RuntimeError, "Failed to instantiate Godot class '%s'", String(native_class).utf8().get_data());
		return nullptr;
	}

	PyGodotObject *py_obj = (PyGodotObject *)type->tp_alloc(type, 0);
	if (!py_obj) {
		memdelete(obj);
		return nullptr;
	}

	py_obj->dict = PyDict_New();
	py_obj->object_id = (uint64_t)obj->get_instance_id();
	py_obj->script_instance = nullptr;

	if (obj->is_reference()) {
		Ref<Reference> r(Object::cast_to<Reference>(obj));
		py_obj->ref_holder = memnew(Ref<Reference>(r));
	} else {
		py_obj->ref_holder = nullptr;
	}

	// If `type` is a PythonScript class, attach a PythonScriptInstance to `obj`.
	PyObject *script_id_obj = PyDict_GetItemString(type->tp_dict, "__godot_script_id__");
	if (script_id_obj && PyLong_Check(script_id_obj)) {
		ObjectID sid = (ObjectID)PyLong_AsUnsignedLongLong(script_id_obj);
		PythonScript *pscript = Object::cast_to<PythonScript>(ObjectDB::get_instance(sid));
		if (pscript) {
			PythonScriptInstance *psi = pscript->_create_instance_for_existing_py_object(obj, (PyObject *)py_obj);
			obj->set_script_and_instance(Ref<PythonScript>(pscript).get_ref_ptr(), psi);
		}
	}

	return (PyObject *)py_obj;
}

static PyObject *py_godot_object_getattro(PyGodotObject *self, PyObject *name) {
	// 1. Check Python instance __dict__, class methods, descriptors, and properties first.
	PyObject *res = PyObject_GenericGetAttr((PyObject *)self, name);
	if (res) {
		return res;
	}
	if (!PyErr_ExceptionMatches(PyExc_AttributeError)) {
		return nullptr;
	}
	PyErr_Clear();

	Object *obj = py_godot_object_get_ptr(self);
	if (!obj) {
		PyErr_SetString(PyExc_ReferenceError, "Godot Object has been freed");
		return nullptr;
	}

	StringName attr(godot_py_to_string(name));

	// 2. Check Godot Object property.
	bool valid = false;
	Variant val = obj->get(attr, &valid);
	if (valid) {
		return godot_variant_to_pyobject(val);
	}

	// 3. Check Godot Object method.
	if (obj->has_method(attr)) {
		PyGodotMethod *m = PyObject_New(PyGodotMethod, &PyGodotMethod_Type);
		if (!m) {
			return nullptr;
		}
		Py_INCREF(self);
		m->owner = (PyObject *)self;
		m->method_name = memnew(StringName(attr));
		return (PyObject *)m;
	}

	// 4. Check ClassDB integer constant.
	bool c_ok = false;
	int c_val = ClassDB::get_integer_constant(obj->get_class_name(), attr, &c_ok);
	if (c_ok) {
		return PyLong_FromLong(c_val);
	}

	PyErr_Format(PyExc_AttributeError, "'%s' object has no attribute '%U'", Py_TYPE(self)->tp_name, name);
	return nullptr;
}

static int py_godot_object_setattro(PyGodotObject *self, PyObject *name, PyObject *value) {
	if (!value) {
		return PyObject_GenericSetAttr((PyObject *)self, name, nullptr);
	}

	// 1. If it's a Python data descriptor (e.g. @property or godot.export), let Python handle it.
	PyObject *descr = _PyType_Lookup(Py_TYPE(self), name);
	if (descr && Py_TYPE(descr)->tp_descr_set) {
		return Py_TYPE(descr)->tp_descr_set(descr, (PyObject *)self, value);
	}

	// 2. If already stored in Python instance __dict__, update it in Python.
	if (self->dict && PyDict_Contains(self->dict, name) == 1) {
		return PyObject_GenericSetAttr((PyObject *)self, name, value);
	}

	// 3. Otherwise try setting as a native Godot Object property first.
	Object *obj = py_godot_object_get_ptr(self);
	if (obj) {
		bool ok = true;
		Variant var = godot_pyobject_to_variant(value, &ok);
		if (ok) {
			StringName attr(godot_py_to_string(name));
			bool valid = false;
			obj->set(attr, var, &valid);
			if (valid) {
				return 0;
			}
		} else {
			PyErr_Clear();
		}
	}

	// 4. Fall back to storing as a Python instance attribute in __dict__.
	return PyObject_GenericSetAttr((PyObject *)self, name, value);
}

static PyObject *py_godot_object_repr(PyGodotObject *self) {
	Object *obj = py_godot_object_get_ptr(self);
	if (!obj) {
		return PyUnicode_FromFormat("<%s (freed)>", Py_TYPE(self)->tp_name);
	}
	String s = "<" + String(Py_TYPE(self)->tp_name) + " (" + obj->to_string() + ")>";
	return godot_string_to_py(s);
}

static PyObject *py_godot_object_richcompare(PyObject *a, PyObject *b, int op);

static PyTypeObject PyGodotObject_Type = {
	PyVarObject_HEAD_INIT(nullptr, 0)
	"godot._ObjectBase",
	sizeof(PyGodotObject),
	0,
	(destructor)py_godot_object_dealloc,
	0,
	nullptr,
	nullptr,
	nullptr,
	(reprfunc)py_godot_object_repr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	(getattrofunc)py_godot_object_getattro,
	(setattrofunc)py_godot_object_setattro,
	nullptr,
	Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE | Py_TPFLAGS_HAVE_GC,
	"Godot Object base wrapper",
	(traverseproc)py_godot_object_traverse,
	(inquiry)py_godot_object_clear,
	py_godot_object_richcompare,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	offsetof(PyGodotObject, dict),
	nullptr,
	nullptr,
	py_godot_object_new,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	0,
};

static PyObject *py_godot_object_richcompare(PyObject *a, PyObject *b, int op) {
	if (!PyObject_TypeCheck(a, &PyGodotObject_Type) || !PyObject_TypeCheck(b, &PyGodotObject_Type)) {
		if (op == Py_EQ) {
			Py_RETURN_FALSE;
		}
		if (op == Py_NE) {
			Py_RETURN_TRUE;
		}
		Py_RETURN_NOTIMPLEMENTED;
	}
	PyGodotObject *oa = (PyGodotObject *)a;
	PyGodotObject *ob = (PyGodotObject *)b;
	bool eq = (oa->object_id == ob->object_id && oa->object_id != 0);
	if (op == Py_EQ) {
		return PyBool_FromLong(eq ? 1 : 0);
	}
	if (op == Py_NE) {
		return PyBool_FromLong(eq ? 0 : 1);
	}
	Py_RETURN_NOTIMPLEMENTED;
}

static PyObject *get_or_create_godot_class_pytype(const StringName &p_class_name) {
	if (!godot_class_types) {
		return nullptr;
	}

	String cname_str = String(p_class_name);
	PyObject *existing = PyDict_GetItemString(godot_class_types, cname_str.utf8().get_data());
	if (existing) {
		return existing; // borrowed
	}

	if (!ClassDB::class_exists(p_class_name)) {
		return (PyObject *)&PyGodotObject_Type;
	}

	StringName parent = ClassDB::get_parent_class(p_class_name);
	PyObject *parent_type = (parent == StringName()) ? (PyObject *)&PyGodotObject_Type : get_or_create_godot_class_pytype(parent);
	if (!parent_type) {
		return nullptr;
	}

	PyObject *bases = PyTuple_Pack(1, parent_type);
	PyObject *cls_dict = PyDict_New();
	PyObject *py_cname = godot_string_to_py(cname_str);
	PyDict_SetItemString(cls_dict, "__godot_class__", py_cname);
	PyDict_SetItemString(cls_dict, "__module__", PyUnicode_FromString("godot"));
	Py_DECREF(py_cname);

	// Populate class integer constants / enums
	List<String> consts;
	ClassDB::get_integer_constant_list(p_class_name, &consts, true);
	for (const List<String>::Element *E = consts.front(); E; E = E->next()) {
		bool ok = false;
		int val = ClassDB::get_integer_constant(p_class_name, E->get(), &ok);
		if (ok) {
			PyObject *py_val = PyLong_FromLong(val);
			PyDict_SetItemString(cls_dict, E->get().utf8().get_data(), py_val);
			Py_DECREF(py_val);
		}
	}

	PyObject *cls_name_py = godot_string_to_py(cname_str);
	PyObject *args = PyTuple_Pack(3, cls_name_py, bases, cls_dict);
	PyObject *new_type = PyObject_CallObject((PyObject *)&PyType_Type, args);
	Py_DECREF(args);
	Py_DECREF(cls_name_py);
	Py_DECREF(bases);
	Py_DECREF(cls_dict);

	if (!new_type) {
		PyErr_Print();
		return nullptr;
	}

	PyDict_SetItemString(godot_class_types, cname_str.utf8().get_data(), new_type);
	if (godot_module_dict) {
		PyDict_SetItemString(godot_module_dict, cname_str.utf8().get_data(), new_type);
	}
	Py_DECREF(new_type); // kept alive in godot_class_types and godot_module_dict
	return new_type;
}

// ============================================================================
// Descriptors: godot.export & godot.signal & @godot.tool
// ============================================================================

struct PyGodotExport {
	PyObject_HEAD
	Variant::Type vtype;
	Variant *default_val;
	PropertyHint hint;
	String *hint_string;
	String *prop_name;
};

static void py_export_dealloc(PyGodotExport *self) {
	if (self->default_val) {
		memdelete(self->default_val);
		self->default_val = nullptr;
	}
	if (self->hint_string) {
		memdelete(self->hint_string);
		self->hint_string = nullptr;
	}
	if (self->prop_name) {
		memdelete(self->prop_name);
		self->prop_name = nullptr;
	}
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyObject *py_export_set_name(PyGodotExport *self, PyObject *args) {
	PyObject *owner = nullptr;
	PyObject *name = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &owner, &name)) {
		return nullptr;
	}
	if (self->prop_name) {
		*self->prop_name = godot_py_to_string(name);
	}
	Py_RETURN_NONE;
}

static PyObject *py_export_descr_get(PyGodotExport *self, PyObject *obj, PyObject *type) {
	if (!obj || obj == Py_None) {
		Py_INCREF(self);
		return (PyObject *)self;
	}
	if (!PyObject_TypeCheck(obj, &PyGodotObject_Type)) {
		PyErr_SetString(PyExc_TypeError, "godot.export descriptor requires a Godot Object instance");
		return nullptr;
	}
	PyGodotObject *gobj = (PyGodotObject *)obj;
	if (gobj->dict && self->prop_name && !self->prop_name->empty()) {
		PyObject *key = godot_string_to_py(*self->prop_name);
		PyObject *val = PyDict_GetItem(gobj->dict, key);
		if (val) {
			Py_INCREF(val);
			Py_DECREF(key);
			return val;
		}
		PyObject *def_py = godot_variant_to_pyobject(self->default_val ? *self->default_val : Variant());
		if (def_py) {
			PyDict_SetItem(gobj->dict, key, def_py);
		}
		Py_DECREF(key);
		return def_py;
	}
	return godot_variant_to_pyobject(self->default_val ? *self->default_val : Variant());
}

static int py_export_descr_set(PyGodotExport *self, PyObject *obj, PyObject *value) {
	if (!PyObject_TypeCheck(obj, &PyGodotObject_Type)) {
		PyErr_SetString(PyExc_TypeError, "godot.export descriptor requires a Godot Object instance");
		return -1;
	}
	PyGodotObject *gobj = (PyGodotObject *)obj;
	if (!gobj->dict) {
		gobj->dict = PyDict_New();
	}
	if (!self->prop_name || self->prop_name->empty()) {
		PyErr_SetString(PyExc_AttributeError, "Unnamed godot.export property");
		return -1;
	}
	PyObject *key = godot_string_to_py(*self->prop_name);
	int rc = value ? PyDict_SetItem(gobj->dict, key, value) : PyDict_DelItem(gobj->dict, key);
	Py_DECREF(key);
	return rc;
}

static PyMethodDef py_export_methods[] = {
	{ "__set_name__", (PyCFunction)py_export_set_name, METH_VARARGS, nullptr },
	{ nullptr, nullptr, 0, nullptr }
};

static PyTypeObject PyGodotExport_Type = {
	PyVarObject_HEAD_INIT(nullptr, 0)
	"godot._Export",
	sizeof(PyGodotExport),
	0,
	(destructor)py_export_dealloc,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	Py_TPFLAGS_DEFAULT,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	py_export_methods,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	(descrgetfunc)py_export_descr_get,
	(descrsetfunc)py_export_descr_set,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	0,
};

struct PyGodotSignal {
	PyObject_HEAD
	Vector<String> *arg_names;
};

static void py_signal_dealloc(PyGodotSignal *self) {
	if (self->arg_names) {
		memdelete(self->arg_names);
		self->arg_names = nullptr;
	}
	Py_TYPE(self)->tp_free((PyObject *)self);
}

static PyTypeObject PyGodotSignal_Type = {
	PyVarObject_HEAD_INIT(nullptr, 0)
	"godot._Signal",
	sizeof(PyGodotSignal),
	0,
	(destructor)py_signal_dealloc,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	Py_TPFLAGS_DEFAULT,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	0,
	nullptr,
	nullptr,
	0,
};

// ============================================================================
// Module-level Functions: export, signal, tool, print, print_err, load, _read_file
// ============================================================================

static Variant::Type pytype_to_variant_type(PyObject *tp_obj, PropertyHint &r_hint, String &r_hint_str) {
	if (tp_obj == (PyObject *)&PyBool_Type) {
		return Variant::BOOL;
	}
	if (tp_obj == (PyObject *)&PyLong_Type) {
		return Variant::INT;
	}
	if (tp_obj == (PyObject *)&PyFloat_Type) {
		return Variant::REAL;
	}
	if (tp_obj == (PyObject *)&PyUnicode_Type) {
		return Variant::STRING;
	}
	if (tp_obj == (PyObject *)&PyList_Type) {
		return Variant::ARRAY;
	}
	if (tp_obj == (PyObject *)&PyDict_Type) {
		return Variant::DICTIONARY;
	}
	if (tp_obj == (PyObject *)&PyBytes_Type || tp_obj == (PyObject *)&PyByteArray_Type) {
		return Variant::POOL_BYTE_ARRAY;
	}

	if (PyType_Check(tp_obj)) {
		Variant::Type vt = find_variant_type_for_pytype((PyTypeObject *)tp_obj);
		if (vt != Variant::NIL) {
			return vt;
		}
		if (PyType_IsSubtype((PyTypeObject *)tp_obj, &PyGodotObject_Type)) {
			StringName cname = find_native_godot_class((PyTypeObject *)tp_obj);
			if (cname != StringName() && ClassDB::is_parent_class(cname, "Resource")) {
				r_hint = PROPERTY_HINT_RESOURCE_TYPE;
				r_hint_str = String(cname);
			}
			return Variant::OBJECT;
		}
	}

	if (PyLong_Check(tp_obj)) {
		long v = PyLong_AsLong(tp_obj);
		if (v >= 0 && v < Variant::VARIANT_MAX) {
			return (Variant::Type)v;
		}
	}

	return Variant::NIL;
}

static PyObject *py_godot_export(PyObject *self, PyObject *args, PyObject *kwargs) {
	PyObject *type_obj = Py_None;
	PyObject *default_obj = Py_None;
	int hint = PROPERTY_HINT_NONE;
	const char *hint_str = "";

	static const char *kwlist[] = { "type", "default", "hint", "hint_string", nullptr };
	if (!PyArg_ParseTupleAndKeywords(args, kwargs, "|OOis", const_cast<char **>(kwlist), &type_obj, &default_obj, &hint, &hint_str)) {
		return nullptr;
	}

	PropertyHint resolved_hint = (PropertyHint)hint;
	String resolved_hint_str;
	resolved_hint_str.parse_utf8(hint_str ? hint_str : "");

	Variant::Type vtype = Variant::NIL;
	if (type_obj != Py_None) {
		vtype = pytype_to_variant_type(type_obj, resolved_hint, resolved_hint_str);
	}

	Variant def_val;
	if (default_obj != Py_None) {
		bool ok = true;
		def_val = godot_pyobject_to_variant(default_obj, &ok);
		if (!ok) {
			return nullptr;
		}
		if (vtype == Variant::NIL) {
			vtype = def_val.get_type();
		}
	} else if (vtype != Variant::NIL && vtype != Variant::OBJECT) {
		Variant::CallError ce;
		def_val = Variant::construct(vtype, nullptr, 0, ce, false);
	}

	PyGodotExport *exp = PyObject_New(PyGodotExport, &PyGodotExport_Type);
	if (!exp) {
		return nullptr;
	}
	exp->vtype = vtype;
	exp->default_val = memnew(Variant(def_val));
	exp->hint = resolved_hint;
	exp->hint_string = memnew(String(resolved_hint_str));
	exp->prop_name = memnew(String());
	return (PyObject *)exp;
}

static PyObject *py_godot_signal(PyObject *self, PyObject *args) {
	PyGodotSignal *sig = PyObject_New(PyGodotSignal, &PyGodotSignal_Type);
	if (!sig) {
		return nullptr;
	}
	sig->arg_names = memnew(Vector<String>);
	Py_ssize_t n = PyTuple_Size(args);
	for (Py_ssize_t i = 0; i < n; i++) {
		PyObject *item = PyTuple_GET_ITEM(args, i);
		if (!PyUnicode_Check(item)) {
			Py_DECREF(sig);
			PyErr_SetString(PyExc_TypeError, "godot.signal() argument names must be strings");
			return nullptr;
		}
		sig->arg_names->push_back(godot_py_to_string(item));
	}
	return (PyObject *)sig;
}

static PyObject *py_godot_tool(PyObject *self, PyObject *cls) {
	if (PyObject_SetAttrString(cls, "__godot_tool__", Py_True) < 0) {
		return nullptr;
	}
	Py_INCREF(cls);
	return cls;
}

static PyObject *py_godot_print(PyObject *self, PyObject *args) {
	String msg;
	Py_ssize_t n = PyTuple_Size(args);
	for (Py_ssize_t i = 0; i < n; i++) {
		if (i > 0) {
			msg += " ";
		}
		msg += godot_py_to_string(PyTuple_GET_ITEM(args, i));
	}
	print_line(msg);
	Py_RETURN_NONE;
}

static PyObject *py_godot_print_err(PyObject *self, PyObject *args) {
	String msg;
	Py_ssize_t n = PyTuple_Size(args);
	for (Py_ssize_t i = 0; i < n; i++) {
		if (i > 0) {
			msg += " ";
		}
		msg += godot_py_to_string(PyTuple_GET_ITEM(args, i));
	}
	ERR_PRINT(msg);
	Py_RETURN_NONE;
}

static PyObject *py_godot_load(PyObject *self, PyObject *args) {
	const char *path = nullptr;
	if (!PyArg_ParseTuple(args, "s", &path)) {
		return nullptr;
	}
	String gpath;
	gpath.parse_utf8(path);

	RES res;
	Py_BEGIN_ALLOW_THREADS
	res = ResourceLoader::load(gpath);
	Py_END_ALLOW_THREADS

	if (res.is_null()) {
		Py_RETURN_NONE;
	}
	return godot_variant_to_pyobject(Variant(res));
}

static PyObject *py_godot_read_file(PyObject *self, PyObject *args) {
	const char *path = nullptr;
	if (!PyArg_ParseTuple(args, "s", &path)) {
		return nullptr;
	}
	String gpath;
	gpath.parse_utf8(path);

	if (!FileAccess::exists(gpath)) {
		Py_RETURN_NONE;
	}
	Error err = OK;
	FileAccess *fa = FileAccess::open(gpath, FileAccess::READ, &err);
	if (!fa || err != OK) {
		if (fa) {
			memdelete(fa);
		}
		Py_RETURN_NONE;
	}
	uint64_t len = fa->get_len();
	Vector<uint8_t> buf;
	buf.resize((int)len);
	if (len > 0) {
		fa->get_buffer(buf.ptrw(), len);
	}
	memdelete(fa);

	return PyBytes_FromStringAndSize((const char *)buf.ptr(), (Py_ssize_t)len);
}

static PyMethodDef godot_module_methods[] = {
	{ "export", (PyCFunction)py_godot_export, METH_VARARGS | METH_KEYWORDS, "Declare an exported Godot property" },
	{ "signal", (PyCFunction)py_godot_signal, METH_VARARGS, "Declare a Godot signal on a script class" },
	{ "tool", (PyCFunction)py_godot_tool, METH_O, "Class decorator marking a script as a tool script" },
	{ "print", (PyCFunction)py_godot_print, METH_VARARGS, "Print to Godot console" },
	{ "print_err", (PyCFunction)py_godot_print_err, METH_VARARGS, "Print an error to Godot console" },
	{ "load", (PyCFunction)py_godot_load, METH_VARARGS, "Load a Godot Resource via ResourceLoader" },
	{ "_read_file", (PyCFunction)py_godot_read_file, METH_VARARGS, "Read raw bytes from a Godot resource path" },
	{ nullptr, nullptr, 0, nullptr }
};

static PyModuleDef godot_module_def = {
	PyModuleDef_HEAD_INIT,
	"godot",
	"Godot Engine 3 Python API",
	-1,
	godot_module_methods,
	nullptr,
	nullptr,
	nullptr,
	nullptr
};

extern "C" PyObject *PyInit_godot() {
	if (PyType_Ready(&PyGodotVariantMethod_Type) < 0) {
		return nullptr;
	}
	if (PyType_Ready(&PyGodotMethod_Type) < 0) {
		return nullptr;
	}
	if (PyType_Ready(&PyGodotObject_Type) < 0) {
		return nullptr;
	}
	if (PyType_Ready(&PyGodotExport_Type) < 0) {
		return nullptr;
	}
	if (PyType_Ready(&PyGodotSignal_Type) < 0) {
		return nullptr;
	}

	godot_module = PyModule_Create(&godot_module_def);
	if (!godot_module) {
		return nullptr;
	}
	godot_module_dict = PyModule_GetDict(godot_module);
	godot_class_types = PyDict_New();

	// Register Variant value types in `godot`
	register_variant_pytype(Variant::VECTOR2, "godot.Vector2", "Vector2");
	register_variant_pytype(Variant::RECT2, "godot.Rect2", "Rect2");
	register_variant_pytype(Variant::VECTOR3, "godot.Vector3", "Vector3");
	register_variant_pytype(Variant::TRANSFORM2D, "godot.Transform2D", "Transform2D");
	register_variant_pytype(Variant::PLANE, "godot.Plane", "Plane");
	register_variant_pytype(Variant::QUAT, "godot.Quat", "Quat");
	register_variant_pytype(Variant::AABB, "godot.AABB", "AABB");
	register_variant_pytype(Variant::BASIS, "godot.Basis", "Basis");
	register_variant_pytype(Variant::TRANSFORM, "godot.Transform", "Transform");
	register_variant_pytype(Variant::COLOR, "godot.Color", "Color");
	register_variant_pytype(Variant::NODE_PATH, "godot.NodePath", "NodePath");
	register_variant_pytype(Variant::_RID, "godot.RID", "RID");

	return godot_module;
}

// ============================================================================
// Bindings Lifecycle & res:// MetaPath Importer
// ============================================================================

static void install_res_import_hook() {
	const char *hook_code =
			"import sys, importlib.abc, importlib.util, godot\n"
			"class _GodotResLoader(importlib.abc.Loader):\n"
			"    def __init__(self, res_path):\n"
			"        self.res_path = res_path\n"
			"    def create_module(self, spec):\n"
			"        return None\n"
			"    def exec_module(self, module):\n"
			"        raw = godot._read_file(self.res_path)\n"
			"        if raw is None:\n"
			"            raise ImportError(f'Cannot load {self.res_path}')\n"
			"        code = compile(raw.decode('utf-8'), self.res_path, 'exec')\n"
			"        exec(code, module.__dict__)\n"
			"class _GodotResFinder(importlib.abc.MetaPathFinder):\n"
			"    def find_spec(self, fullname, path, target=None):\n"
			"        rel = fullname.replace('.', '/')\n"
			"        for cand, is_pkg in ((f'res://{rel}.py', False), (f'res://{rel}/__init__.py', True)):\n"
			"            if godot._read_file(cand) is not None:\n"
			"                locs = [f'res://{rel}'] if is_pkg else None\n"
			"                return importlib.util.spec_from_file_location(fullname, cand, loader=_GodotResLoader(cand), submodule_search_locations=locs)\n"
			"        return None\n"
			"sys.meta_path.append(_GodotResFinder())\n";

	if (PyRun_SimpleString(hook_code) != 0) {
		ERR_PRINT("Python: Failed to install res:// import hook");
	}
}

void godot_py_init_bindings() {
	// Import godot so PyInit_godot runs
	PyObject *mod = PyImport_ImportModule("godot");
	if (!mod) {
		String tb = godot_py_fetch_traceback();
		ERR_PRINT("Failed to initialize `godot` Python module:\n" + tb);
		return;
	}
	Py_DECREF(mod);

	// Register all ClassDB classes
	List<StringName> classes;
	ClassDB::get_class_list(&classes);
	for (const List<StringName>::Element *E = classes.front(); E; E = E->next()) {
		get_or_create_godot_class_pytype(E->get());
	}

	// Register GlobalConstants (OK, ERR_*, KEY_*, PROPERTY_HINT_*, etc.)
	int gcount = GlobalConstants::get_global_constant_count();
	for (int i = 0; i < gcount; i++) {
		const char *name = GlobalConstants::get_global_constant_name(i);
		int val = GlobalConstants::get_global_constant_value(i);
		PyObject *py_val = PyLong_FromLong(val);
		PyDict_SetItemString(godot_module_dict, name, py_val);
		Py_DECREF(py_val);
	}

	// Register Engine singletons (Input, OS, Engine, ResourceLoader, etc.)
	List<Engine::Singleton> singletons;
	Engine::get_singleton()->get_singletons(&singletons);
	for (const List<Engine::Singleton>::Element *E = singletons.front(); E; E = E->next()) {
		if (E->get().ptr) {
			godot_py_inject_global(E->get().name, Variant(E->get().ptr));
		}
	}

	// Add globalized res:// to sys.path for filesystem convenience, plus custom res:// hook for .pck
	String res_dir = ProjectSettings::get_singleton()->globalize_path("res://");
	if (!res_dir.empty()) {
		PyObject *sys_path = PySys_GetObject("path"); // borrowed
		if (sys_path && PyList_Check(sys_path)) {
			PyObject *p = godot_string_to_py(res_dir);
			PyList_Insert(sys_path, 0, p);
			Py_DECREF(p);
		}
	}

	install_res_import_hook();
}

void godot_py_finish_bindings() {
	Py_CLEAR(godot_class_types);
	godot_module_dict = nullptr;
	godot_module = nullptr;
	for (int i = 0; i < Variant::VARIANT_MAX; i++) {
		variant_type_map[i] = nullptr;
	}
}

void godot_py_inject_global(const StringName &p_name, const Variant &p_value) {
	if (!godot_module_dict) {
		return;
	}
	PyObject *py_val = godot_variant_to_pyobject(p_value);
	if (py_val) {
		PyDict_SetItemString(godot_module_dict, String(p_name).utf8().get_data(), py_val);
		Py_DECREF(py_val);
	}
}

void godot_py_remove_global(const StringName &p_name) {
	if (!godot_module_dict) {
		return;
	}
	PyObject *key = godot_string_to_py(String(p_name));
	if (PyDict_Contains(godot_module_dict, key) == 1) {
		PyDict_DelItem(godot_module_dict, key);
	}
	Py_DECREF(key);
}

// ============================================================================
// Variant <-> PyObject Conversion
// ============================================================================

PyObject *godot_variant_to_pyobject(const Variant &p_var, int p_depth) {
	if (p_depth > Variant::MAX_RECURSION_DEPTH) {
		PyErr_SetString(PyExc_RecursionError, "Godot Variant max recursion depth exceeded");
		return nullptr;
	}

	switch (p_var.get_type()) {
		case Variant::NIL: {
			Py_RETURN_NONE;
		}
		case Variant::BOOL: {
			return PyBool_FromLong(bool(p_var) ? 1 : 0);
		}
		case Variant::INT: {
			return PyLong_FromLongLong((int64_t)p_var);
		}
		case Variant::REAL: {
			return PyFloat_FromDouble((double)p_var);
		}
		case Variant::STRING: {
			return godot_string_to_py(String(p_var));
		}
		case Variant::VECTOR2:
		case Variant::RECT2:
		case Variant::VECTOR3:
		case Variant::TRANSFORM2D:
		case Variant::PLANE:
		case Variant::QUAT:
		case Variant::AABB:
		case Variant::BASIS:
		case Variant::TRANSFORM:
		case Variant::COLOR:
		case Variant::NODE_PATH:
		case Variant::_RID: {
			PyTypeObject *tp = variant_type_map[p_var.get_type()];
			if (!tp) {
				Py_RETURN_NONE;
			}
			PyGodotVariant *pv = (PyGodotVariant *)tp->tp_alloc(tp, 0);
			if (!pv) {
				return nullptr;
			}
			pv->vtype = p_var.get_type();
			pv->value = memnew(Variant(p_var));
			return (PyObject *)pv;
		}
		case Variant::OBJECT: {
			Object *obj = p_var;
			if (!obj || p_var.is_invalid_object()) {
				Py_RETURN_NONE;
			}

			// If this Object already has a PythonScriptInstance, return its live Python `self` object!
			ScriptInstance *si = obj->get_script_instance();
			if (si && si->get_language() == PythonLanguage::get_singleton()) {
				PythonScriptInstance *psi = static_cast<PythonScriptInstance *>(si);
				PyObject *py_inst = psi->get_py_instance();
				if (py_inst) {
					PyGodotObject *gobj = (PyGodotObject *)py_inst;
					if (obj->is_reference() && !gobj->ref_holder && psi->_get_owns_py_ref()) {
						// Transfer Python ownership from ScriptInstance to ref_holder to avoid Ref<->Py cycles.
						Ref<Reference> r(Object::cast_to<Reference>(obj));
						gobj->ref_holder = memnew(Ref<Reference>(r));
						psi->_set_owns_py_ref(false);
						return py_inst; // steals psi's refcount (net 0 change, caller now owns 1 ref)
					}
					Py_INCREF(py_inst);
					return py_inst;
				}
			}

			PyTypeObject *tp = (PyTypeObject *)get_or_create_godot_class_pytype(obj->get_class_name());
			if (!tp) {
				tp = &PyGodotObject_Type;
			}
			PyGodotObject *gobj = (PyGodotObject *)tp->tp_alloc(tp, 0);
			if (!gobj) {
				return nullptr;
			}
			gobj->dict = PyDict_New();
			gobj->object_id = (uint64_t)obj->get_instance_id();
			gobj->script_instance = nullptr;
			if (p_var.is_ref()) {
				Ref<Reference> r(Object::cast_to<Reference>(obj));
				gobj->ref_holder = memnew(Ref<Reference>(r));
			} else {
				gobj->ref_holder = nullptr;
			}
			return (PyObject *)gobj;
		}
		case Variant::ARRAY: {
			Array arr = p_var;
			PyObject *list = PyList_New(arr.size());
			if (!list) {
				return nullptr;
			}
			for (int i = 0; i < arr.size(); i++) {
				PyObject *item = godot_variant_to_pyobject(arr[i], p_depth + 1);
				if (!item) {
					Py_DECREF(list);
					return nullptr;
				}
				PyList_SET_ITEM(list, i, item);
			}
			return list;
		}
		case Variant::DICTIONARY: {
			Dictionary dict = p_var;
			PyObject *py_dict = PyDict_New();
			if (!py_dict) {
				return nullptr;
			}
			List<Variant> keys;
			dict.get_key_list(&keys);
			for (const List<Variant>::Element *E = keys.front(); E; E = E->next()) {
				PyObject *k = godot_variant_to_pyobject(E->get(), p_depth + 1);
				PyObject *v = godot_variant_to_pyobject(dict[E->get()], p_depth + 1);
				if (!k || !v || PyDict_SetItem(py_dict, k, v) < 0) {
					Py_XDECREF(k);
					Py_XDECREF(v);
					Py_DECREF(py_dict);
					return nullptr;
				}
				Py_DECREF(k);
				Py_DECREF(v);
			}
			return py_dict;
		}
		case Variant::POOL_BYTE_ARRAY: {
			PoolByteArray pba = p_var;
			PoolByteArray::Read r = pba.read();
			return PyBytes_FromStringAndSize((const char *)r.ptr(), pba.size());
		}
		case Variant::POOL_INT_ARRAY: {
			PoolIntArray pia = p_var;
			PoolIntArray::Read r = pia.read();
			PyObject *list = PyList_New(pia.size());
			for (int i = 0; i < pia.size(); i++) {
				PyList_SET_ITEM(list, i, PyLong_FromLong(r[i]));
			}
			return list;
		}
		case Variant::POOL_REAL_ARRAY: {
			PoolRealArray pra = p_var;
			PoolRealArray::Read r = pra.read();
			PyObject *list = PyList_New(pra.size());
			for (int i = 0; i < pra.size(); i++) {
				PyList_SET_ITEM(list, i, PyFloat_FromDouble((double)r[i]));
			}
			return list;
		}
		case Variant::POOL_STRING_ARRAY: {
			PoolStringArray psa = p_var;
			PoolStringArray::Read r = psa.read();
			PyObject *list = PyList_New(psa.size());
			for (int i = 0; i < psa.size(); i++) {
				PyList_SET_ITEM(list, i, godot_string_to_py(r[i]));
			}
			return list;
		}
		case Variant::POOL_VECTOR2_ARRAY: {
			PoolVector2Array pva = p_var;
			PoolVector2Array::Read r = pva.read();
			PyObject *list = PyList_New(pva.size());
			for (int i = 0; i < pva.size(); i++) {
				PyList_SET_ITEM(list, i, godot_variant_to_pyobject(Variant(r[i]), p_depth + 1));
			}
			return list;
		}
		case Variant::POOL_VECTOR3_ARRAY: {
			PoolVector3Array pva = p_var;
			PoolVector3Array::Read r = pva.read();
			PyObject *list = PyList_New(pva.size());
			for (int i = 0; i < pva.size(); i++) {
				PyList_SET_ITEM(list, i, godot_variant_to_pyobject(Variant(r[i]), p_depth + 1));
			}
			return list;
		}
		case Variant::POOL_COLOR_ARRAY: {
			PoolColorArray pca = p_var;
			PoolColorArray::Read r = pca.read();
			PyObject *list = PyList_New(pca.size());
			for (int i = 0; i < pca.size(); i++) {
				PyList_SET_ITEM(list, i, godot_variant_to_pyobject(Variant(r[i]), p_depth + 1));
			}
			return list;
		}
		default: {
			Py_RETURN_NONE;
		}
	}
}

Variant godot_pyobject_to_variant(PyObject *p_obj, bool *r_ok, int p_depth) {
	if (r_ok) {
		*r_ok = true;
	}
	if (!p_obj || p_obj == Py_None) {
		return Variant();
	}
	if (p_depth > Variant::MAX_RECURSION_DEPTH) {
		if (r_ok) {
			*r_ok = false;
		}
		PyErr_SetString(PyExc_RecursionError, "Python object max recursion depth exceeded");
		return Variant();
	}

	// Bool check MUST come before int check (bool subclasses int in Python).
	if (PyBool_Check(p_obj)) {
		return Variant(p_obj == Py_True);
	}
	if (PyLong_Check(p_obj)) {
		int64_t val = (int64_t)PyLong_AsLongLong(p_obj);
		if (PyErr_Occurred()) {
			if (r_ok) {
				*r_ok = false;
			}
			return Variant();
		}
		return Variant(val);
	}
	if (PyFloat_Check(p_obj)) {
		return Variant(PyFloat_AsDouble(p_obj));
	}
	if (PyUnicode_Check(p_obj)) {
		return Variant(godot_py_to_string(p_obj));
	}
	if (PyBytes_Check(p_obj)) {
		char *buf = nullptr;
		Py_ssize_t len = 0;
		PyBytes_AsStringAndSize(p_obj, &buf, &len);
		PoolByteArray pba;
		pba.resize((int)len);
		if (len > 0) {
			PoolByteArray::Write w = pba.write();
			memcpy(w.ptr(), buf, (size_t)len);
		}
		return Variant(pba);
	}
	if (PyByteArray_Check(p_obj)) {
		Py_ssize_t len = PyByteArray_Size(p_obj);
		const char *buf = PyByteArray_AsString(p_obj);
		PoolByteArray pba;
		pba.resize((int)len);
		if (len > 0) {
			PoolByteArray::Write w = pba.write();
			memcpy(w.ptr(), buf, (size_t)len);
		}
		return Variant(pba);
	}

	// Check wrapped Godot Variant types
	if (find_variant_type_for_pytype(Py_TYPE(p_obj)) != Variant::NIL) {
		PyGodotVariant *pv = (PyGodotVariant *)p_obj;
		return pv->value ? *pv->value : Variant();
	}

	// Check wrapped Godot Object types
	if (PyObject_TypeCheck(p_obj, &PyGodotObject_Type)) {
		PyGodotObject *gobj = (PyGodotObject *)p_obj;
		Object *obj = py_godot_object_get_ptr(gobj);
		if (!obj) {
			return Variant();
		}
		if (obj->is_reference()) {
			Ref<Reference> r(Object::cast_to<Reference>(obj));
			return Variant(r);
		}
		return Variant(obj);
	}

	if (PyList_Check(p_obj) || PyTuple_Check(p_obj)) {
		Py_ssize_t n = PySequence_Fast_GET_SIZE(p_obj);
		PyObject **items = PySequence_Fast_ITEMS(p_obj);
		Array arr;
		arr.resize((int)n);
		for (Py_ssize_t i = 0; i < n; i++) {
			bool item_ok = true;
			arr[(int)i] = godot_pyobject_to_variant(items[i], &item_ok, p_depth + 1);
			if (!item_ok) {
				if (r_ok) {
					*r_ok = false;
				}
				return Variant();
			}
		}
		return Variant(arr);
	}

	if (PyDict_Check(p_obj)) {
		Dictionary dict;
		PyObject *key = nullptr;
		PyObject *val = nullptr;
		Py_ssize_t pos = 0;
		while (PyDict_Next(p_obj, &pos, &key, &val)) {
			bool k_ok = true;
			bool v_ok = true;
			Variant vk = godot_pyobject_to_variant(key, &k_ok, p_depth + 1);
			Variant vv = godot_pyobject_to_variant(val, &v_ok, p_depth + 1);
			if (!k_ok || !v_ok) {
				if (r_ok) {
					*r_ok = false;
				}
				return Variant();
			}
			dict[vk] = vv;
		}
		return Variant(dict);
	}

	if (r_ok) {
		*r_ok = false;
	}
	return Variant();
}

// ============================================================================
// Script Inspection & Instance Helpers
// ============================================================================

static bool is_python_script_class(PyObject *p_obj) {
	if (!p_obj || !PyType_Check(p_obj)) {
		return false;
	}
	PyTypeObject *tp = (PyTypeObject *)p_obj;
	if (!PyType_IsSubtype(tp, &PyGodotObject_Type)) {
		return false;
	}
	// Exclude the native C++ class wrappers generated for `godot.*`
	PyObject *mod = PyDict_GetItemString(tp->tp_dict, "__module__");
	if (mod && PyUnicode_Check(mod) && godot_py_to_string(mod) == "godot") {
		return false;
	}
	return true;
}

static void inspect_callable_method(const StringName &p_name, PyObject *p_callable, MethodInfo &r_mi) {
	r_mi = MethodInfo(String(p_name));
	PyObject *func = p_callable;
	if (PyObject_HasAttrString(p_callable, "__func__")) {
		func = PyObject_GetAttrString(p_callable, "__func__");
	} else {
		Py_INCREF(func);
	}

	PyObject *code = PyObject_HasAttrString(func, "__code__") ? PyObject_GetAttrString(func, "__code__") : nullptr;
	if (code) {
		PyObject *argcount_obj = PyObject_GetAttrString(code, "co_argcount");
		PyObject *varnames_obj = PyObject_GetAttrString(code, "co_varnames");
		if (argcount_obj && PyLong_Check(argcount_obj) && varnames_obj && PyTuple_Check(varnames_obj)) {
			long argc = PyLong_AsLong(argcount_obj);
			// Skip `self` (index 0) when present
			for (long i = 1; i < argc && i < PyTuple_GET_SIZE(varnames_obj); i++) {
				String arg_name = godot_py_to_string(PyTuple_GET_ITEM(varnames_obj, i));
				r_mi.arguments.push_back(PropertyInfo(Variant::NIL, arg_name, PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT));
			}
		}
		Py_XDECREF(argcount_obj);
		Py_XDECREF(varnames_obj);
		Py_DECREF(code);
	}
	Py_XDECREF(func);
}

bool godot_py_inspect_ast(const String &p_source, PythonASTInfo &r_info) {
	r_info = PythonASTInfo();

	static const char *inspect_code =
			"import ast\n"
			"def _godot_inspect_source(src):\n"
			"    try:\n"
			"        tree = ast.parse(src)\n"
			"    except SyntaxError as e:\n"
			"        return (False, e.lineno or 1, e.offset or 1, e.msg or 'SyntaxError', [])\n"
			"    out = []\n"
			"    for node in tree.body:\n"
			"        if isinstance(node, ast.ClassDef):\n"
			"            base = ''\n"
			"            if node.bases:\n"
			"                b = node.bases[0]\n"
			"                if isinstance(b, ast.Attribute):\n"
			"                    base = b.attr\n"
			"                elif isinstance(b, ast.Name):\n"
			"                    base = b.id\n"
			"            out.append(('class', node.name, '', base, [], node.lineno))\n"
			"            for item in node.body:\n"
			"                if isinstance(item, (ast.FunctionDef, ast.AsyncFunctionDef)):\n"
			"                    args = [a.arg for a in item.args.args if a.arg != 'self']\n"
			"                    out.append(('func', item.name, node.name, '', args, item.lineno))\n"
			"                elif isinstance(item, ast.Assign):\n"
			"                    kind = 'prop'\n"
			"                    if isinstance(item.value, ast.Call) and isinstance(item.value.func, ast.Attribute):\n"
			"                        if item.value.func.attr == 'signal':\n"
			"                            kind = 'signal'\n"
			"                    for t in item.targets:\n"
			"                        if isinstance(t, ast.Name):\n"
			"                            out.append((kind, t.id, node.name, '', [], item.lineno))\n"
			"                elif isinstance(item, ast.AnnAssign) and isinstance(item.target, ast.Name):\n"
			"                    out.append(('prop', item.target.id, node.name, '', [], item.lineno))\n"
			"        elif isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):\n"
			"            args = [a.arg for a in node.args.args]\n"
			"            out.append(('func', node.name, '', '', args, node.lineno))\n"
			"    return (True, 0, 0, '', out)\n";

	PyObject *main_mod = PyImport_AddModule("__main__");
	PyObject *main_dict = PyModule_GetDict(main_mod);
	PyObject *fn = PyDict_GetItemString(main_dict, "_godot_inspect_source");
	if (!fn) {
		PyObject *res = PyRun_String(inspect_code, Py_file_input, main_dict, main_dict);
		if (!res) {
			PyErr_Clear();
			return false;
		}
		Py_DECREF(res);
		fn = PyDict_GetItemString(main_dict, "_godot_inspect_source");
		if (!fn) {
			return false;
		}
	}

	PyObject *py_src = godot_string_to_py(p_source);
	PyObject *tuple = PyObject_CallFunctionObjArgs(fn, py_src, nullptr);
	Py_DECREF(py_src);

	if (!tuple || !PyTuple_Check(tuple) || PyTuple_GET_SIZE(tuple) < 5) {
		Py_XDECREF(tuple);
		PyErr_Clear();
		return false;
	}

	r_info.ok = (PyTuple_GET_ITEM(tuple, 0) == Py_True);
	r_info.error_line = (int)PyLong_AsLong(PyTuple_GET_ITEM(tuple, 1));
	r_info.error_col = (int)PyLong_AsLong(PyTuple_GET_ITEM(tuple, 2));
	r_info.error_msg = godot_py_to_string(PyTuple_GET_ITEM(tuple, 3));

	PyObject *list = PyTuple_GET_ITEM(tuple, 4);
	if (PyList_Check(list)) {
		Py_ssize_t n = PyList_GET_SIZE(list);
		for (Py_ssize_t i = 0; i < n; i++) {
			PyObject *item = PyList_GET_ITEM(list, i);
			if (!PyTuple_Check(item) || PyTuple_GET_SIZE(item) < 6) {
				continue;
			}
			PythonASTSymbol sym;
			String k = godot_py_to_string(PyTuple_GET_ITEM(item, 0));
			if (k == "class") {
				sym.kind = PythonASTSymbol::SYMBOL_CLASS;
			} else if (k == "func") {
				sym.kind = PythonASTSymbol::SYMBOL_FUNCTION;
			} else if (k == "signal") {
				sym.kind = PythonASTSymbol::SYMBOL_SIGNAL;
			} else {
				sym.kind = PythonASTSymbol::SYMBOL_PROPERTY;
			}
			sym.name = godot_py_to_string(PyTuple_GET_ITEM(item, 1));
			sym.class_name = godot_py_to_string(PyTuple_GET_ITEM(item, 2));
			sym.base_class = godot_py_to_string(PyTuple_GET_ITEM(item, 3));
			PyObject *args_list = PyTuple_GET_ITEM(item, 4);
			if (PyList_Check(args_list)) {
				for (Py_ssize_t a = 0; a < PyList_GET_SIZE(args_list); a++) {
					sym.args.push_back(godot_py_to_string(PyList_GET_ITEM(args_list, a)));
				}
			}
			sym.line = (int)PyLong_AsLong(PyTuple_GET_ITEM(item, 5));
			r_info.symbols.push_back(sym);
		}
	}

	Py_DECREF(tuple);
	return true;
}

bool godot_py_extract_script_meta(PyObject *p_module_dict, const String &p_path, PythonScriptMeta &r_meta) {
	r_meta = PythonScriptMeta();
	if (!p_module_dict || !PyDict_Check(p_module_dict)) {
		return false;
	}

	// Collect candidate Python classes inheriting from godot.<Class> defined in this module.
	PyObject *mod_name_obj = PyDict_GetItemString(p_module_dict, "__name__");
	String mod_name = mod_name_obj ? godot_py_to_string(mod_name_obj) : String();

	PyObject *chosen_cls = nullptr;
	PyObject *key = nullptr;
	PyObject *val = nullptr;
	Py_ssize_t pos = 0;

	while (PyDict_Next(p_module_dict, &pos, &key, &val)) {
		if (!is_python_script_class(val)) {
			continue;
		}
		PyTypeObject *tp = (PyTypeObject *)val;
		PyObject *cls_mod = PyDict_GetItemString(tp->tp_dict, "__module__");
		if (cls_mod && !mod_name.empty() && godot_py_to_string(cls_mod) != mod_name) {
			continue; // Skip imported base classes
		}
		chosen_cls = val;
		// Prefer a class whose name matches the file's basename (case-insensitive)
		if (!p_path.empty()) {
			String expected = p_path.get_file().get_basename().to_lower().replace("_", "");
			String actual = godot_py_to_string(key).to_lower().replace("_", "");
			if (expected == actual) {
				break;
			}
		}
	}

	if (!chosen_cls) {
		return false;
	}

	PyTypeObject *cls_type = (PyTypeObject *)chosen_cls;
	r_meta.py_class = chosen_cls;
	r_meta.base_type = find_native_godot_class(cls_type);
	if (r_meta.base_type == StringName()) {
		r_meta.base_type = "Object";
	}

	PyObject *tool_attr = PyDict_GetItemString(cls_type->tp_dict, "__godot_tool__");
	r_meta.is_tool = (tool_attr == Py_True);

	// Walk MRO (excluding native godot.* bases and object) from base-most to derived
	PyObject *mro = cls_type->tp_mro;
	if (mro && PyTuple_Check(mro)) {
		Py_ssize_t mro_len = PyTuple_GET_SIZE(mro);
		for (Py_ssize_t i = mro_len - 1; i >= 0; i--) {
			PyObject *base = PyTuple_GET_ITEM(mro, i);
			if (!is_python_script_class(base)) {
				continue;
			}
			PyTypeObject *btp = (PyTypeObject *)base;
			PyObject *bdict = btp->tp_dict;
			PyObject *k = nullptr;
			PyObject *v = nullptr;
			Py_ssize_t bpos = 0;

			while (PyDict_Next(bdict, &bpos, &k, &v)) {
				String sname = godot_py_to_string(k);
				if (sname.begins_with("__") && sname.ends_with("__")) {
					continue;
				}
				StringName sn(sname);

				if (PyObject_TypeCheck(v, &PyGodotExport_Type)) {
					PyGodotExport *exp = (PyGodotExport *)v;
					if (exp->prop_name && exp->prop_name->empty()) {
						*exp->prop_name = sname;
					}
					PropertyInfo pi(exp->vtype, sname, exp->hint, exp->hint_string ? *exp->hint_string : "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_SCRIPT_VARIABLE);
					if (!r_meta.properties_info.has(sn)) {
						r_meta.properties_order.push_back(pi);
					}
					r_meta.properties_info[sn] = pi;
					r_meta.property_defaults[sn] = exp->default_val ? *exp->default_val : Variant();
				} else if (PyObject_TypeCheck(v, &PyGodotSignal_Type)) {
					PyGodotSignal *sig = (PyGodotSignal *)v;
					MethodInfo mi(sname);
					if (sig->arg_names) {
						for (int a = 0; a < sig->arg_names->size(); a++) {
							mi.arguments.push_back(PropertyInfo(Variant::NIL, (*sig->arg_names)[a], PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT));
						}
					}
					r_meta.signals[sn] = mi;
				} else if (PyCallable_Check(v)) {
					MethodInfo mi;
					inspect_callable_method(sn, v, mi);
					r_meta.methods[sn] = mi;
				} else if (!PyObject_HasAttrString(v, "__get__")) {
					// Plain class attribute -> expose as script constant if convertible
					bool ok = true;
					Variant cval = godot_pyobject_to_variant(v, &ok);
					if (ok) {
						r_meta.constants[sn] = cval;
					} else {
						PyErr_Clear();
					}
				}
			}
		}
	}

	r_meta.valid = true;
	return true;
}

PyObject *godot_py_create_script_instance_object(PyObject *p_py_class, Object *p_owner, const PythonScriptMeta &p_meta, PythonScriptInstance *p_psi) {
	if (!p_py_class || !PyType_Check(p_py_class)) {
		return nullptr;
	}
	PyTypeObject *tp = (PyTypeObject *)p_py_class;
	PyGodotObject *py_obj = (PyGodotObject *)tp->tp_alloc(tp, 0);
	if (!py_obj) {
		return nullptr;
	}
	py_obj->dict = PyDict_New();
	py_obj->object_id = p_owner ? (uint64_t)p_owner->get_instance_id() : 0;
	py_obj->ref_holder = nullptr; // Lifetime driven by Godot C++ Object / ScriptInstance
	py_obj->script_instance = p_psi;

	// Seed exported defaults in instance __dict__
	for (const Map<StringName, Variant>::Element *E = p_meta.property_defaults.front(); E; E = E->next()) {
		PyObject *k = godot_string_to_py(String(E->key()));
		PyObject *v = godot_variant_to_pyobject(E->get());
		if (k && v) {
			PyDict_SetItem(py_obj->dict, k, v);
		}
		Py_XDECREF(k);
		Py_XDECREF(v);
	}

	// Call user-defined __init__(self) if overridden on a Python script class
	PyObject *init_fn = PyObject_GetAttrString((PyObject *)py_obj, "__init__");
	if (init_fn) {
		// Only call if it's a bound method on a Python class (not object.__init__ wrapper_descriptor)
		if (PyMethod_Check(init_fn)) {
			PyObject *res = PyObject_CallNoArgs(init_fn);
			if (!res) {
				String tb = godot_py_fetch_traceback();
				ERR_PRINT("Python __init__ error:\n" + tb);
			} else {
				Py_DECREF(res);
			}
		}
		Py_DECREF(init_fn);
	} else {
		PyErr_Clear();
	}

	return (PyObject *)py_obj;
}

void godot_py_detach_script_instance_object(PyObject *p_py_instance) {
	if (!p_py_instance || !PyObject_TypeCheck(p_py_instance, &PyGodotObject_Type)) {
		return;
	}
	PyGodotObject *gobj = (PyGodotObject *)p_py_instance;
	gobj->script_instance = nullptr;
	gobj->object_id = 0;
}

void godot_py_on_refcount_incremented(PyObject *p_py_instance, PythonScriptInstance *p_psi) {
	if (!p_py_instance || !p_psi) {
		return;
	}
	PyGodotObject *gobj = (PyGodotObject *)p_py_instance;
	if (!p_psi->_get_owns_py_ref() && gobj->ref_holder) {
		// Godot took another Ref<Reference>; hand Python ownership to ScriptInstance and drop ref_holder.
		Ref<Reference> *r = static_cast<Ref<Reference> *>(gobj->ref_holder);
		if (r->is_valid() && (*r)->reference_get_count() > 1) {
			Py_INCREF(p_py_instance);
			p_psi->_set_owns_py_ref(true);
			gobj->ref_holder = nullptr;
			memdelete(r);
		}
	}
}

bool godot_py_on_refcount_decremented(PyObject *p_py_instance, PythonScriptInstance *p_psi) {
	// Return true to allow Godot Reference deletion when Godot refcount reaches 0.
	return true;
}

bool godot_py_has_script_method(PyObject *p_py_instance, const StringName &p_method) {
	if (!p_py_instance) {
		return false;
	}
	PyObject *name_py = godot_string_to_py(String(p_method));
	PyObject *attr = _PyType_Lookup(Py_TYPE(p_py_instance), name_py);
	Py_DECREF(name_py);
	return attr && PyCallable_Check(attr);
}

bool godot_py_instance_set(PyObject *p_py_instance, const StringName &p_name, const Variant &p_value, bool p_is_script_prop) {
	if (!p_py_instance || !PyObject_TypeCheck(p_py_instance, &PyGodotObject_Type)) {
		return false;
	}
	PyGodotObject *gobj = (PyGodotObject *)p_py_instance;
	PyObject *py_name = godot_string_to_py(String(p_name));

	bool should_set = p_is_script_prop;
	if (!should_set && gobj->dict) {
		should_set = (PyDict_Contains(gobj->dict, py_name) == 1);
	}
	if (!should_set) {
		PyObject *descr = _PyType_Lookup(Py_TYPE(p_py_instance), py_name);
		if (descr && Py_TYPE(descr)->tp_descr_set != nullptr) {
			should_set = true;
		}
	}

	if (!should_set) {
		Py_DECREF(py_name);
		return false;
	}

	PyObject *py_val = godot_variant_to_pyobject(p_value);
	if (!py_val) {
		Py_DECREF(py_name);
		PyErr_Clear();
		return false;
	}

	int rc = PyObject_GenericSetAttr(p_py_instance, py_name, py_val);
	Py_DECREF(py_name);
	Py_DECREF(py_val);
	if (rc < 0) {
		PyErr_Clear();
		return false;
	}
	return true;
}

bool godot_py_instance_get(PyObject *p_py_instance, const StringName &p_name, Variant &r_ret) {
	if (!p_py_instance) {
		return false;
	}
	PyObject *py_name = godot_string_to_py(String(p_name));
	PyObject *py_val = PyObject_GenericGetAttr(p_py_instance, py_name);
	Py_DECREF(py_name);

	if (!py_val) {
		PyErr_Clear();
		return false;
	}

	if (PyCallable_Check(py_val)) {
		Py_DECREF(py_val);
		return false;
	}

	bool ok = true;
	r_ret = godot_pyobject_to_variant(py_val, &ok);
	Py_DECREF(py_val);
	if (!ok) {
		PyErr_Clear();
		return false;
	}
	return true;
}

PyObject *godot_py_get_script_method(PyObject *p_py_instance, const StringName &p_method) {
	if (!p_py_instance) {
		return nullptr;
	}
	if (!godot_py_has_script_method(p_py_instance, p_method)) {
		return nullptr;
	}
	PyObject *name_py = godot_string_to_py(String(p_method));
	PyObject *bound = PyObject_GenericGetAttr(p_py_instance, name_py);
	Py_DECREF(name_py);
	if (!bound) {
		PyErr_Clear();
		return nullptr;
	}
	return bound;
}
