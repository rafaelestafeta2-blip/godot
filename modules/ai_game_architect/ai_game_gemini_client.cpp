/**************************************************************************/
/*  ai_game_gemini_client.cpp                                             */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "ai_game_gemini_client.h"

#include "core/io/json.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"

AIGameGeminiClient::AIGameGeminiClient() {
}

void AIGameGeminiClient::set_orchestrator(const Ref<AIGameOrchestrator> &p_orchestrator) {
	orchestrator = p_orchestrator;
}

void AIGameGeminiClient::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!http) {
				http = memnew(HTTPRequest);
				add_child(http);
				// Threads are fine on desktop; on Android editor keep the main-loop poll path
				// to avoid rare JNI/thread teardown races while docking the editor.
#ifdef ANDROID_ENABLED
				http->set_use_threads(false);
				http->set_timeout(MAX(http_timeout_sec, 180));
#else
				http->set_use_threads(true);
				http->set_timeout(http_timeout_sec);
#endif
				http->connect("request_completed", callable_mp(this, &AIGameGeminiClient::_on_request_completed));
			}
		} break;
	}
}

Error AIGameGeminiClient::_dispatch_pending_request() {
	ERR_FAIL_COND_V(orchestrator.is_null(), ERR_UNCONFIGURED);
	ERR_FAIL_NULL_V(http, ERR_UNCONFIGURED);

	Dictionary req = orchestrator->build_http_request();
	if (!(bool)req.get("ok", false)) {
		busy = false;
		emit_signal(SNAME("loop_failed"), String(req.get("error", "build_http_request_failed")));
		return ERR_INVALID_PARAMETER;
	}

	const String url = req.get("url", String());
	const String body = req.get("body", String());
	PackedStringArray headers;
	headers.push_back("Content-Type: application/json");
	headers.push_back("Accept: application/json");

	Error err = http->request(url, headers, HTTPClient::METHOD_POST, body);
	if (err != OK) {
		busy = false;
		orchestrator->mark_http_error(vformat("HTTPRequest::request failed (%d)", err));
		emit_signal(SNAME("loop_failed"), String(orchestrator->get_last_error()));
	}
	return err;
}

Error AIGameGeminiClient::start_user_message(const String &p_message) {
	ERR_FAIL_COND_V(orchestrator.is_null(), ERR_UNCONFIGURED);
	if (busy) {
		return ERR_BUSY;
	}

	Dictionary started = orchestrator->start_chat(p_message);
	if (!(bool)started.get("ok", false)) {
		emit_signal(SNAME("loop_failed"), String(started.get("error", "start_chat_failed")));
		return ERR_INVALID_PARAMETER;
	}

	busy = true;
	emit_signal(SNAME("loop_started"), started);
	return _dispatch_pending_request();
}

Error AIGameGeminiClient::start_user_message_with_hud_reference(const String &p_message, const String &p_image_path) {
	ERR_FAIL_COND_V(orchestrator.is_null(), ERR_UNCONFIGURED);
	if (busy) {
		return ERR_BUSY;
	}

	Dictionary started = orchestrator->start_chat_with_hud_reference(p_message, p_image_path);
	if (!(bool)started.get("ok", false)) {
		emit_signal(SNAME("loop_failed"), String(started.get("error", "start_chat_with_hud_reference_failed")));
		return ERR_INVALID_PARAMETER;
	}

	busy = true;
	emit_signal(SNAME("loop_started"), started);
	return _dispatch_pending_request();
}

Error AIGameGeminiClient::start_github_import_rebuild(const String &p_url, const String &p_branch) {
	ERR_FAIL_COND_V(orchestrator.is_null(), ERR_UNCONFIGURED);
	if (busy) {
		return ERR_BUSY;
	}

	Dictionary started = orchestrator->start_chat_from_github_import(p_url, p_branch);
	if (!(bool)started.get("ok", false)) {
		emit_signal(SNAME("loop_failed"), String(started.get("error", "github_import_failed")));
		return ERR_INVALID_PARAMETER;
	}

	busy = true;
	emit_signal(SNAME("loop_started"), started);
	return _dispatch_pending_request();
}

void AIGameGeminiClient::cancel() {
	if (http) {
		http->cancel_request();
	}
	busy = false;
	if (orchestrator.is_valid()) {
		orchestrator->stop_run();
	}
	emit_signal(SNAME("loop_cancelled"));
}

void AIGameGeminiClient::_on_request_completed(int p_result, int p_response_code, const PackedStringArray &, const PackedByteArray &p_body) {
	if (orchestrator.is_null()) {
		busy = false;
		return;
	}

	const String body_text = String::utf8((const char *)p_body.ptr(), p_body.size());

	if (p_result != HTTPRequest::RESULT_SUCCESS) {
		busy = false;
		orchestrator->mark_http_error(vformat("HTTP transport error result=%d code=%d body=%s", p_result, p_response_code, body_text.left(400)));
		emit_signal(SNAME("loop_failed"), orchestrator->get_last_error());
		return;
	}
	if (p_response_code < 200 || p_response_code >= 300) {
		busy = false;
		orchestrator->mark_http_error(vformat("Gemini HTTP %d: %s", p_response_code, body_text.left(600)));
		emit_signal(SNAME("loop_failed"), orchestrator->get_last_error());
		return;
	}

	Dictionary turn = orchestrator->handle_gemini_response(body_text);
	emit_signal(SNAME("turn_processed"), turn);

	if (!(bool)turn.get("ok", false)) {
		busy = false;
		emit_signal(SNAME("loop_failed"), String(turn.get("error", "turn_failed")));
		return;
	}

	if ((bool)turn.get("done", false)) {
		busy = false;
		emit_signal(SNAME("loop_finished"), turn);
		return;
	}

	if ((bool)turn.get("needs_another_request", false)) {
		Error err = _dispatch_pending_request();
		if (err != OK) {
			busy = false;
		}
		return;
	}

	busy = false;
	emit_signal(SNAME("loop_finished"), turn);
}

void AIGameGeminiClient::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_orchestrator", "orchestrator"), &AIGameGeminiClient::set_orchestrator);
	ClassDB::bind_method(D_METHOD("get_orchestrator"), &AIGameGeminiClient::get_orchestrator);
	ClassDB::bind_method(D_METHOD("is_busy"), &AIGameGeminiClient::is_busy);
	ClassDB::bind_method(D_METHOD("start_user_message", "message"), &AIGameGeminiClient::start_user_message);
	ClassDB::bind_method(D_METHOD("start_user_message_with_hud_reference", "message", "image_path"), &AIGameGeminiClient::start_user_message_with_hud_reference, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("start_github_import_rebuild", "url", "branch"), &AIGameGeminiClient::start_github_import_rebuild, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("cancel"), &AIGameGeminiClient::cancel);

	ADD_SIGNAL(MethodInfo("loop_started", PropertyInfo(Variant::DICTIONARY, "info")));
	ADD_SIGNAL(MethodInfo("turn_processed", PropertyInfo(Variant::DICTIONARY, "turn")));
	ADD_SIGNAL(MethodInfo("loop_finished", PropertyInfo(Variant::DICTIONARY, "result")));
	ADD_SIGNAL(MethodInfo("loop_failed", PropertyInfo(Variant::STRING, "error")));
	ADD_SIGNAL(MethodInfo("loop_cancelled"));
}
