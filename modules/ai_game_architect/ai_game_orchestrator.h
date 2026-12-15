/**************************************************************************/
/*  ai_game_orchestrator.h                                                */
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

#include "ai_game_architect_tools.h"

#include "core/object/ref_counted.h"

// Plans phases and runs a Gemini function-calling conversation against AIGameArchitectTools.
class AIGameOrchestrator : public RefCounted {
	GDCLASS(AIGameOrchestrator, RefCounted);

public:
	enum class Phase {
		ARCHITECTURE = 0,
		SCENE_WORLD = 1,
		MECHANICS = 2,
		HUD_PREMIUM = 3,
		TEST_FIX = 4,
		DONE = 5,
	};

	enum class AgentState {
		IDLE = 0,
		PLANNING = 1,
		READING_SCENE = 2,
		WRITING_SCRIPT = 3,
		BUILDING_HUD = 4,
		FIXING_ERRORS = 5,
		WAITING_MODEL = 6,
		COMPLETED = 7,
		ERROR = 8,
	};

private:
	Ref<AIGameArchitectTools> tools;
	String api_key;
	String model_name = "gemini-2.0-flash";
	String brief;
	Phase phase = Phase::ARCHITECTURE;
	AgentState agent_state = AgentState::IDLE;
	Array run_log;
	Array chat_history; // UI-facing {role, text, kind}
	Array gemini_contents; // Gemini API contents[]
	Array phase_checklist; // short plan shown before execution
	bool running = false;
	int turn_count = 0;
	int max_turns = 24;
	int validation_retries = 0;
	int max_validation_retries = 3;
	bool last_autocorrect_clean = false;
	String last_error;
	String last_assistant_text;
	String status_detail;

	bool _is_mutating_tool(const String &p_name) const;
	Dictionary _run_post_tool_autocorrect(const String &p_tool_name);

	String _build_system_instruction() const;
	Array _build_function_declarations() const;
	Dictionary _extract_candidate(const Dictionary &p_response) const;
	Array _extract_function_calls(const Dictionary &p_candidate_content) const;
	String _extract_text(const Dictionary &p_candidate_content) const;
	void _append_chat(const String &p_role, const String &p_text, const String &p_kind = "message");
	void _set_agent_state(AgentState p_state, const String &p_detail = String());
	void _advance_phase_from_tool(const String &p_tool_name);
	void _build_phase_checklist();
	Dictionary _truncate_tool_result(const Dictionary &p_result, int p_max_chars = 12000) const;

protected:
	static void _bind_methods();

public:
	void set_api_key(const String &p_key);
	String get_api_key() const;
	void set_model_name(const String &p_model);
	String get_model_name() const;
	void set_max_turns(int p_max);
	int get_max_turns() const;

	void set_tools(const Ref<AIGameArchitectTools> &p_tools);
	Ref<AIGameArchitectTools> get_tools() const;

	Dictionary get_phase_plan() const;
	Dictionary get_system_prompt_bundle() const;
	Dictionary build_gemini_tools_payload() const;

	// Phase 1 compatibility + Phase 2 chat loop.
	Dictionary start_run(const String &p_game_brief);
	Dictionary step_once();
	Dictionary start_chat(const String &p_user_message);
	Dictionary start_chat_with_hud_reference(const String &p_user_message, const String &p_image_path = String());
	Dictionary start_chat_from_github_import(const String &p_url, const String &p_branch = String());
	Dictionary build_http_request() const;
	Dictionary handle_gemini_response(const String &p_json_body);
	void mark_http_error(const String &p_error);

	Dictionary get_status() const;
	Array get_chat_history() const;
	Array get_phase_checklist() const;
	String get_agent_state_label() const;
	String get_status_detail() const;
	String get_last_error() const;
	String get_last_assistant_text() const;
	void stop_run();

	static String phase_to_string(Phase p_phase);
	static String agent_state_to_string(AgentState p_state);
	static String agent_state_to_display(AgentState p_state);
};
