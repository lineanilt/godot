#ifndef PYTHON_API_H
#define PYTHON_API_H

// Must be included BEFORE any standard or Godot headers in .cpp files.

#if defined(_WIN32) && defined(_DEBUG)
#define GODOT_PY_RESTORE_DEBUG
#undef _DEBUG
#endif

#define PY_SSIZE_T_CLEAN
#include <Python.h>

#ifdef GODOT_PY_RESTORE_DEBUG
#define _DEBUG
#undef GODOT_PY_RESTORE_DEBUG
#endif

#ifdef slots
#undef slots
#endif

class PythonGILGuard {
	PyGILState_STATE state;
	bool acquired;

public:
	PythonGILGuard() :
			acquired(false) {
		if (Py_IsInitialized()) {
			state = PyGILState_Ensure();
			acquired = true;
		}
	}

	~PythonGILGuard() {
		if (acquired && Py_IsInitialized()) {
			PyGILState_Release(state);
		}
	}

	bool is_acquired() const { return acquired; }

	PythonGILGuard(const PythonGILGuard &) = delete;
	PythonGILGuard &operator=(const PythonGILGuard &) = delete;
};

#endif // PYTHON_API_H
