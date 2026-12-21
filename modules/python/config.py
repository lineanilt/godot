import os
import subprocess
import sys


def _get_arg(name, env_name):
    try:
        from SCons.Script import ARGUMENTS
        val = ARGUMENTS.get(name, "")
        if val:
            return val
    except Exception:
        pass
    return os.environ.get(env_name, "")


def _run_capture(cmd):
    try:
        out = subprocess.check_output(cmd, stderr=subprocess.DEVNULL)
        return out.decode("utf-8", errors="replace").strip()
    except Exception:
        return ""


def _has_python_header(inc_paths):
    for p in inc_paths:
        if p and os.path.isfile(os.path.join(p, "Python.h")):
            return True
    return False


def _has_python_linux():
    inc_override = _get_arg("python_include", "PYTHON_INCLUDE")
    lib_override = _get_arg("python_lib", "PYTHON_LIB")
    if inc_override and lib_override:
        if _has_python_header(inc_override.split(os.pathsep)):
            return True
        return False

    # 1. pkg-config
    cflags = _run_capture(["pkg-config", "--cflags", "python-3.12-embed"])
    libs = _run_capture(["pkg-config", "--libs", "python-3.12-embed"])
    if cflags and libs:
        incs = [tok[2:] for tok in cflags.split() if tok.startswith("-I")]
        if _has_python_header(incs):
            return True

    # 2. python3.12-config
    includes = _run_capture(["python3.12-config", "--includes"])
    ldflags = _run_capture(["python3.12-config", "--embed", "--ldflags"])
    if includes and ldflags:
        incs = [tok[2:] for tok in includes.split() if tok.startswith("-I")]
        if _has_python_header(incs):
            return True

    # 3. Fallback: python3.12 sysconfig
    py_exe = sys.executable if sys.version_info[:2] == (3, 12) else "python3.12"
    inc = _run_capture([py_exe, "-c", "import sysconfig; print(sysconfig.get_path('include') or '')"])
    libdir = _run_capture([py_exe, "-c", "import sysconfig; print(sysconfig.get_config_var('LIBDIR') or '')"])
    ldlibrary = _run_capture([py_exe, "-c", "import sysconfig; print(sysconfig.get_config_var('LDLIBRARY') or '')"])
    if inc and os.path.isfile(os.path.join(inc, "Python.h")) and libdir and ldlibrary:
        if os.path.isfile(os.path.join(libdir, ldlibrary)):
            return True

    return False


def _has_python_windows():
    inc_override = _get_arg("python_include", "PYTHON_INCLUDE")
    lib_override = _get_arg("python_lib", "PYTHON_LIB")
    if inc_override and lib_override:
        return _has_python_header(inc_override.split(os.pathsep))

    py_dir = _get_arg("python_dir", "PYTHON_DIR")
    if not py_dir:
        if sys.version_info[:2] == (3, 12):
            py_dir = sys.base_prefix
        else:
            py_dir = _run_capture(["py", "-3.12", "-c", "import sys; print(sys.base_prefix)"])
            if not py_dir:
                py_dir = _run_capture(
                    ["python", "-c", "import sys; print(sys.base_prefix if sys.version_info[:2]==(3,12) else '')"]
                )

    if not py_dir or not os.path.isdir(py_dir):
        return False

    has_header = os.path.isfile(os.path.join(py_dir, "include", "Python.h"))
    has_lib = os.path.isfile(os.path.join(py_dir, "libs", "python312.lib"))
    return has_header and has_lib


def can_build(env, platform):
    if platform not in ("x11", "windows", "server"):
        return False

    found = _has_python_windows() if platform == "windows" else _has_python_linux()
    if not found:
        print("Notice [modules/python]: Python 3.12 dev headers/library not found; skipping Python module.")
    return found


def configure(env):
    pass
