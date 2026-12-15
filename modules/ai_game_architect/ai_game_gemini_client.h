/**************************************************************************/
/*  ai_game_gemini_client.h                                               */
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

#pragma once

#include "ai_game_orchestrator.h"

#include "scene/main/http_request.h"
#include "scene/main/node.h"

// Owns HTTPRequest and drives the Gemini tool-calling loop against AIGameOrchestrator.
class AIGameGeminiClient : public Node {
	GDCLASS(AIGameGeminiClient, Node);

	HTTPRequest *http = nullptr;
	Ref<AIGameOrchestrator> orchestrator;
	bool busy = false;
	int http_timeout_sec = 120;

	void _on_request_completed(int p_result, int p_response_code, const PackedStringArray &p_headers, const PackedByteArray &p_body);
	Error _dispatch_pending_request();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void set_orchestrator(const Ref<AIGameOrchestrator> &p_orchestrator);
	Ref<AIGameOrchestrator> get_orchestrator() const { return orchestrator; }

	bool is_busy() const { return busy; }
	Error start_user_message(const String &p_message);
	Error start_user_message_with_hud_reference(const String &p_message, const String &p_image_path = String());
	Error start_github_import_rebuild(const String &p_url, const String &p_branch = String());
	void cancel();

	AIGameGeminiClient();
};
