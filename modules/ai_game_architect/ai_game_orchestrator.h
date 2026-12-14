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

// Phase 1: planning + tool-loop skeleton. Gemini HTTP function-calling lands in Phase 2.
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

private:
	Ref<AIGameArchitectTools> tools;
	String api_key;
	String model_name = "gemini-2.0-flash";
	String brief;
	Phase phase = Phase::ARCHITECTURE;
	Array run_log;
	bool running = false;

protected:
	static void _bind_methods();

public:
	void set_api_key(const String &p_key);
	String get_api_key() const;
	void set_model_name(const String &p_model);
	String get_model_name() const;

	void set_tools(const Ref<AIGameArchitectTools> &p_tools);
	Ref<AIGameArchitectTools> get_tools() const;

	Dictionary get_phase_plan() const;
	Dictionary get_system_prompt_bundle() const;
	Dictionary build_gemini_tools_payload() const;

	Dictionary start_run(const String &p_game_brief);
	Dictionary step_once(); // Executes one deterministic phase scaffold (no network in Phase 1).
	Dictionary get_status() const;
	void stop_run();

	static String phase_to_string(Phase p_phase);
};
