// SPDX-License-Identifier: MPL-2.0

#ifndef CSHARP_LSP_CLIENT_H
#define CSHARP_LSP_CLIENT_H

#ifdef TOOLS_ENABLED

#include "core/map.h"
#include "core/os/mutex.h"
#include "core/script_language.h"
#include "core/set.h"
#include "core/ustring.h"
#include "core/vector.h"

class CSharpLspClient {
public:
	struct LspDiagnostic {
		int line = 0;
		int col = 0;
		int severity = 1; // 1 = Error, 2 = Warning, 3 = Info, 4 = Hint
		String code;
		String message;
	};

private:
	struct OpenDocument {
		int version = 0;
		String last_text;
	};

	Mutex mutex;
	bool running = false;
	bool initialized = false;
	bool init_failed = false;

	String active_command;
	String active_arguments;
	String root_path;
	String root_uri;

	int next_request_id = 1;
	Map<String, OpenDocument> open_docs;
	Map<String, Vector<LspDiagnostic>> diagnostics_by_path;
	Set<String> diagnostics_seen;

	Vector<uint8_t> read_buffer;

#ifdef UNIX_ENABLED
	int stdin_fd = -1;
	int stdout_fd = -1;
	int child_pid = -1;
#elif defined(WINDOWS_ENABLED)
	void *stdin_handle = nullptr;
	void *stdout_handle = nullptr;
	void *process_handle = nullptr;
	void *thread_handle = nullptr;
#endif

	bool _spawn_process(const String &p_command, const String &p_arguments, const String &p_working_dir);
	void _kill_process();
	bool _is_process_alive();

	bool _write_raw(const uint8_t *p_data, int p_len);
	int _read_raw(uint8_t *p_buf, int p_max_len, int p_timeout_ms);

	bool _send_message(const Dictionary &p_msg);
	bool _send_request(const String &p_method, const Variant &p_params, int &r_id);
	bool _send_notification(const String &p_method, const Variant &p_params);
	bool _read_message(Dictionary &r_msg, int p_timeout_ms);
	void _handle_server_request(const Dictionary &p_msg);
	void _handle_server_notification(const Dictionary &p_msg);
	bool _wait_for_response(int p_id, Variant &r_result, int p_timeout_ms);

	static String _normalize_path_key(const String &p_abs_path);
	bool _ensure_started();
	bool _sync_document(const String &p_res_path, const String &p_clean_code);

public:
	static String path_to_uri(const String &p_abs_path);
	static String uri_to_path(const String &p_uri);

	Error complete(const String &p_res_path, const String &p_clean_code, int p_line, int p_character, bool p_request_signature, List<ScriptCodeCompletionOption> *r_options, String &r_call_hint, int p_timeout_ms);
	Error lookup_definition(const String &p_res_path, const String &p_clean_code, int p_line, int p_character, String &r_file_path, int &r_line, int p_timeout_ms);
	bool get_diagnostics(const String &p_res_path, const String &p_clean_code, Vector<LspDiagnostic> &r_diagnostics, int p_wait_ms);
	void poll();
	void restart();

	void shutdown();

	static CSharpLspClient *get_singleton();
	static void destroy_singleton();

	CSharpLspClient() {}
	~CSharpLspClient();
};

#endif // TOOLS_ENABLED

#endif // CSHARP_LSP_CLIENT_H
