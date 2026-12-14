// SPDX-License-Identifier: MPL-2.0

#include "csharp_lsp_client.h"

#ifdef TOOLS_ENABLED

#include "../godotsharp_dirs.h"
#include "core/io/json.h"
#include "core/os/file_access.h"
#include "core/os/os.h"
#include "core/print_string.h"
#include "core/project_settings.h"
#include "editor/editor_settings.h"

#include <string.h>

#ifdef UNIX_ENABLED
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#elif defined(WINDOWS_ENABLED)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static CSharpLspClient *lsp_singleton = nullptr;

CSharpLspClient *CSharpLspClient::get_singleton() {
	if (!lsp_singleton) {
		lsp_singleton = memnew(CSharpLspClient);
	}
	return lsp_singleton;
}

void CSharpLspClient::destroy_singleton() {
	if (lsp_singleton) {
		lsp_singleton->shutdown();
		memdelete(lsp_singleton);
		lsp_singleton = nullptr;
	}
}

CSharpLspClient::~CSharpLspClient() {
	shutdown();
}

static Vector<String> _split_cli_args(const String &p_args) {
	Vector<String> out;
	String cur;
	bool in_quote = false;
	CharType quote_char = 0;

	for (int i = 0; i < p_args.length(); i++) {
		CharType c = p_args[i];
		if (in_quote) {
			if (c == quote_char) {
				in_quote = false;
			} else {
				cur += c;
			}
		} else if (c == '"' || c == '\'') {
			in_quote = true;
			quote_char = c;
		} else if (c == ' ' || c == '\t') {
			if (!cur.empty()) {
				out.push_back(cur);
				cur = String();
			}
		} else {
			cur += c;
		}
	}

	if (!cur.empty()) {
		out.push_back(cur);
	}

	return out;
}

String CSharpLspClient::path_to_uri(const String &p_abs_path) {
	String p = p_abs_path.replace("\\", "/");
	if (p.length() >= 2 && p[1] == ':') {
		p = "/" + p;
	}

	CharString utf8 = p.utf8();
	String encoded;
	const char *hex = "0123456789ABCDEF";
	for (int i = 0; i < utf8.length(); i++) {
		unsigned char c = (unsigned char)utf8[i];
		bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
				c == '/' || c == '-' || c == '_' || c == '.' || c == '~' || c == ':';
		if (safe) {
			encoded += (CharType)c;
		} else {
			encoded += '%';
			encoded += (CharType)hex[(c >> 4) & 0xF];
			encoded += (CharType)hex[c & 0xF];
		}
	}
	return "file://" + encoded;
}

String CSharpLspClient::uri_to_path(const String &p_uri) {
	String s = p_uri;
	if (s.begins_with("file://")) {
		s = s.substr(7, s.length() - 7);
	}

	Vector<uint8_t> bytes;
	for (int i = 0; i < s.length(); i++) {
		if (s[i] == '%' && i + 2 < s.length()) {
			String hex_str = s.substr(i + 1, 2);
			int val = hex_str.hex_to_int();
			bytes.push_back((uint8_t)val);
			i += 2;
		} else {
			CharString ch = s.substr(i, 1).utf8();
			for (int j = 0; j < ch.length(); j++) {
				bytes.push_back((uint8_t)ch[j]);
			}
		}
	}
	bytes.push_back(0);

	String decoded;
	decoded.parse_utf8((const char *)bytes.ptr());

#ifdef WINDOWS_ENABLED
	if (decoded.length() >= 3 && decoded[0] == '/' && decoded[2] == ':') {
		decoded = decoded.substr(1, decoded.length() - 1);
	}
#endif
	return decoded;
}

bool CSharpLspClient::_spawn_process(const String &p_command, const String &p_arguments, const String &p_working_dir) {
	Vector<String> args = _split_cli_args(p_arguments);

#ifdef UNIX_ENABLED
	int in_pipe[2] = { -1, -1 };
	int out_pipe[2] = { -1, -1 };

	if (pipe(in_pipe) != 0 || pipe(out_pipe) != 0) {
		if (in_pipe[0] != -1) {
			close(in_pipe[0]);
			close(in_pipe[1]);
		}
		if (out_pipe[0] != -1) {
			close(out_pipe[0]);
			close(out_pipe[1]);
		}
		return false;
	}

	pid_t pid = fork();
	if (pid < 0) {
		close(in_pipe[0]);
		close(in_pipe[1]);
		close(out_pipe[0]);
		close(out_pipe[1]);
		return false;
	}

	if (pid == 0) {
		dup2(in_pipe[0], STDIN_FILENO);
		dup2(out_pipe[1], STDOUT_FILENO);

		int devnull = open("/dev/null", O_WRONLY);
		if (devnull >= 0) {
			dup2(devnull, STDERR_FILENO);
			close(devnull);
		}

		close(in_pipe[0]);
		close(in_pipe[1]);
		close(out_pipe[0]);
		close(out_pipe[1]);

		if (!p_working_dir.empty()) {
			if (chdir(p_working_dir.utf8().get_data()) != 0) {
				_exit(127);
			}
		}

		Vector<CharString> arg_storage;
		arg_storage.push_back(p_command.utf8());
		for (int i = 0; i < args.size(); i++) {
			arg_storage.push_back(args[i].utf8());
		}

		Vector<char *> argv;
		for (int i = 0; i < arg_storage.size(); i++) {
			argv.push_back((char *)arg_storage[i].get_data());
		}
		argv.push_back(nullptr);

		execvp(arg_storage[0].get_data(), argv.ptrw());
		_exit(127);
	}

	close(in_pipe[0]);
	close(out_pipe[1]);

	stdin_fd = in_pipe[1];
	stdout_fd = out_pipe[0];
	child_pid = (int)pid;

	int flags = fcntl(stdout_fd, F_GETFL, 0);
	if (flags >= 0) {
		fcntl(stdout_fd, F_SETFL, flags | O_NONBLOCK);
	}

	return true;
#elif defined(WINDOWS_ENABLED)
	SECURITY_ATTRIBUTES sa;
	sa.nLength = sizeof(SECURITY_ATTRIBUTES);
	sa.bInheritHandle = TRUE;
	sa.lpSecurityDescriptor = NULL;

	HANDLE child_stdout_r = NULL;
	HANDLE child_stdout_w = NULL;
	HANDLE child_stdin_r = NULL;
	HANDLE child_stdin_w = NULL;

	if (!CreatePipe(&child_stdout_r, &child_stdout_w, &sa, 0)) {
		return false;
	}
	SetHandleInformation(child_stdout_r, HANDLE_FLAG_INHERIT, 0);

	if (!CreatePipe(&child_stdin_r, &child_stdin_w, &sa, 0)) {
		CloseHandle(child_stdout_r);
		CloseHandle(child_stdout_w);
		return false;
	}
	SetHandleInformation(child_stdin_w, HANDLE_FLAG_INHERIT, 0);

	HANDLE nul_err = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	STARTUPINFOW si;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES;
	si.hStdInput = child_stdin_r;
	si.hStdOutput = child_stdout_w;
	si.hStdError = nul_err != INVALID_HANDLE_VALUE ? nul_err : child_stdout_w;

	String cmdline = "\"" + p_command + "\"";
	for (int i = 0; i < args.size(); i++) {
		cmdline += " \"" + args[i].replace("\"", "\\\"") + "\"";
	}

	Vector<CharType> cmd_buf;
	cmd_buf.resize(cmdline.length() + 1);
	memcpy(cmd_buf.ptrw(), cmdline.c_str(), (size_t)(cmdline.length() + 1) * sizeof(CharType));

	const wchar_t *workdir_ptr = p_working_dir.empty() ? NULL : (const wchar_t *)p_working_dir.c_str();

	PROCESS_INFORMATION pi;
	ZeroMemory(&pi, sizeof(pi));

	BOOL ok = CreateProcessW(
			NULL,
			(LPWSTR)cmd_buf.ptrw(),
			NULL,
			NULL,
			TRUE,
			CREATE_NO_WINDOW,
			NULL,
			workdir_ptr,
			&si,
			&pi);

	CloseHandle(child_stdin_r);
	CloseHandle(child_stdout_w);
	if (nul_err != INVALID_HANDLE_VALUE) {
		CloseHandle(nul_err);
	}

	if (!ok) {
		CloseHandle(child_stdin_w);
		CloseHandle(child_stdout_r);
		return false;
	}

	stdin_handle = (void *)child_stdin_w;
	stdout_handle = (void *)child_stdout_r;
	process_handle = (void *)pi.hProcess;
	thread_handle = (void *)pi.hThread;
	return true;
#else
	return false;
#endif
}

void CSharpLspClient::_kill_process() {
#ifdef UNIX_ENABLED
	if (stdin_fd != -1) {
		close(stdin_fd);
		stdin_fd = -1;
	}
	if (stdout_fd != -1) {
		close(stdout_fd);
		stdout_fd = -1;
	}
	if (child_pid > 0) {
		int status = 0;
		if (waitpid((pid_t)child_pid, &status, WNOHANG) == 0) {
			kill((pid_t)child_pid, SIGTERM);
			OS::get_singleton()->delay_usec(50000);
			if (waitpid((pid_t)child_pid, &status, WNOHANG) == 0) {
				kill((pid_t)child_pid, SIGKILL);
				waitpid((pid_t)child_pid, &status, 0);
			}
		}
		child_pid = -1;
	}
#elif defined(WINDOWS_ENABLED)
	if (stdin_handle) {
		CloseHandle((HANDLE)stdin_handle);
		stdin_handle = nullptr;
	}
	if (stdout_handle) {
		CloseHandle((HANDLE)stdout_handle);
		stdout_handle = nullptr;
	}
	if (process_handle) {
		if (WaitForSingleObject((HANDLE)process_handle, 100) == WAIT_TIMEOUT) {
			TerminateProcess((HANDLE)process_handle, 0);
		}
		CloseHandle((HANDLE)process_handle);
		process_handle = nullptr;
	}
	if (thread_handle) {
		CloseHandle((HANDLE)thread_handle);
		thread_handle = nullptr;
	}
#endif
	read_buffer.clear();
}

bool CSharpLspClient::_is_process_alive() {
#ifdef UNIX_ENABLED
	if (child_pid <= 0) {
		return false;
	}
	int status = 0;
	pid_t res = waitpid((pid_t)child_pid, &status, WNOHANG);
	if (res == 0) {
		return true;
	}
	child_pid = -1;
	return false;
#elif defined(WINDOWS_ENABLED)
	if (!process_handle) {
		return false;
	}
	return WaitForSingleObject((HANDLE)process_handle, 0) == WAIT_TIMEOUT;
#else
	return false;
#endif
}

bool CSharpLspClient::_write_raw(const uint8_t *p_data, int p_len) {
#ifdef UNIX_ENABLED
	if (stdin_fd == -1) {
		return false;
	}
	int written = 0;
	while (written < p_len) {
		struct pollfd pfd;
		pfd.fd = stdin_fd;
		pfd.events = POLLOUT;
		pfd.revents = 0;
		int pr = ::poll(&pfd, 1, 500);
		if (pr <= 0 || (pfd.revents & (POLLERR | POLLHUP | POLLNVAL))) {
			return false;
		}
		ssize_t n = write(stdin_fd, p_data + written, (size_t)(p_len - written));
		if (n < 0) {
			if (errno == EINTR || errno == EAGAIN) {
				continue;
			}
			return false;
		}
		written += (int)n;
	}
	return true;
#elif defined(WINDOWS_ENABLED)
	if (!stdin_handle) {
		return false;
	}
	DWORD written_total = 0;
	while ((int)written_total < p_len) {
		DWORD w = 0;
		if (!WriteFile((HANDLE)stdin_handle, p_data + written_total, (DWORD)(p_len - written_total), &w, NULL)) {
			return false;
		}
		if (w == 0) {
			return false;
		}
		written_total += w;
	}
	return true;
#else
	return false;
#endif
}

int CSharpLspClient::_read_raw(uint8_t *p_buf, int p_max_len, int p_timeout_ms) {
#ifdef UNIX_ENABLED
	if (stdout_fd == -1) {
		return -1;
	}
	struct pollfd pfd;
	pfd.fd = stdout_fd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	int pr = ::poll(&pfd, 1, p_timeout_ms);
	if (pr < 0) {
		return errno == EINTR ? 0 : -1;
	}
	if (pr == 0) {
		return 0;
	}
	ssize_t n = read(stdout_fd, p_buf, (size_t)p_max_len);
	if (n < 0) {
		if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
			return 0;
		}
		return -1;
	}
	if (n == 0) {
		return -1; // EOF
	}
	return (int)n;
#elif defined(WINDOWS_ENABLED)
	if (!stdout_handle) {
		return -1;
	}
	uint64_t deadline = OS::get_singleton()->get_ticks_msec() + (uint64_t)MAX(0, p_timeout_ms);
	while (true) {
		DWORD avail = 0;
		if (!PeekNamedPipe((HANDLE)stdout_handle, NULL, 0, NULL, &avail, NULL)) {
			return -1;
		}
		if (avail > 0) {
			DWORD to_read = MIN(avail, (DWORD)p_max_len);
			DWORD did_read = 0;
			if (!ReadFile((HANDLE)stdout_handle, p_buf, to_read, &did_read, NULL)) {
				return -1;
			}
			return (int)did_read;
		}
		if (!_is_process_alive()) {
			return -1;
		}
		if (p_timeout_ms <= 0 || OS::get_singleton()->get_ticks_msec() >= deadline) {
			return 0;
		}
		OS::get_singleton()->delay_usec(2000);
	}
#else
	return -1;
#endif
}

bool CSharpLspClient::_send_message(const Dictionary &p_msg) {
	String body = JSON::print(p_msg);
	CharString body_utf8 = body.utf8();
	String header = vformat("Content-Length: %d\r\n\r\n", body_utf8.length());
	CharString header_ascii = header.ascii();

	if (!_write_raw((const uint8_t *)header_ascii.get_data(), header_ascii.length())) {
		return false;
	}
	if (!_write_raw((const uint8_t *)body_utf8.get_data(), body_utf8.length())) {
		return false;
	}
	return true;
}

bool CSharpLspClient::_send_request(const String &p_method, const Variant &p_params, int &r_id) {
	r_id = next_request_id++;
	Dictionary msg;
	msg["jsonrpc"] = "2.0";
	msg["id"] = r_id;
	msg["method"] = p_method;
	msg["params"] = p_params;
	return _send_message(msg);
}

bool CSharpLspClient::_send_notification(const String &p_method, const Variant &p_params) {
	Dictionary msg;
	msg["jsonrpc"] = "2.0";
	msg["method"] = p_method;
	msg["params"] = p_params;
	return _send_message(msg);
}

bool CSharpLspClient::_read_message(Dictionary &r_msg, int p_timeout_ms) {
	uint64_t deadline = OS::get_singleton()->get_ticks_msec() + (uint64_t)MAX(0, p_timeout_ms);

	while (true) {
		// Look for "\r\n\r\n" in read_buffer
		int header_end = -1;
		for (int i = 0; i <= read_buffer.size() - 4; i++) {
			if (read_buffer[i] == '\r' && read_buffer[i + 1] == '\n' && read_buffer[i + 2] == '\r' && read_buffer[i + 3] == '\n') {
				header_end = i;
				break;
			}
		}

		if (header_end != -1) {
			String header_str;
			header_str.parse_utf8((const char *)read_buffer.ptr(), header_end);
			int content_length = -1;

			Vector<String> lines = header_str.split("\r\n", false);
			for (int i = 0; i < lines.size(); i++) {
				int colon = lines[i].find(":");
				if (colon != -1) {
					String key = lines[i].substr(0, colon).strip_edges().to_lower();
					if (key == "content-length") {
						content_length = lines[i].substr(colon + 1, lines[i].length() - colon - 1).strip_edges().to_int();
					}
				}
			}

			int total_frame = header_end + 4 + content_length;
			if (content_length < 0) {
				// Malformed header, drop up to header_end + 4
				int remain = read_buffer.size() - (header_end + 4);
				for (int i = 0; i < remain; i++) {
					read_buffer.write[i] = read_buffer[header_end + 4 + i];
				}
				read_buffer.resize(remain);
				continue;
			}

			if (read_buffer.size() >= total_frame) {
				String json_str;
				json_str.parse_utf8((const char *)(read_buffer.ptr() + header_end + 4), content_length);

				int remain = read_buffer.size() - total_frame;
				for (int i = 0; i < remain; i++) {
					read_buffer.write[i] = read_buffer[total_frame + i];
				}
				read_buffer.resize(remain);

				Variant parsed;
				String err_str;
				int err_line = 0;
				if (JSON::parse(json_str, parsed, err_str, err_line) == OK && parsed.get_type() == Variant::DICTIONARY) {
					r_msg = parsed;
					return true;
				}
				continue;
			}
		}

		int64_t rem_ms = 0;
		if (p_timeout_ms > 0) {
			rem_ms = (int64_t)deadline - (int64_t)OS::get_singleton()->get_ticks_msec();
			if (rem_ms <= 0) {
				return false;
			}
		}

		uint8_t chunk[4096];
		int n = _read_raw(chunk, sizeof(chunk), (int)rem_ms);
		if (n <= 0) {
			return false;
		}

		int old_size = read_buffer.size();
		read_buffer.resize(old_size + n);
		memcpy(read_buffer.ptrw() + old_size, chunk, (size_t)n);
	}
}

void CSharpLspClient::_handle_server_request(const Dictionary &p_msg) {
	if (!p_msg.has("id") || !p_msg.has("method")) {
		return;
	}

	Variant req_id = p_msg["id"];
	String method = p_msg["method"];

	Dictionary resp;
	resp["jsonrpc"] = "2.0";
	resp["id"] = req_id;

	if (method == "workspace/configuration") {
		Array results;
		Dictionary params = p_msg.has("params") && p_msg["params"].get_type() == Variant::DICTIONARY ? (Dictionary)p_msg["params"] : Dictionary();
		Array items = params.has("items") && params["items"].get_type() == Variant::ARRAY ? (Array)params["items"] : Array();

		String sln_path = GodotSharpDirs::get_project_sln_path();
		for (int i = 0; i < items.size(); i++) {
			Dictionary item = items[i].get_type() == Variant::DICTIONARY ? (Dictionary)items[i] : Dictionary();
			String section = item.has("section") ? String(item["section"]) : String();
			if (section == "csharp" && FileAccess::exists(sln_path)) {
				Dictionary cfg;
				cfg["solution"] = sln_path;
				results.push_back(cfg);
			} else {
				results.push_back(Dictionary());
			}
		}
		resp["result"] = results;
	} else {
		// client/registerCapability, window/workDoneProgress/create, etc.
		resp["result"] = Variant();
	}

	_send_message(resp);
}

String CSharpLspClient::_normalize_path_key(const String &p_abs_path) {
	String p = p_abs_path.replace("\\", "/").simplify_path();
#ifdef WINDOWS_ENABLED
	p = p.to_lower();
#endif
	return p;
}

void CSharpLspClient::_handle_server_notification(const Dictionary &p_msg) {
	if (!p_msg.has("method")) {
		return;
	}

	String method = p_msg["method"];
	if (method == "textDocument/publishDiagnostics" && p_msg.has("params") && p_msg["params"].get_type() == Variant::DICTIONARY) {
		Dictionary params = p_msg["params"];
		if (!params.has("uri")) {
			return;
		}

		String key = _normalize_path_key(uri_to_path(String(params["uri"])));
		Vector<LspDiagnostic> diags;

		if (params.has("diagnostics") && params["diagnostics"].get_type() == Variant::ARRAY) {
			Array arr = params["diagnostics"];
			for (int i = 0; i < arr.size(); i++) {
				if (arr[i].get_type() != Variant::DICTIONARY) {
					continue;
				}
				Dictionary d = arr[i];
				LspDiagnostic diag;
				diag.severity = d.has("severity") ? (int)d["severity"] : 1;
				diag.message = d.has("message") ? String(d["message"]) : String();
				if (d.has("code")) {
					diag.code = String(d["code"]);
				}
				if (d.has("range") && d["range"].get_type() == Variant::DICTIONARY) {
					Dictionary range = d["range"];
					if (range.has("start") && range["start"].get_type() == Variant::DICTIONARY) {
						Dictionary start = range["start"];
						diag.line = start.has("line") ? (int)start["line"] : 0;
						diag.col = start.has("character") ? (int)start["character"] : 0;
					}
				}
				diags.push_back(diag);
			}
		}

		diagnostics_by_path[key] = diags;
		diagnostics_seen.insert(key);
	}
}

bool CSharpLspClient::_wait_for_response(int p_id, Variant &r_result, int p_timeout_ms) {
	uint64_t deadline = OS::get_singleton()->get_ticks_msec() + (uint64_t)MAX(1, p_timeout_ms);

	while (true) {
		int64_t rem_ms = (int64_t)deadline - (int64_t)OS::get_singleton()->get_ticks_msec();
		if (rem_ms <= 0) {
			return false;
		}

		Dictionary msg;
		if (!_read_message(msg, (int)rem_ms)) {
			return false;
		}

		if (msg.has("method") && msg.has("id")) {
			_handle_server_request(msg);
			continue;
		}

		if (msg.has("method") && !msg.has("id")) {
			_handle_server_notification(msg);
			continue;
		}

		if (msg.has("id") && !msg.has("method")) {
			if ((int)msg["id"] == p_id) {
				if (msg.has("error")) {
					return false;
				}
				r_result = msg.has("result") ? msg["result"] : Variant();
				return true;
			}
		}
	}
}

bool CSharpLspClient::_ensure_started() {
	if (!EditorSettings::get_singleton()) {
		return false;
	}

	bool enabled = EDITOR_GET("mono/editor/lsp/enabled");
	if (!enabled) {
		if (running) {
			shutdown();
		}
		return false;
	}

	String cmd = EDITOR_GET("mono/editor/lsp/command");
	String args = EDITOR_GET("mono/editor/lsp/arguments");

	if (cmd.strip_edges().empty()) {
		return false;
	}

	if (running && (cmd != active_command || args != active_arguments || !_is_process_alive())) {
		shutdown();
		init_failed = false;
	}

	if (initialized && running) {
		return true;
	}

	if (init_failed) {
		return false;
	}

	root_path = ProjectSettings::get_singleton()->globalize_path("res://");
	root_uri = path_to_uri(root_path);

	if (!_spawn_process(cmd, args, root_path)) {
		init_failed = true;
		print_verbose("C# LSP: Could not start '" + cmd + "'. Falling back to built-in GDMono completion.");
		return false;
	}

	running = true;
	active_command = cmd;
	active_arguments = args;
	next_request_id = 1;
	open_docs.clear();
	read_buffer.clear();

	Dictionary caps;
	Dictionary text_doc_caps;
	Dictionary comp_caps;
	Dictionary comp_item_caps;
	comp_item_caps["snippetSupport"] = false;
	comp_caps["completionItem"] = comp_item_caps;
	text_doc_caps["completion"] = comp_caps;
	caps["textDocument"] = text_doc_caps;

	Dictionary ws_caps;
	ws_caps["configuration"] = true;
	caps["workspace"] = ws_caps;

	Dictionary win_caps;
	win_caps["workDoneProgress"] = true;
	caps["window"] = win_caps;

	Dictionary init_params;
	init_params["processId"] = (int)OS::get_singleton()->get_process_id();
	init_params["rootPath"] = root_path;
	init_params["rootUri"] = root_uri;
	init_params["capabilities"] = caps;

	int req_id = 0;
	if (!_send_request("initialize", init_params, req_id)) {
		shutdown();
		init_failed = true;
		return false;
	}

	Variant init_res;
	if (!_wait_for_response(req_id, init_res, 5000)) {
		shutdown();
		init_failed = true;
		print_verbose("C# LSP: '" + cmd + "' timed out during initialize. Falling back to built-in GDMono completion.");
		return false;
	}

	_send_notification("initialized", Dictionary());
	initialized = true;
	return true;
}

bool CSharpLspClient::_sync_document(const String &p_res_path, const String &p_clean_code) {
	String abs_path = ProjectSettings::get_singleton()->globalize_path(p_res_path);
	String uri = path_to_uri(abs_path);

	if (!open_docs.has(uri)) {
		OpenDocument doc;
		doc.version = 1;
		doc.last_text = p_clean_code;
		open_docs[uri] = doc;

		Dictionary text_doc;
		text_doc["uri"] = uri;
		text_doc["languageId"] = "csharp";
		text_doc["version"] = 1;
		text_doc["text"] = p_clean_code;

		Dictionary params;
		params["textDocument"] = text_doc;
		_send_notification("textDocument/didOpen", params);
		return true;
	} else {
		OpenDocument &doc = open_docs[uri];
		if (doc.last_text != p_clean_code) {
			doc.version++;
			doc.last_text = p_clean_code;

			Dictionary text_doc;
			text_doc["uri"] = uri;
			text_doc["version"] = doc.version;

			Dictionary change;
			change["text"] = p_clean_code;
			Array changes;
			changes.push_back(change);

			Dictionary params;
			params["textDocument"] = text_doc;
			params["contentChanges"] = changes;
			_send_notification("textDocument/didChange", params);
			return true;
		}
	}

	return false;
}

static ScriptCodeCompletionOption::Kind _lsp_kind_to_godot(int p_kind) {
	switch (p_kind) {
		case 2: // Method
		case 3: // Function
		case 4: // Constructor
			return ScriptCodeCompletionOption::KIND_FUNCTION;
		case 5: // Field
		case 10: // Property
			return ScriptCodeCompletionOption::KIND_MEMBER;
		case 6: // Variable
		case 25: // TypeParameter
			return ScriptCodeCompletionOption::KIND_VARIABLE;
		case 7: // Class
		case 8: // Interface
		case 9: // Module
		case 13: // Enum
		case 22: // Struct
			return ScriptCodeCompletionOption::KIND_CLASS;
		case 12: // Value
		case 20: // EnumMember
		case 21: // Constant
			return ScriptCodeCompletionOption::KIND_CONSTANT;
		case 17: // File
		case 19: // Folder
			return ScriptCodeCompletionOption::KIND_FILE_PATH;
		default:
			return ScriptCodeCompletionOption::KIND_PLAIN_TEXT;
	}
}

static String _strip_lsp_snippets(const String &p_text) {
	String out;
	for (int i = 0; i < p_text.length(); i++) {
		if (p_text[i] == '$') {
			if (i + 1 < p_text.length() && p_text[i + 1] == '{') {
				int end = p_text.find("}", i + 2);
				if (end != -1) {
					int colon = p_text.find(":", i + 2);
					if (colon != -1 && colon < end) {
						out += p_text.substr(colon + 1, end - colon - 1);
					}
					i = end;
					continue;
				}
			} else if (i + 1 < p_text.length() && p_text[i + 1] >= '0' && p_text[i + 1] <= '9') {
				i++;
				continue;
			}
		}
		out += p_text[i];
	}
	return out;
}

Error CSharpLspClient::complete(const String &p_res_path, const String &p_clean_code, int p_line, int p_character, bool p_request_signature, List<ScriptCodeCompletionOption> *r_options, String &r_call_hint, int p_timeout_ms) {
	MutexLock lock(mutex);

	if (!_ensure_started()) {
		return ERR_UNAVAILABLE;
	}

	_sync_document(p_res_path, p_clean_code);

	String abs_path = ProjectSettings::get_singleton()->globalize_path(p_res_path);
	String uri = path_to_uri(abs_path);

	Dictionary text_doc;
	text_doc["uri"] = uri;

	Dictionary pos;
	pos["line"] = p_line;
	pos["character"] = p_character;

	Dictionary params;
	params["textDocument"] = text_doc;
	params["position"] = pos;

	int req_id = 0;
	if (!_send_request("textDocument/completion", params, req_id)) {
		shutdown();
		return ERR_CONNECTION_ERROR;
	}

	Variant res;
	if (!_wait_for_response(req_id, res, p_timeout_ms)) {
		return ERR_TIMEOUT;
	}

	Array items;
	if (res.get_type() == Variant::ARRAY) {
		items = res;
	} else if (res.get_type() == Variant::DICTIONARY) {
		Dictionary d = res;
		if (d.has("items") && d["items"].get_type() == Variant::ARRAY) {
			items = d["items"];
		}
	}

	for (int i = 0; i < items.size(); i++) {
		if (items[i].get_type() != Variant::DICTIONARY) {
			continue;
		}
		Dictionary item = items[i];
		String label = item.has("label") ? String(item["label"]) : String();
		if (label.empty()) {
			continue;
		}

		int kind_id = item.has("kind") ? (int)item["kind"] : 1;
		ScriptCodeCompletionOption opt(label, _lsp_kind_to_godot(kind_id));

		String insert = label;
		if (item.has("insertText") && item["insertText"].get_type() == Variant::STRING && !String(item["insertText"]).empty()) {
			insert = _strip_lsp_snippets(String(item["insertText"]));
		}
		opt.insert_text = insert;
		r_options->push_back(opt);
	}

	if (p_request_signature) {
		int sig_id = 0;
		if (_send_request("textDocument/signatureHelp", params, sig_id)) {
			Variant sig_res;
			if (_wait_for_response(sig_id, sig_res, MIN(p_timeout_ms, 500)) && sig_res.get_type() == Variant::DICTIONARY) {
				Dictionary sd = sig_res;
				Array sigs = sd.has("signatures") && sd["signatures"].get_type() == Variant::ARRAY ? (Array)sd["signatures"] : Array();
				int active_sig = sd.has("activeSignature") ? (int)sd["activeSignature"] : 0;
				int active_param = sd.has("activeParameter") ? (int)sd["activeParameter"] : 0;
				if (active_sig >= 0 && active_sig < sigs.size() && sigs[active_sig].get_type() == Variant::DICTIONARY) {
					Dictionary s_obj = sigs[active_sig];
					if (s_obj.has("label")) {
						String label = String(s_obj["label"]);
						Array params_arr = s_obj.has("parameters") && s_obj["parameters"].get_type() == Variant::ARRAY ? (Array)s_obj["parameters"] : Array();
						if (active_param >= 0 && active_param < params_arr.size() && params_arr[active_param].get_type() == Variant::DICTIONARY) {
							Dictionary p_obj = params_arr[active_param];
							if (p_obj.has("label") && p_obj["label"].get_type() == Variant::STRING) {
								String p_label = String(p_obj["label"]);
								int idx = label.find(p_label);
								if (idx != -1) {
									label = label.insert(idx + p_label.length(), String::chr(0xFFFF));
									label = label.insert(idx, String::chr(0xFFFF));
								}
							}
						}
						r_call_hint = label;
					}
				}
			}
		}
	}

	return OK;
}

Error CSharpLspClient::lookup_definition(const String &p_res_path, const String &p_clean_code, int p_line, int p_character, String &r_file_path, int &r_line, int p_timeout_ms) {
	MutexLock lock(mutex);

	if (!_ensure_started()) {
		return ERR_UNAVAILABLE;
	}

	_sync_document(p_res_path, p_clean_code);

	String abs_path = ProjectSettings::get_singleton()->globalize_path(p_res_path);
	String uri = path_to_uri(abs_path);

	Dictionary text_doc;
	text_doc["uri"] = uri;

	Dictionary pos;
	pos["line"] = p_line;
	pos["character"] = p_character;

	Dictionary params;
	params["textDocument"] = text_doc;
	params["position"] = pos;

	int req_id = 0;
	if (!_send_request("textDocument/definition", params, req_id)) {
		shutdown();
		return ERR_CONNECTION_ERROR;
	}

	Variant res;
	if (!_wait_for_response(req_id, res, p_timeout_ms)) {
		return ERR_TIMEOUT;
	}

	Dictionary loc;
	if (res.get_type() == Variant::DICTIONARY) {
		loc = res;
	} else if (res.get_type() == Variant::ARRAY) {
		Array arr = res;
		if (arr.size() > 0 && arr[0].get_type() == Variant::DICTIONARY) {
			loc = arr[0];
		}
	}

	if (loc.empty()) {
		return ERR_CANT_RESOLVE;
	}

	String target_uri;
	Dictionary range;

	if (loc.has("uri") && loc.has("range")) {
		target_uri = String(loc["uri"]);
		range = loc["range"];
	} else if (loc.has("targetUri")) {
		target_uri = String(loc["targetUri"]);
		if (loc.has("targetSelectionRange")) {
			range = loc["targetSelectionRange"];
		} else if (loc.has("targetRange")) {
			range = loc["targetRange"];
		}
	}

	if (target_uri.empty() || !range.has("start")) {
		return ERR_CANT_RESOLVE;
	}

	Dictionary start = range["start"];
	r_file_path = uri_to_path(target_uri);
	r_line = (int)start["line"] + 1;
	return OK;
}

bool CSharpLspClient::get_diagnostics(const String &p_res_path, const String &p_clean_code, Vector<LspDiagnostic> &r_diagnostics, int p_wait_ms) {
	MutexLock lock(mutex);

	if (!_ensure_started()) {
		return false;
	}

	String abs_path = ProjectSettings::get_singleton()->globalize_path(p_res_path);
	String key = _normalize_path_key(abs_path);

	bool doc_changed = _sync_document(p_res_path, p_clean_code);
	if (doc_changed) {
		diagnostics_seen.erase(key);
	}

	uint64_t deadline = OS::get_singleton()->get_ticks_msec() + (uint64_t)(doc_changed ? MAX(0, p_wait_ms) : 0);
	while (true) {
		int64_t rem = 0;
		if (doc_changed && p_wait_ms > 0) {
			rem = (int64_t)deadline - (int64_t)OS::get_singleton()->get_ticks_msec();
			if (rem < 0) {
				rem = 0;
			}
		}

		Dictionary msg;
		if (!_read_message(msg, (int)rem)) {
			break;
		}

		if (msg.has("method") && msg.has("id")) {
			_handle_server_request(msg);
		} else if (msg.has("method") && !msg.has("id")) {
			_handle_server_notification(msg);
			if (doc_changed && diagnostics_seen.has(key)) {
				break;
			}
		}
	}

	if (diagnostics_by_path.has(key)) {
		r_diagnostics = diagnostics_by_path[key];
		return true;
	}

	return false;
}

void CSharpLspClient::poll() {
	MutexLock lock(mutex);
	if (!running || !initialized) {
		return;
	}

	Dictionary msg;
	while (_read_message(msg, 0)) {
		if (msg.has("method") && msg.has("id")) {
			_handle_server_request(msg);
		} else if (msg.has("method") && !msg.has("id")) {
			_handle_server_notification(msg);
		}
	}
}

void CSharpLspClient::restart() {
	shutdown();
	MutexLock lock(mutex);
	init_failed = false;
}

void CSharpLspClient::shutdown() {
	MutexLock lock(mutex);
	if (running) {
		if (initialized) {
			int req_id = 0;
			_send_request("shutdown", Variant(), req_id);
			_send_notification("exit", Variant());
		}
		_kill_process();
	}
	running = false;
	initialized = false;
	open_docs.clear();
	diagnostics_by_path.clear();
	diagnostics_seen.clear();
}

#endif // TOOLS_ENABLED
