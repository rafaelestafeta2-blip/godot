/**************************************************************************/
/*  ai_game_orchestrator.cpp                                              */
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

#include "ai_game_orchestrator.h"

#include "ai_game_theme_factory.h"

#include "core/io/json.h"
#include "core/object/class_db.h"

String AIGameOrchestrator::phase_to_string(Phase p_phase) {
	switch (p_phase) {
		case Phase::ARCHITECTURE:
			return "architecture";
		case Phase::SCENE_WORLD:
			return "scene_world";
		case Phase::MECHANICS:
			return "mechanics";
		case Phase::HUD_PREMIUM:
			return "hud_premium";
		case Phase::TEST_FIX:
			return "test_fix";
		case Phase::DONE:
			return "done";
	}
	return "unknown";
}

String AIGameOrchestrator::agent_state_to_string(AgentState p_state) {
	switch (p_state) {
		case AgentState::IDLE:
			return "idle";
		case AgentState::PLANNING:
			return "planning";
		case AgentState::READING_SCENE:
			return "reading_scene";
		case AgentState::WRITING_SCRIPT:
			return "writing_script";
		case AgentState::BUILDING_HUD:
			return "building_hud";
		case AgentState::FIXING_ERRORS:
			return "fixing_errors";
		case AgentState::WAITING_MODEL:
			return "waiting_model";
		case AgentState::COMPLETED:
			return "completed";
		case AgentState::ERROR:
			return "error";
	}
	return "unknown";
}

String AIGameOrchestrator::agent_state_to_display(AgentState p_state) {
	switch (p_state) {
		case AgentState::IDLE:
			return "Idle";
		case AgentState::PLANNING:
			return "Planning phases";
		case AgentState::READING_SCENE:
			return "Reading project / scene";
		case AgentState::WRITING_SCRIPT:
			return "Writing GDScript";
		case AgentState::BUILDING_HUD:
			return "Building premium HUD";
		case AgentState::FIXING_ERRORS:
			return "Validating / fixing errors";
		case AgentState::WAITING_MODEL:
			return "Waiting for Gemini";
		case AgentState::COMPLETED:
			return "Completed";
		case AgentState::ERROR:
			return "Error";
	}
	return "Unknown";
}

void AIGameOrchestrator::_append_chat(const String &p_role, const String &p_text, const String &p_kind) {
	Dictionary msg;
	msg["role"] = p_role;
	msg["text"] = p_text;
	msg["kind"] = p_kind;
	msg["phase"] = phase_to_string(phase);
	msg["state"] = agent_state_to_string(agent_state);
	chat_history.push_back(msg);
	emit_signal(SNAME("chat_message"), msg);
}

void AIGameOrchestrator::_set_agent_state(AgentState p_state, const String &p_detail) {
	agent_state = p_state;
	status_detail = p_detail;
	emit_signal(SNAME("agent_state_changed"), agent_state_to_string(p_state), agent_state_to_display(p_state), p_detail);
}

void AIGameOrchestrator::_build_phase_checklist() {
	phase_checklist.clear();
	auto push = [&](const String &id, const String &title, const String &goal) {
		Dictionary d;
		d["id"] = id;
		d["title"] = title;
		d["goal"] = goal;
		d["done"] = false;
		phase_checklist.push_back(d);
	};
	push("architecture", "1. Architecture", "Scan assets + inspect project/scene.");
	push("scene_world", "2. Scene / World", "Reuse assets; create/update world hierarchy.");
	push("mechanics", "3. Mechanics / Physics", "Write typed GDScript and attach it.");
	push("hud_premium", "4. HUD Premium", "Apply genre HUD templates with design system.");
	push("test_fix", "5. Validation", "Autocorrect cycle: errors + scene/HUD + preview.");
}

void AIGameOrchestrator::_advance_phase_from_tool(const String &p_tool_name) {
	auto mark_done = [&](const String &id) {
		for (int i = 0; i < phase_checklist.size(); i++) {
			Dictionary d = phase_checklist[i];
			if (String(d.get("id", "")) == id) {
				d["done"] = true;
				phase_checklist[i] = d;
			}
		}
	};

	if (p_tool_name == "inspect_project_files" || p_tool_name == "inspect_scene_tree" || p_tool_name == "ensure_design_system") {
		phase = Phase::ARCHITECTURE;
		_set_agent_state(AgentState::READING_SCENE, p_tool_name);
		mark_done("architecture");
	} else if (p_tool_name == "get_engine_systems_map" || p_tool_name == "search_engine_api" || p_tool_name == "describe_engine_class" || p_tool_name == "list_classes_inheriting" || p_tool_name == "suggest_nodes_for_gameplay" || p_tool_name == "import_github_project" || p_tool_name == "get_last_github_import" || p_tool_name == "analyze_local_project_dir") {
		phase = Phase::ARCHITECTURE;
		_set_agent_state(AgentState::READING_SCENE, p_tool_name);
		mark_done("architecture");
	} else if (p_tool_name == "scaffold_mobile_game" || p_tool_name == "list_game_templates" || p_tool_name == "run_quality_gate" || p_tool_name == "configure_android_export") {
		phase = Phase::SCENE_WORLD;
		_set_agent_state(AgentState::BUILDING_HUD, p_tool_name);
		mark_done("architecture");
		mark_done("scene_world");
		mark_done("mechanics");
		mark_done("hud_premium");
	} else if (p_tool_name == "create_or_update_scene") {
		if (phase == Phase::ARCHITECTURE || phase == Phase::SCENE_WORLD) {
			phase = Phase::SCENE_WORLD;
			mark_done("scene_world");
		}
		if (phase == Phase::HUD_PREMIUM || p_tool_name == "create_or_update_scene") {
			// Heuristic: HUD tools also use create_or_update_scene.
		}
		_set_agent_state(AgentState::READING_SCENE, p_tool_name);
	} else if (p_tool_name == "write_gdscript" || p_tool_name == "attach_script") {
		phase = Phase::MECHANICS;
		_set_agent_state(AgentState::WRITING_SCRIPT, p_tool_name);
		mark_done("mechanics");
	} else if (p_tool_name == "validate_hud" || p_tool_name == "apply_hud_template" || p_tool_name == "list_hud_templates" || p_tool_name == "ingest_hud_reference" || p_tool_name == "get_hud_reference" || p_tool_name == "apply_hud_from_layout_spec" || p_tool_name == "get_hud_layout_spec_help" || p_tool_name == "clear_hud_reference" || p_tool_name == "extract_hud_skin_from_reference" || p_tool_name == "crop_hud_icons_from_reference" || p_tool_name == "compare_hud_to_reference" || p_tool_name == "get_hud_clone_status") {
		phase = Phase::HUD_PREMIUM;
		_set_agent_state(AgentState::BUILDING_HUD, p_tool_name);
		mark_done("hud_premium");
	} else if (p_tool_name == "read_runtime_errors" || p_tool_name == "capture_viewport_preview" || p_tool_name == "run_autocorrect_cycle") {
		phase = Phase::TEST_FIX;
		_set_agent_state(AgentState::FIXING_ERRORS, p_tool_name);
		mark_done("test_fix");
	} else if (p_tool_name == "refresh_asset_library" || p_tool_name == "list_reusable_assets" || p_tool_name == "suggest_assets_for_task") {
		phase = Phase::ARCHITECTURE;
		_set_agent_state(AgentState::READING_SCENE, p_tool_name);
		mark_done("architecture");
	}

	// If create_or_update_scene happens after mechanics, treat as HUD.
	if (p_tool_name == "create_or_update_scene" && (phase == Phase::MECHANICS || phase == Phase::HUD_PREMIUM)) {
		phase = Phase::HUD_PREMIUM;
		_set_agent_state(AgentState::BUILDING_HUD, p_tool_name);
		mark_done("hud_premium");
	}

	emit_signal(SNAME("phase_changed"), phase_to_string(phase), phase_checklist);
}

Dictionary AIGameOrchestrator::_truncate_tool_result(const Dictionary &p_result, int p_max_chars) const {
	String json = JSON::stringify(p_result);
	if (json.length() <= p_max_chars) {
		return p_result;
	}
	Dictionary clipped;
	clipped["ok"] = p_result.get("ok", true);
	clipped["truncated"] = true;
	clipped["original_chars"] = json.length();
	clipped["preview"] = json.left(p_max_chars);
	return clipped;
}

void AIGameOrchestrator::set_api_key(const String &p_key) {
	api_key = p_key.strip_edges();
}

String AIGameOrchestrator::get_api_key() const {
	return api_key;
}

void AIGameOrchestrator::set_model_name(const String &p_model) {
	model_name = p_model.is_empty() ? String("gemini-2.0-flash") : p_model.strip_edges();
}

String AIGameOrchestrator::get_model_name() const {
	return model_name;
}

void AIGameOrchestrator::set_max_turns(int p_max) {
	max_turns = CLAMP(p_max, 4, 64);
}

int AIGameOrchestrator::get_max_turns() const {
	return max_turns;
}

void AIGameOrchestrator::set_tools(const Ref<AIGameArchitectTools> &p_tools) {
	tools = p_tools;
}

Ref<AIGameArchitectTools> AIGameOrchestrator::get_tools() const {
	return tools;
}

Dictionary AIGameOrchestrator::get_phase_plan() const {
	Dictionary plan;
	plan["phases"] = phase_checklist;
	plan["current"] = phase_to_string(phase);
	return plan;
}

String AIGameOrchestrator::_build_system_instruction() const {
	return String(
			"You are an autonomous Godot 4.x native game architect focused on ANDROID PHONES.\n"
			"Build REAL native Godot games (not web/HTML5 toys). Prefer TOOL CALLS over prose.\n"
			"ENGINE KNOWLEDGE RULE (mandatory):\n"
			"- You do NOT invent node/class/method names from memory.\n"
			"- Before using an unfamiliar API, call get_engine_systems_map and/or search_engine_api / describe_engine_class / list_classes_inheriting / suggest_nodes_for_gameplay.\n"
			"- These tools read the LIVE ClassDB + official EditorHelp docs — that is how you understand the whole engine.\n"
			"ANTI-BUG RULES:\n"
			"- After writing scripts/scenes, run_quality_gate and run_autocorrect_cycle; fix failures before finishing.\n"
			"- Quality gate must reach grade AAAA_STUDIO_PASS before claiming done.\n"
			"- HUDs: TopChrome+BottomChrome HUDChrome panels, AccentButton/GhostButton, GlassPanel overlays, Tween fade-in, no absolute Control positions.\n"
			"- Prefer scaffold_mobile_game for starters; refine with describe_engine_class-backed edits.\n"
			"- Game APK export is Godot built-in (Project > Export > Android). Do not reinvent exporters.\n"
			"GITHUB / GOOGLE AI STUDIO IMPORT:\n"
			"- If the user pastes a GitHub URL (AI Studio export or web game), call import_github_project first.\n"
			"- Web/AI Studio projects must be REBUILT as native Godot (scenes + GDScript). Never wrap HTML in a WebView.\n"
			"- Reuse imported assets under res://ai_game_architect/imports/. Look up engine APIs before porting mechanics.\n"
			"- If kind=godot, adapt the existing Godot project instead of starting from scratch.\n"
			"HUD CLONE (when a screenshot/mockup image is attached):\n"
			"- Run extract_hud_skin_from_reference FIRST (palette/radii/spacing → reference theme).\n"
			"- Call get_hud_layout_spec_help and build mode=\"measured\" layout_spec with rect:{x,y,w,h} in 0..1 for EVERY visible control (tight boxes).\n"
			"- Copy button/label texts EXACTLY from the image. Optional crop_hud_icons_from_reference for icon chips.\n"
			"- apply_hud_from_layout_spec → open scene → compare_hud_to_reference until similarity >= 0.82 (aim 0.92 NEAR_CLONE).\n"
			"- If compare fails, use the diff heatmap + reference+preview images to adjust rects/colors and re-apply. Iterate.\n"
			"- Controls cannot become a photographic bitmap; measured anchors + skin + icons + diff loop is the clone path.\n"
			"Primary workflow for new games:\n"
			"1) get_engine_systems_map + suggest_nodes_for_gameplay for the brief; refresh_asset_library / inspect_project_files\n"
			"2) scaffold_mobile_game(genre, game_title) for a complete playable starter when it fits\n"
			"3) run_quality_gate + configure_android_export\n"
			"4) Iterate with describe_engine_class-backed write_gdscript / create_or_update_scene\n"
			"5) run_autocorrect_cycle until clean, then summarize\n"
			"Genres: action_mobile, rpg_adventure, racing.\n"
			"Rules: typed GDScript 2.0; never absolute Control positions for HUD; SafeArea + base_game_theme; touch >= 48px.\n"
			"Do not claim completion while autocorrect reports unclean errors.\n"
			"When finished, reply with a short summary and no further function calls.\n\n") +
			AIGameThemeFactory::get_hud_ui_rules_text() +
			"\nCurrent phase hint: " + phase_to_string(phase) + "\n";
}

bool AIGameOrchestrator::_is_mutating_tool(const String &p_name) const {
	return p_name == "create_or_update_scene" ||
			p_name == "write_gdscript" ||
			p_name == "attach_script" ||
			p_name == "apply_hud_template" ||
			p_name == "apply_hud_from_layout_spec" ||
			p_name == "scaffold_mobile_game";
}

Dictionary AIGameOrchestrator::_run_post_tool_autocorrect(const String &p_tool_name) {
	Dictionary report;
	if (!tools.is_valid() || !_is_mutating_tool(p_tool_name)) {
		report["skipped"] = true;
		return report;
	}
	_set_agent_state(AgentState::FIXING_ERRORS, "Autocorrect after " + p_tool_name);
	report = tools->run_autocorrect_cycle(2);
	last_autocorrect_clean = report.get("clean", false);
	_append_chat("assistant",
			String(last_autocorrect_clean ? "Autocorrect clean after " : "Autocorrect found issues after ") + p_tool_name,
			"status");
	return report;
}

Array AIGameOrchestrator::_build_function_declarations() const {
	Array function_declarations;
	if (tools.is_null()) {
		return function_declarations;
	}
	Dictionary schemas = tools->get_tool_schemas();
	Array names = schemas.keys();
	names.sort();
	for (int i = 0; i < names.size(); i++) {
		Dictionary schema = schemas[names[i]];
		Dictionary decl;
		decl["name"] = schema.get("name", names[i]);
		decl["description"] = schema.get("description", "");
		decl["parameters"] = schema.get("parameters", Dictionary());
		function_declarations.push_back(decl);
	}
	return function_declarations;
}

Dictionary AIGameOrchestrator::get_system_prompt_bundle() const {
	Dictionary d;
	d["role"] = "You are an autonomous Godot 4 game architect. Prefer tool calls over prose.";
	d["hud_rules"] = AIGameThemeFactory::get_hud_ui_rules_text();
	d["design_tokens"] = AIGameThemeFactory::get_design_tokens();
	d["gdscript_rules"] = "Use GDScript 2.0 with static typing. Prefer @export and signals.";
	d["phase"] = phase_to_string(phase);
	d["brief"] = brief;
	d["system_instruction"] = _build_system_instruction();
	return d;
}

Dictionary AIGameOrchestrator::build_gemini_tools_payload() const {
	Dictionary out;
	Dictionary tool;
	tool["function_declarations"] = _build_function_declarations();
	Array tools_arr;
	tools_arr.push_back(tool);
	out["tools"] = tools_arr;
	out["model"] = model_name;
	out["api_configured"] = !api_key.is_empty();
	out["endpoint"] = String("https://generativelanguage.googleapis.com/v1beta/models/") + model_name + ":generateContent";
	return out;
}

Dictionary AIGameOrchestrator::start_run(const String &p_game_brief) {
	// Compatibility entry: begins a Gemini chat run.
	return start_chat(p_game_brief);
}

Dictionary AIGameOrchestrator::start_chat_with_hud_reference(const String &p_user_message, const String &p_image_path) {
	if (tools.is_null()) {
		tools.instantiate();
	}
	if (!p_image_path.strip_edges().is_empty()) {
		Dictionary ingested = tools->ingest_hud_reference(p_image_path);
		if (!(bool)ingested.get("ok", false)) {
			Dictionary out;
			out["ok"] = false;
			out["error"] = ingested.get("error", "ingest_hud_reference_failed");
			out["ingest"] = ingested;
			last_error = String(out["error"]);
			_set_agent_state(AgentState::ERROR, last_error);
			return out;
		}
	}
	return start_chat(p_user_message);
}

Dictionary AIGameOrchestrator::start_chat_from_github_import(const String &p_url, const String &p_branch) {
	if (tools.is_null()) {
		tools.instantiate();
	}
	Dictionary imported = tools->import_github_project(p_url, p_branch);
	if (!(bool)imported.get("ok", false)) {
		Dictionary out;
		out["ok"] = false;
		out["error"] = imported.get("error", "import_github_project_failed");
		out["import"] = imported;
		last_error = String(out["error"]);
		_set_agent_state(AgentState::ERROR, last_error);
		return out;
	}
	String prompt = tools->get_github_rebuild_prompt();
	if (prompt.is_empty()) {
		prompt = "Rebuild the imported GitHub/AI Studio project as a native Godot mobile game. Call get_last_github_import and proceed.";
	}
	Dictionary started = start_chat(prompt);
	started["github_import"] = imported;
	return started;
}

Dictionary AIGameOrchestrator::start_chat(const String &p_user_message) {
	Dictionary out;
	if (api_key.is_empty()) {
		out["ok"] = false;
		out["error"] = "missing_api_key";
		last_error = "Gemini API key is empty. Set it in the AI Game Architect panel.";
		_set_agent_state(AgentState::ERROR, last_error);
		return out;
	}
	if (p_user_message.strip_edges().is_empty()) {
		out["ok"] = false;
		out["error"] = "empty_message";
		return out;
	}
	if (tools.is_null()) {
		tools.instantiate();
	}

	brief = p_user_message.strip_edges();
	phase = Phase::ARCHITECTURE;
	turn_count = 0;
	validation_retries = 0;
	last_autocorrect_clean = false;
	running = true;
	last_error.clear();
	last_assistant_text.clear();
	run_log.clear();
	gemini_contents.clear();
	_build_phase_checklist();
	_set_agent_state(AgentState::PLANNING, "Building phase checklist");

	Dictionary boot = tools->ensure_design_system();
	Dictionary assets = tools->refresh_asset_library();
	Dictionary boot_entry;
	boot_entry["action"] = "ensure_design_system";
	boot_entry["result"] = boot;
	boot_entry["asset_library"] = assets;
	run_log.push_back(boot_entry);

	const bool has_ref = tools->has_hud_reference();
	Dictionary ref_meta = tools->get_hud_reference();

	String plan_text = "Plan:\n";
	for (int i = 0; i < phase_checklist.size(); i++) {
		Dictionary d = phase_checklist[i];
		plan_text += "- " + String(d.get("title", "")) + ": " + String(d.get("goal", "")) + "\n";
	}
	if (has_ref) {
		plan_text += "- HUD reference attached: match zones/labels/buttons via apply_hud_from_layout_spec\n";
	}
	_append_chat("assistant", plan_text, "plan");
	_append_chat("user", has_ref ? (brief + "\n[HUD reference image attached]") : brief, "message");
	emit_signal(SNAME("phase_changed"), phase_to_string(phase), phase_checklist);

	Array user_parts;
	if (has_ref) {
		Dictionary full = tools->get_hud_reference_for_gemini();
		Dictionary inline_data;
		inline_data["mime_type"] = full.get("mime", String("image/jpeg"));
		inline_data["data"] = full.get("base64", String());
		Dictionary image_part;
		image_part["inline_data"] = inline_data;
		user_parts.push_back(image_part);
	}

	Dictionary user_part;
	String prompt = String("User game request (ANDROID PHONE / native Godot):\n") + brief;
	if (has_ref) {
		prompt += String(
				"\n\nA HUD REFERENCE IMAGE is attached above. CLONE IT as closely as Godot Controls allow.\n"
				"Mandatory pipeline:\n"
				"1) extract_hud_skin_from_reference\n"
				"2) get_hud_layout_spec_help → measured layout_spec with rects for every control + exact texts\n"
				"3) optional crop_hud_icons_from_reference\n"
				"4) apply_hud_from_layout_spec(theme_path=reference theme)\n"
				"5) compare_hud_to_reference until passed (similarity>=0.82; target 0.92)\n"
				"Iterate with measured rect deltas using the diff heatmap. Do not stop at a loose template.");
		prompt += vformat("\nReference path=%s size=%dx%d", String(ref_meta.get("path", "")), (int)ref_meta.get("width", 0), (int)ref_meta.get("height", 0));
	} else {
		prompt += "\n\nPrefer scaffold_mobile_game for a complete playable starter, then refine. Reuse assets when useful. Always finish with a clean run_autocorrect_cycle.";
	}
	user_part["text"] = prompt;
	user_parts.push_back(user_part);

	Dictionary user_content;
	user_content["role"] = "user";
	user_content["parts"] = user_parts;
	gemini_contents.push_back(user_content);

	_set_agent_state(AgentState::WAITING_MODEL, has_ref ? "Sending Gemini multimodal HUD-reference request" : "Sending first Gemini request");

	out["ok"] = true;
	out["phase"] = phase_to_string(phase);
	out["plan"] = phase_checklist;
	out["design_system"] = boot;
	out["max_turns"] = max_turns;
	out["hud_reference_attached"] = has_ref;
	out["hud_reference"] = ref_meta;
	return out;
}

Dictionary AIGameOrchestrator::build_http_request() const {
	Dictionary out;
	if (api_key.is_empty()) {
		out["ok"] = false;
		out["error"] = "missing_api_key";
		return out;
	}
	if (!running) {
		out["ok"] = false;
		out["error"] = "not_running";
		return out;
	}

	Dictionary body;
	Dictionary sys;
	Dictionary sys_part;
	sys_part["text"] = _build_system_instruction();
	Array sys_parts;
	sys_parts.push_back(sys_part);
	sys["parts"] = sys_parts;
	body["system_instruction"] = sys;
	body["contents"] = gemini_contents;

	Dictionary tool;
	tool["function_declarations"] = _build_function_declarations();
	Array tools_arr;
	tools_arr.push_back(tool);
	body["tools"] = tools_arr;

	Dictionary tool_config;
	Dictionary fcc;
	fcc["mode"] = "AUTO";
	tool_config["function_calling_config"] = fcc;
	body["tool_config"] = tool_config;

	Dictionary gen;
	gen["temperature"] = 0.2;
	gen["maxOutputTokens"] = 8192;
	body["generationConfig"] = gen;

	const String url = String("https://generativelanguage.googleapis.com/v1beta/models/") + model_name + ":generateContent?key=" + api_key;
	out["ok"] = true;
	out["url"] = url;
	out["body"] = JSON::stringify(body);
	out["model"] = model_name;
	out["turn"] = turn_count;
	return out;
}

Dictionary AIGameOrchestrator::_extract_candidate(const Dictionary &p_response) const {
	Array candidates = p_response.get("candidates", Array());
	if (candidates.is_empty()) {
		return Dictionary();
	}
	return candidates[0];
}

Array AIGameOrchestrator::_extract_function_calls(const Dictionary &p_candidate_content) const {
	Array calls;
	Array parts = p_candidate_content.get("parts", Array());
	for (int i = 0; i < parts.size(); i++) {
		Dictionary part = parts[i];
		if (part.has("functionCall")) {
			calls.push_back(part["functionCall"]);
		}
	}
	return calls;
}

String AIGameOrchestrator::_extract_text(const Dictionary &p_candidate_content) const {
	String text;
	Array parts = p_candidate_content.get("parts", Array());
	for (int i = 0; i < parts.size(); i++) {
		Dictionary part = parts[i];
		if (part.has("text")) {
			if (!text.is_empty()) {
				text += "\n";
			}
			text += String(part["text"]);
		}
	}
	return text;
}

Dictionary AIGameOrchestrator::handle_gemini_response(const String &p_json_body) {
	Dictionary out;
	turn_count++;

	Ref<JSON> parser;
	parser.instantiate();
	Error perr = parser->parse(p_json_body);
	if (perr != OK) {
		out["ok"] = false;
		out["error"] = "invalid_json";
		last_error = "Failed to parse Gemini JSON response.";
		_set_agent_state(AgentState::ERROR, last_error);
		running = false;
		return out;
	}
	const Variant parsed = parser->get_data();
	if (parsed.get_type() != Variant::DICTIONARY) {
		out["ok"] = false;
		out["error"] = "invalid_json_root";
		last_error = "Gemini response root was not a JSON object.";
		_set_agent_state(AgentState::ERROR, last_error);
		running = false;
		return out;
	}
	Dictionary response = parsed;

	if (response.has("error")) {
		Dictionary api_err = response["error"];
		last_error = String(api_err.get("message", "Gemini API error"));
		out["ok"] = false;
		out["error"] = last_error;
		_set_agent_state(AgentState::ERROR, last_error);
		_append_chat("assistant", last_error, "error");
		running = false;
		return out;
	}

	Dictionary candidate = _extract_candidate(response);
	if (candidate.is_empty()) {
		last_error = "Gemini returned no candidates.";
		if (response.has("promptFeedback")) {
			last_error += " promptFeedback=" + JSON::stringify(response["promptFeedback"]);
		}
		out["ok"] = false;
		out["error"] = last_error;
		_set_agent_state(AgentState::ERROR, last_error);
		running = false;
		return out;
	}

	Dictionary content = candidate.get("content", Dictionary());
	// Persist model turn.
	Dictionary model_content = content;
	if (!model_content.has("role")) {
		model_content["role"] = "model";
	}
	gemini_contents.push_back(model_content);

	Array function_calls = _extract_function_calls(content);
	String text = _extract_text(content);
	if (!text.is_empty()) {
		last_assistant_text = text;
		_append_chat("assistant", text, function_calls.is_empty() ? "message" : "thought");
	}

	Array executed;
	if (!function_calls.is_empty()) {
		Array response_parts;
		for (int i = 0; i < function_calls.size(); i++) {
			Dictionary call = function_calls[i];
			const String name = call.get("name", String());
			Dictionary args = call.get("args", Dictionary());
			_append_chat("assistant", "Tool → " + name, "tool_call");
			_advance_phase_from_tool(name);

			Dictionary result = tools.is_valid() ? tools->call_tool(name, args) : Dictionary();
			if (result.is_empty()) {
				result["ok"] = false;
				result["error"] = "tool_unavailable";
			}
			if (_is_mutating_tool(name) && tools.is_valid() && !result.has("autocorrect")) {
				Dictionary auto_fix = _run_post_tool_autocorrect(name);
				result["autocorrect"] = _truncate_tool_result(auto_fix);
			} else if (name == "run_autocorrect_cycle") {
				last_autocorrect_clean = result.get("clean", false);
			}
			result = _truncate_tool_result(result);

			Dictionary exec;
			exec["name"] = name;
			exec["args"] = args;
			exec["result"] = result;
			executed.push_back(exec);
			run_log.push_back(exec);
			_append_chat("assistant", "Tool ✓ " + name + " → " + String(result.get("ok", false) ? "ok" : "error"), "tool_result");
			emit_signal(SNAME("tool_executed"), name, result);

			Dictionary fr;
			Dictionary fr_inner;
			fr_inner["name"] = name;
			Dictionary response_obj;
			response_obj["result"] = result;
			fr_inner["response"] = response_obj;
			if (call.has("id")) {
				fr_inner["id"] = call["id"];
			}
			fr["functionResponse"] = fr_inner;
			response_parts.push_back(fr);

			// Multimodal refine: after a failed visual compare, feed ref+preview+diff back to Gemini.
			if (name == "compare_hud_to_reference" && tools.is_valid() && !(bool)result.get("passed", false) && (bool)result.get("ok", false)) {
				Dictionary feedback = tools->prepare_hud_clone_feedback_images();
				Array imgs = feedback.get("images", Array());
				if (!imgs.is_empty()) {
					Array vision_parts;
					for (int vi = 0; vi < imgs.size(); vi++) {
						Dictionary im = imgs[vi];
						Dictionary inline_data;
						inline_data["mime_type"] = im.get("mime", String("image/jpeg"));
						inline_data["data"] = im.get("base64", String());
						Dictionary image_part;
						image_part["inline_data"] = inline_data;
						vision_parts.push_back(image_part);
					}
					Dictionary text_part;
					text_part["text"] = vformat(
							"VISUAL DIFF FEEDBACK (similarity=%.3f, grade=%s). "
							"Images above: reference, preview, diff heatmap (red=mismatch). "
							"Adjust measured rects/texts/skin and re-apply_hud_from_layout_spec, then compare_hud_to_reference again.",
							(float)result.get("similarity", 0.0),
							String(result.get("grade", "NEEDS_REFINE")));
					vision_parts.push_back(text_part);
					Dictionary vision_content;
					vision_content["role"] = "user";
					vision_content["parts"] = vision_parts;
					gemini_contents.push_back(vision_content);
					_append_chat("assistant", "Attached reference+preview+diff for multimodal refine.", "status");
				}
			}
		}

		Dictionary function_content;
		function_content["role"] = "user"; // Gemini expects function responses as user role parts.
		function_content["parts"] = response_parts;
		gemini_contents.push_back(function_content);

		bool hit_limit = turn_count >= max_turns;
		if (hit_limit) {
			running = false;
			phase = Phase::DONE;
			_set_agent_state(AgentState::COMPLETED, "Reached max turns");
			_append_chat("assistant", "Stopped after reaching max tool turns (" + itos(max_turns) + ").", "status");
			out["ok"] = true;
			out["done"] = true;
			out["needs_another_request"] = false;
			out["reason"] = "max_turns";
			out["executed"] = executed;
			out["assistant_text"] = last_assistant_text;
			return out;
		}

		_set_agent_state(AgentState::WAITING_MODEL, "Continuing after tool results");
		out["ok"] = true;
		out["done"] = false;
		out["needs_another_request"] = true;
		out["executed"] = executed;
		out["assistant_text"] = last_assistant_text;
		out["phase"] = phase_to_string(phase);
		out["turn"] = turn_count;
		return out;
	}

	// No function calls → run final autocorrect gate before accepting completion.
	Dictionary final_check;
	if (tools.is_valid()) {
		_set_agent_state(AgentState::FIXING_ERRORS, "Final autocorrect gate");
		final_check = tools->run_autocorrect_cycle(2);
		last_autocorrect_clean = final_check.get("clean", false);
		_append_chat("assistant",
				last_autocorrect_clean ? "Final autocorrect passed." : "Final autocorrect still reports issues.",
				"status");
	} else {
		last_autocorrect_clean = true;
	}

	if (!last_autocorrect_clean && validation_retries < max_validation_retries && turn_count < max_turns) {
		validation_retries++;
		Dictionary user_fix;
		user_fix["role"] = "user";
		Dictionary part;
		part["text"] = String("Autocorrect is not clean yet. Issues JSON:\n") +
				JSON::stringify(_truncate_tool_result(final_check)) +
				"\nUse tools (especially write_gdscript/create_or_update_scene/apply_hud_template/run_autocorrect_cycle) to fix remaining errors before finishing.";
		Array parts;
		parts.push_back(part);
		user_fix["parts"] = parts;
		gemini_contents.push_back(user_fix);
		_set_agent_state(AgentState::WAITING_MODEL, "Validation retry " + itos(validation_retries));
		out["ok"] = true;
		out["done"] = false;
		out["needs_another_request"] = true;
		out["validation_retry"] = validation_retries;
		out["autocorrect"] = _truncate_tool_result(final_check);
		out["assistant_text"] = last_assistant_text;
		out["phase"] = phase_to_string(phase);
		out["turn"] = turn_count;
		return out;
	}

	running = false;
	phase = Phase::DONE;
	for (int i = 0; i < phase_checklist.size(); i++) {
		Dictionary d = phase_checklist[i];
		d["done"] = true;
		phase_checklist[i] = d;
	}
	_set_agent_state(AgentState::COMPLETED, last_autocorrect_clean ? "Completed with clean autocorrect" : "Completed with remaining warnings");
	emit_signal(SNAME("phase_changed"), phase_to_string(phase), phase_checklist);
	if (last_assistant_text.is_empty()) {
		_append_chat("assistant", "Done.", "message");
	}

	out["ok"] = true;
	out["done"] = true;
	out["needs_another_request"] = false;
	out["executed"] = executed;
	out["assistant_text"] = last_assistant_text;
	out["autocorrect"] = _truncate_tool_result(final_check);
	out["autocorrect_clean"] = last_autocorrect_clean;
	out["phase"] = phase_to_string(phase);
	out["turn"] = turn_count;
	return out;
}

void AIGameOrchestrator::mark_http_error(const String &p_error) {
	last_error = p_error;
	running = false;
	_set_agent_state(AgentState::ERROR, p_error);
	_append_chat("assistant", p_error, "error");
}

Dictionary AIGameOrchestrator::step_once() {
	// Offline fallback: one local phase scaffold without network.
	Dictionary out;
	if (tools.is_null()) {
		tools.instantiate();
	}
	if (!running) {
		out["ok"] = false;
		out["error"] = "not_running";
		return out;
	}
	Dictionary step;
	step["phase"] = phase_to_string(phase);
	switch (phase) {
		case Phase::ARCHITECTURE: {
			_set_agent_state(AgentState::READING_SCENE, "offline inspect");
			step["project"] = tools->inspect_project_files();
			step["scene"] = tools->inspect_scene_tree();
			phase = Phase::SCENE_WORLD;
		} break;
		case Phase::SCENE_WORLD:
			phase = Phase::MECHANICS;
			break;
		case Phase::MECHANICS:
			phase = Phase::HUD_PREMIUM;
			break;
		case Phase::HUD_PREMIUM: {
			_set_agent_state(AgentState::BUILDING_HUD, "offline hud validate");
			step["hud_validation"] = tools->validate_hud();
			phase = Phase::TEST_FIX;
		} break;
		case Phase::TEST_FIX: {
			_set_agent_state(AgentState::FIXING_ERRORS, "offline errors");
			step["errors"] = tools->read_runtime_errors(50, false);
			phase = Phase::DONE;
			running = false;
			_set_agent_state(AgentState::COMPLETED, "offline done");
		} break;
		case Phase::DONE:
			out["ok"] = true;
			out["done"] = true;
			return out;
	}
	run_log.push_back(step);
	out["ok"] = true;
	out["step"] = step;
	out["next_phase"] = phase_to_string(phase);
	out["running"] = running;
	return out;
}

Dictionary AIGameOrchestrator::get_status() const {
	Dictionary out;
	out["running"] = running;
	out["phase"] = phase_to_string(phase);
	out["agent_state"] = agent_state_to_string(agent_state);
	out["agent_state_label"] = agent_state_to_display(agent_state);
	out["status_detail"] = status_detail;
	out["brief"] = brief;
	out["model"] = model_name;
	out["api_configured"] = !api_key.is_empty();
	out["log_size"] = run_log.size();
	out["chat_size"] = chat_history.size();
	out["turn"] = turn_count;
	out["max_turns"] = max_turns;
	out["last_error"] = last_error;
	out["plan"] = get_phase_plan();
	return out;
}

Array AIGameOrchestrator::get_chat_history() const {
	return chat_history;
}

Array AIGameOrchestrator::get_phase_checklist() const {
	return phase_checklist;
}

String AIGameOrchestrator::get_agent_state_label() const {
	return agent_state_to_display(agent_state);
}

String AIGameOrchestrator::get_status_detail() const {
	return status_detail;
}

String AIGameOrchestrator::get_last_error() const {
	return last_error;
}

String AIGameOrchestrator::get_last_assistant_text() const {
	return last_assistant_text;
}

void AIGameOrchestrator::stop_run() {
	running = false;
	phase = Phase::DONE;
	_set_agent_state(AgentState::IDLE, "Stopped");
	_append_chat("assistant", "Run stopped.", "status");
}

void AIGameOrchestrator::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_api_key", "key"), &AIGameOrchestrator::set_api_key);
	ClassDB::bind_method(D_METHOD("get_api_key"), &AIGameOrchestrator::get_api_key);
	ClassDB::bind_method(D_METHOD("set_model_name", "model"), &AIGameOrchestrator::set_model_name);
	ClassDB::bind_method(D_METHOD("get_model_name"), &AIGameOrchestrator::get_model_name);
	ClassDB::bind_method(D_METHOD("set_max_turns", "max"), &AIGameOrchestrator::set_max_turns);
	ClassDB::bind_method(D_METHOD("get_max_turns"), &AIGameOrchestrator::get_max_turns);
	ClassDB::bind_method(D_METHOD("set_tools", "tools"), &AIGameOrchestrator::set_tools);
	ClassDB::bind_method(D_METHOD("get_tools"), &AIGameOrchestrator::get_tools);
	ClassDB::bind_method(D_METHOD("get_phase_plan"), &AIGameOrchestrator::get_phase_plan);
	ClassDB::bind_method(D_METHOD("get_system_prompt_bundle"), &AIGameOrchestrator::get_system_prompt_bundle);
	ClassDB::bind_method(D_METHOD("build_gemini_tools_payload"), &AIGameOrchestrator::build_gemini_tools_payload);
	ClassDB::bind_method(D_METHOD("start_run", "game_brief"), &AIGameOrchestrator::start_run);
	ClassDB::bind_method(D_METHOD("start_chat", "user_message"), &AIGameOrchestrator::start_chat);
	ClassDB::bind_method(D_METHOD("start_chat_with_hud_reference", "user_message", "image_path"), &AIGameOrchestrator::start_chat_with_hud_reference, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("start_chat_from_github_import", "url", "branch"), &AIGameOrchestrator::start_chat_from_github_import, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("build_http_request"), &AIGameOrchestrator::build_http_request);
	ClassDB::bind_method(D_METHOD("handle_gemini_response", "json_body"), &AIGameOrchestrator::handle_gemini_response);
	ClassDB::bind_method(D_METHOD("mark_http_error", "error"), &AIGameOrchestrator::mark_http_error);
	ClassDB::bind_method(D_METHOD("step_once"), &AIGameOrchestrator::step_once);
	ClassDB::bind_method(D_METHOD("get_status"), &AIGameOrchestrator::get_status);
	ClassDB::bind_method(D_METHOD("get_chat_history"), &AIGameOrchestrator::get_chat_history);
	ClassDB::bind_method(D_METHOD("get_phase_checklist"), &AIGameOrchestrator::get_phase_checklist);
	ClassDB::bind_method(D_METHOD("get_agent_state_label"), &AIGameOrchestrator::get_agent_state_label);
	ClassDB::bind_method(D_METHOD("get_status_detail"), &AIGameOrchestrator::get_status_detail);
	ClassDB::bind_method(D_METHOD("get_last_error"), &AIGameOrchestrator::get_last_error);
	ClassDB::bind_method(D_METHOD("get_last_assistant_text"), &AIGameOrchestrator::get_last_assistant_text);
	ClassDB::bind_method(D_METHOD("stop_run"), &AIGameOrchestrator::stop_run);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "api_key", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR), "set_api_key", "get_api_key");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "model_name"), "set_model_name", "get_model_name");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_turns"), "set_max_turns", "get_max_turns");

	ADD_SIGNAL(MethodInfo("chat_message", PropertyInfo(Variant::DICTIONARY, "message")));
	ADD_SIGNAL(MethodInfo("agent_state_changed", PropertyInfo(Variant::STRING, "state"), PropertyInfo(Variant::STRING, "label"), PropertyInfo(Variant::STRING, "detail")));
	ADD_SIGNAL(MethodInfo("phase_changed", PropertyInfo(Variant::STRING, "phase"), PropertyInfo(Variant::ARRAY, "checklist")));
	ADD_SIGNAL(MethodInfo("tool_executed", PropertyInfo(Variant::STRING, "name"), PropertyInfo(Variant::DICTIONARY, "result")));
}
