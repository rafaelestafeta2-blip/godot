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

void AIGameOrchestrator::set_api_key(const String &p_key) {
	api_key = p_key;
}

String AIGameOrchestrator::get_api_key() const {
	return api_key;
}

void AIGameOrchestrator::set_model_name(const String &p_model) {
	model_name = p_model.is_empty() ? String("gemini-2.0-flash") : p_model;
}

String AIGameOrchestrator::get_model_name() const {
	return model_name;
}

void AIGameOrchestrator::set_tools(const Ref<AIGameArchitectTools> &p_tools) {
	tools = p_tools;
}

Ref<AIGameArchitectTools> AIGameOrchestrator::get_tools() const {
	return tools;
}

Dictionary AIGameOrchestrator::get_phase_plan() const {
	Dictionary plan;
	Array phases;
	auto push = [&](const String &id, const String &goal, const Vector<Variant> &tools_needed) {
		Dictionary d;
		d["id"] = id;
		d["goal"] = goal;
		Array tools_arr;
		for (const Variant &v : tools_needed) {
			tools_arr.push_back(v);
		}
		d["tools"] = tools_arr;
		phases.push_back(d);
	};
	push("architecture", "Inspect project + draft systems list", varray("inspect_project_files", "inspect_scene_tree", "ensure_design_system"));
	push("scene_world", "Create world/scene hierarchy", varray("create_or_update_scene", "inspect_scene_tree"));
	push("mechanics", "Write typed GDScript and attach to nodes", varray("write_gdscript", "attach_script"));
	push("hud_premium", "Build responsive HUD with design system", varray("ensure_design_system", "create_or_update_scene", "validate_hud"));
	push("test_fix", "Capture errors/viewport and auto-correct", varray("read_runtime_errors", "capture_viewport_preview", "write_gdscript", "create_or_update_scene"));
	plan["phases"] = phases;
	plan["current"] = phase_to_string(phase);
	return plan;
}

Dictionary AIGameOrchestrator::get_system_prompt_bundle() const {
	Dictionary d;
	d["role"] = "You are an autonomous Godot 4 game architect. Prefer tool calls over prose.";
	d["hud_rules"] = AIGameThemeFactory::get_hud_ui_rules_text();
	d["design_tokens"] = AIGameThemeFactory::get_design_tokens();
	d["gdscript_rules"] = "Use GDScript 2.0 with static typing. No bare variants for public APIs. Prefer @export and signals.";
	d["phase"] = phase_to_string(phase);
	d["brief"] = brief;
	return d;
}

Dictionary AIGameOrchestrator::build_gemini_tools_payload() const {
	Dictionary out;
	Array function_declarations;
	if (tools.is_valid()) {
		Dictionary schemas = tools->get_tool_schemas();
		Array names = schemas.keys();
		for (int i = 0; i < names.size(); i++) {
			Dictionary schema = schemas[names[i]];
			Dictionary decl;
			decl["name"] = schema.get("name", names[i]);
			decl["description"] = schema.get("description", "");
			Dictionary parameters = schema.get("parameters", Dictionary());
			decl["parameters"] = parameters;
			function_declarations.push_back(decl);
		}
	}
	Dictionary tool;
	tool["function_declarations"] = function_declarations;
	Array tools_arr;
	tools_arr.push_back(tool);
	out["tools"] = tools_arr;
	out["model"] = model_name;
	out["api_configured"] = !api_key.is_empty();
	out["endpoint"] = String("https://generativelanguage.googleapis.com/v1beta/models/") + model_name + ":generateContent";
	return out;
}

Dictionary AIGameOrchestrator::start_run(const String &p_game_brief) {
	Dictionary out;
	if (tools.is_null()) {
		tools.instantiate();
	}
	brief = p_game_brief;
	phase = Phase::ARCHITECTURE;
	run_log.clear();
	running = true;

	Dictionary boot = tools->ensure_design_system();
	Dictionary entry;
	entry["phase"] = phase_to_string(phase);
	entry["action"] = "ensure_design_system";
	entry["result"] = boot;
	run_log.push_back(entry);

	out["ok"] = true;
	out["phase"] = phase_to_string(phase);
	out["brief"] = brief;
	out["design_system"] = boot;
	out["note"] = "Phase 1 scaffold: Gemini HTTP loop is prepared via build_gemini_tools_payload(); network execution is Phase 2.";
	return out;
}

Dictionary AIGameOrchestrator::step_once() {
	Dictionary out;
	if (!running) {
		out["ok"] = false;
		out["error"] = "not_running";
		return out;
	}
	if (tools.is_null()) {
		tools.instantiate();
	}

	Dictionary step;
	step["phase"] = phase_to_string(phase);

	switch (phase) {
		case Phase::ARCHITECTURE: {
			Dictionary files = tools->inspect_project_files();
			Dictionary tree = tools->inspect_scene_tree();
			Array actions;
			actions.push_back("inspect_project_files");
			actions.push_back("inspect_scene_tree");
			step["actions"] = actions;
			step["project"] = files;
			step["scene"] = tree;
			phase = Phase::SCENE_WORLD;
		} break;
		case Phase::SCENE_WORLD: {
			Array actions;
			actions.push_back("await_model_create_or_update_scene");
			step["actions"] = actions;
			step["hint"] = "Model should call create_or_update_scene for world root.";
			phase = Phase::MECHANICS;
		} break;
		case Phase::MECHANICS: {
			Array actions;
			actions.push_back("await_model_write_gdscript");
			actions.push_back("await_model_attach_script");
			step["actions"] = actions;
			phase = Phase::HUD_PREMIUM;
		} break;
		case Phase::HUD_PREMIUM: {
			Dictionary ds = tools->ensure_design_system();
			Dictionary hud_check = tools->validate_hud();
			Array actions;
			actions.push_back("ensure_design_system");
			actions.push_back("validate_hud");
			step["actions"] = actions;
			step["design_system"] = ds;
			step["hud_validation"] = hud_check;
			phase = Phase::TEST_FIX;
		} break;
		case Phase::TEST_FIX: {
			Dictionary errs = tools->read_runtime_errors(50, false);
			Array actions;
			actions.push_back("read_runtime_errors");
			actions.push_back("capture_viewport_preview");
			step["actions"] = actions;
			step["errors"] = errs;
			Dictionary preview = tools->capture_viewport_preview();
			step["preview"] = preview;
			phase = Phase::DONE;
			running = false;
		} break;
		case Phase::DONE: {
			out["ok"] = true;
			out["done"] = true;
			out["phase"] = "done";
			return out;
		}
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
	out["brief"] = brief;
	out["model"] = model_name;
	out["api_configured"] = !api_key.is_empty();
	out["log_size"] = run_log.size();
	out["plan"] = get_phase_plan();
	return out;
}

void AIGameOrchestrator::stop_run() {
	running = false;
	phase = Phase::DONE;
}

void AIGameOrchestrator::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_api_key", "key"), &AIGameOrchestrator::set_api_key);
	ClassDB::bind_method(D_METHOD("get_api_key"), &AIGameOrchestrator::get_api_key);
	ClassDB::bind_method(D_METHOD("set_model_name", "model"), &AIGameOrchestrator::set_model_name);
	ClassDB::bind_method(D_METHOD("get_model_name"), &AIGameOrchestrator::get_model_name);
	ClassDB::bind_method(D_METHOD("set_tools", "tools"), &AIGameOrchestrator::set_tools);
	ClassDB::bind_method(D_METHOD("get_tools"), &AIGameOrchestrator::get_tools);
	ClassDB::bind_method(D_METHOD("get_phase_plan"), &AIGameOrchestrator::get_phase_plan);
	ClassDB::bind_method(D_METHOD("get_system_prompt_bundle"), &AIGameOrchestrator::get_system_prompt_bundle);
	ClassDB::bind_method(D_METHOD("build_gemini_tools_payload"), &AIGameOrchestrator::build_gemini_tools_payload);
	ClassDB::bind_method(D_METHOD("start_run", "game_brief"), &AIGameOrchestrator::start_run);
	ClassDB::bind_method(D_METHOD("step_once"), &AIGameOrchestrator::step_once);
	ClassDB::bind_method(D_METHOD("get_status"), &AIGameOrchestrator::get_status);
	ClassDB::bind_method(D_METHOD("stop_run"), &AIGameOrchestrator::stop_run);

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "api_key", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR), "set_api_key", "get_api_key");
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "model_name"), "set_model_name", "get_model_name");
}
