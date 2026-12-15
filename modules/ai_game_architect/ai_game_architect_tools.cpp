/**************************************************************************/
/*  ai_game_architect_tools.cpp                                           */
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

#include "ai_game_architect_tools.h"

#include "ai_game_aaaa_pack.h"
#include "ai_game_asset_library.h"
#include "ai_game_autocorrector.h"
#include "ai_game_engine_knowledge.h"
#include "ai_game_game_scaffolder.h"
#include "ai_game_github_import.h"
#include "ai_game_hud_builder.h"
#include "ai_game_hud_clone.h"
#include "ai_game_theme_factory.h"
#include "ai_game_world3d.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/image.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "core/os/mutex.h"
#include "core/os/os.h"
#include "scene/gui/control.h"
#include "scene/main/canvas_layer.h"
#include "scene/main/node.h"
#include "scene/main/viewport.h"
#include "scene/resources/packed_scene.h"
#include "scene/resources/texture.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_interface.h"
#include "editor/editor_node.h"
#include "editor/file_system/editor_file_system.h"

#include "modules/gdscript/gdscript.h"
#endif

ErrorHandlerList AIGameArchitectTools::error_handler;
bool AIGameArchitectTools::error_handler_installed = false;
LocalVector<AIGameArchitectTools::CapturedError> AIGameArchitectTools::captured_errors;
Mutex AIGameArchitectTools::error_mutex;

void AIGameArchitectTools::_error_handler_cb(void *, const char *p_func, const char *p_file, int p_line, const char *p_error, const char *p_errorexp, bool, ErrorHandlerType p_type) {
	CapturedError err;
	err.function = String::utf8(p_func);
	err.file = String::utf8(p_file);
	err.line = p_line;
	err.error = String::utf8(p_error);
	err.explanation = String::utf8(p_errorexp);
	switch (p_type) {
		case ERR_HANDLER_ERROR:
			err.type = "error";
			break;
		case ERR_HANDLER_WARNING:
			err.type = "warning";
			break;
		case ERR_HANDLER_SCRIPT:
			err.type = "script";
			break;
		case ERR_HANDLER_SHADER:
			err.type = "shader";
			break;
		default:
			err.type = "other";
			break;
	}
	err.ticks_msec = OS::get_singleton()->get_ticks_msec();

	MutexLock lock(error_mutex);
	captured_errors.push_back(err);
	if (captured_errors.size() > 500) {
		captured_errors.remove_at(0);
	}
}

void AIGameArchitectTools::initialize_error_capture() {
	if (error_handler_installed) {
		return;
	}
	error_handler.errfunc = _error_handler_cb;
	error_handler.userdata = nullptr;
	add_error_handler(&error_handler);
	error_handler_installed = true;
}

void AIGameArchitectTools::finalize_error_capture() {
	if (!error_handler_installed) {
		return;
	}
	remove_error_handler(&error_handler);
	error_handler_installed = false;
	MutexLock lock(error_mutex);
	captured_errors.clear();
}

AIGameArchitectTools::AIGameArchitectTools() {
	initialize_error_capture();
}

AIGameArchitectTools::~AIGameArchitectTools() {
}

Dictionary AIGameArchitectTools::get_tool_schemas() const {
	Dictionary schemas;

	auto add = [&](const String &name, const String &description, const Dictionary &parameters) {
		Dictionary d;
		d["name"] = name;
		d["description"] = description;
		d["parameters"] = parameters;
		schemas[name] = d;
	};

	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("inspect_project_files", "List scripts, scenes, 2D/3D assets, audio and themes in the open project.", params);
	}
	{
		Dictionary props;
		Dictionary root_path;
		root_path["type"] = "string";
		root_path["description"] = "Optional NodePath under the edited scene root.";
		props["root_path"] = root_path;
		Dictionary include_children;
		include_children["type"] = "boolean";
		include_children["default"] = true;
		props["include_children"] = include_children;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("inspect_scene_tree", "Return hierarchy, types, key properties, signals and attached scripts for the current scene.", params);
	}
	{
		Dictionary props;
		Dictionary scene_path;
		scene_path["type"] = "string";
		props["scene_path"] = scene_path;
		Dictionary nodes_tree;
		nodes_tree["type"] = "object";
		nodes_tree["description"] = "Recursive node descriptor: name, type, properties, children[].";
		props["nodes_tree"] = nodes_tree;
		Dictionary save;
		save["type"] = "boolean";
		save["default"] = true;
		props["save"] = save;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array required_scene;
		required_scene.push_back("scene_path");
		required_scene.push_back("nodes_tree");
		params["required"] = required_scene;
		add("create_or_update_scene", "Create or update a .tscn from a typed node tree. Enforces premium HUD layout rules for Controls.", params);
	}
	{
		Dictionary props;
		Dictionary script_path;
		script_path["type"] = "string";
		props["script_path"] = script_path;
		Dictionary code;
		code["type"] = "string";
		props["code"] = code;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array required_script;
		required_script.push_back("script_path");
		required_script.push_back("code");
		params["required"] = required_script;
		add("write_gdscript", "Write typed GDScript 2.0 source to disk and reload it.", params);
	}
	{
		Dictionary props;
		Dictionary node_path;
		node_path["type"] = "string";
		props["node_path"] = node_path;
		Dictionary script_path;
		script_path["type"] = "string";
		props["script_path"] = script_path;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array required_attach;
		required_attach.push_back("node_path");
		required_attach.push_back("script_path");
		params["required"] = required_attach;
		add("attach_script", "Attach an existing script resource to a node in the edited scene.", params);
	}
	{
		Dictionary props;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 50;
		props["limit"] = limit;
		Dictionary clear;
		clear["type"] = "boolean";
		clear["default"] = false;
		props["clear"] = clear;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("read_runtime_errors", "Return captured Godot errors/warnings for agent self-correction.", params);
	}
	{
		Dictionary props;
		Dictionary save_path;
		save_path["type"] = "string";
		props["save_path"] = save_path;
		Dictionary is_3d;
		is_3d["type"] = "boolean";
		is_3d["default"] = false;
		props["is_3d"] = is_3d;
		Dictionary viewport_index;
		viewport_index["type"] = "integer";
		viewport_index["default"] = 0;
		props["viewport_index"] = viewport_index;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("capture_viewport_preview", "Capture the current 2D/3D editor viewport image for visual validation.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("ensure_design_system", "Write base_game_theme.tres and HUD rules into res://ai_game_architect/design_system/.", params);
	}
	{
		Dictionary props;
		Dictionary node_path;
		node_path["type"] = "string";
		props["node_path"] = node_path;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("validate_hud", "Validate HUD Controls against premium layout rules (no absolute positions, theme present).", params);
	}
	{
		Dictionary props;
		Dictionary genre;
		genre["type"] = "string";
		genre["description"] = "action_mobile | rpg_adventure | racing";
		props["genre"] = genre;
		Dictionary scene_path;
		scene_path["type"] = "string";
		props["scene_path"] = scene_path;
		Dictionary save;
		save["type"] = "boolean";
		save["default"] = true;
		props["save"] = save;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("genre");
		params["required"] = req;
		add("apply_hud_template", "Instantiate a premium HUD template (CanvasLayer+SafeArea+containers+theme) for a genre.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("list_hud_templates", "List available HUD template genre ids.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("refresh_asset_library", "Scan the project and write/res://ai_game_architect/asset_library/catalog.json for reuse.", params);
	}
	{
		Dictionary props;
		Dictionary kind;
		kind["type"] = "string";
		kind["description"] = "models_3d|materials|textures|audio|scenes|shaders|themes";
		props["kind"] = kind;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 50;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("list_reusable_assets", "List catalogued reusable project assets by kind.", params);
	}
	{
		Dictionary props;
		Dictionary query;
		query["type"] = "string";
		props["query"] = query;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 12;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("query");
		params["required"] = req;
		add("suggest_assets_for_task", "Suggest existing project assets matching a gameplay/UI query.", params);
	}
	{
		Dictionary props;
		Dictionary max_passes;
		max_passes["type"] = "integer";
		max_passes["default"] = 2;
		props["max_passes"] = max_passes;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("run_autocorrect_cycle", "Read errors, inspect scene/HUD, capture preview, and auto-fix safe layout/theme issues.", params);
	}
	{
		Dictionary props;
		Dictionary genre;
		genre["type"] = "string";
		genre["description"] = "action_mobile | rpg_adventure | racing — complete native mobile starter game.";
		props["genre"] = genre;
		Dictionary game_title;
		game_title["type"] = "string";
		props["game_title"] = game_title;
		Dictionary set_main_scene;
		set_main_scene["type"] = "boolean";
		set_main_scene["default"] = true;
		props["set_main_scene"] = set_main_scene;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("genre");
		params["required"] = req;
		add("scaffold_mobile_game", "ONE-SHOT: create a complete phone-first native Godot game (scripts + playable main.tscn + touch HUD + design system). Prefer this over assembling HUD-only pieces.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("list_game_templates", "List complete mobile game scaffold genres (not HUD-only).", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("run_quality_gate", "AAAA mobile starter checklist: required scripts/scene tokens must exist.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("configure_android_export", "Write Android arm64 export_presets.cfg and mobile project settings.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_engine_systems_map", "Overview of all major Godot native systems (physics, rendering, audio, navigation, XR, 3D world, etc.). Includes live class_count from ClassDB.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_engine_api_stats", "How big is the LIVE engine API? class_count, node_classes, instantiatable, classes_with_editor_docs. Proves the agent can see the whole public surface.", params);
	}
	{
		Dictionary props;
		Dictionary intent;
		intent["type"] = "string";
		intent["description"] = "User intent in any language (terrain, lighting, character, music, textures...).";
		props["intent"] = intent;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 20;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("intent");
		params["required"] = req;
		add("find_api_for_intent", "Map a user ask to the correct LIVE Godot classes (FastNoiseLite, Environment, CharacterBody3D…). Call this first when unsure which API to use.", params);
	}
	{
		Dictionary props;
		Dictionary query;
		query["type"] = "string";
		props["query"] = query;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 25;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("query");
		params["required"] = req;
		add("search_engine_api", "Search the LIVE engine ClassDB + official docs for classes/methods matching a query. Use before inventing APIs.", params);
	}
	{
		Dictionary props;
		Dictionary class_name;
		class_name["type"] = "string";
		props["class_name"] = class_name;
		Dictionary include_methods;
		include_methods["type"] = "boolean";
		include_methods["default"] = true;
		props["include_methods"] = include_methods;
		Dictionary include_properties;
		include_properties["type"] = "boolean";
		include_properties["default"] = true;
		props["include_properties"] = include_properties;
		Dictionary include_signals;
		include_signals["type"] = "boolean";
		include_signals["default"] = true;
		props["include_signals"] = include_signals;
		Dictionary max_items;
		max_items["type"] = "integer";
		max_items["default"] = 80;
		props["max_items"] = max_items;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("class_name");
		params["required"] = req;
		add("describe_engine_class", "Full live description of a Godot class: inheritance, docs, methods, properties, signals from ClassDB/EditorHelp.", params);
	}
	{
		Dictionary props;
		Dictionary base_class;
		base_class["type"] = "string";
		props["base_class"] = base_class;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 80;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("base_class");
		params["required"] = req;
		add("list_classes_inheriting", "List classes inheriting a base (e.g. Node2D, Control, PhysicsBody3D).", params);
	}
	{
		Dictionary props;
		Dictionary need;
		need["type"] = "string";
		props["need"] = need;
		Dictionary limit;
		limit["type"] = "integer";
		limit["default"] = 20;
		props["limit"] = limit;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("need");
		params["required"] = req;
		add("suggest_nodes_for_gameplay", "Suggest concrete engine node classes for a gameplay need, then describe_engine_class them.", params);
	}
	{
		Dictionary props;
		Dictionary image_path;
		image_path["type"] = "string";
		image_path["description"] = "Filesystem or res:// path to a HUD screenshot / mockup image.";
		props["image_path"] = image_path;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("image_path");
		params["required"] = req;
		add("ingest_hud_reference", "Load a HUD reference image into the session (resized + copied under res://ai_game_architect/references/).", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_hud_reference", "Return metadata for the attached HUD reference image (path, size). The image itself is already sent to Gemini when attached.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("clear_hud_reference", "Clear the session HUD reference image.", params);
	}
	{
		Dictionary props;
		Dictionary layout_spec;
		layout_spec["type"] = "object";
		layout_spec["description"] = "Measured HUD layout_spec matching get_hud_layout_spec_help (regions/items).";
		props["layout_spec"] = layout_spec;
		Dictionary scene_path;
		scene_path["type"] = "string";
		props["scene_path"] = scene_path;
		Dictionary save;
		save["type"] = "boolean";
		save["default"] = true;
		props["save"] = save;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("layout_spec");
		params["required"] = req;
		add("apply_hud_from_layout_spec", "Build a studio HUD scene from a vision-measured layout_spec (exact labels/buttons/zones from the reference image).", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_hud_layout_spec_help", "Return the JSON schema/instructions for layout_spec used by apply_hud_from_layout_spec.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("extract_hud_skin_from_reference", "Sample colors/radii/spacing from the attached HUD reference and write reference_hud_theme.tres.", params);
	}
	{
		Dictionary props;
		Dictionary icon_rects;
		icon_rects["type"] = "array";
		icon_rects["description"] = "Array of {name,x,y,w,h} normalized rects to crop as PNG icons.";
		props["icon_rects"] = icon_rects;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("icon_rects");
		params["required"] = req;
		add("crop_hud_icons_from_reference", "Crop icon/sprite regions from the HUD reference image for TextureRect buttons.", params);
	}
	{
		Dictionary props;
		Dictionary preview_path;
		preview_path["type"] = "string";
		preview_path["description"] = "Optional path; default captures viewport to the clone preview path.";
		props["preview_path"] = preview_path;
		Dictionary pass_threshold;
		pass_threshold["type"] = "number";
		pass_threshold["default"] = 0.82;
		props["pass_threshold"] = pass_threshold;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("compare_hud_to_reference", "Diff reference vs HUD preview (MAE/structural). Writes heatmap and returns similarity score.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_hud_clone_status", "Return reference/skin/last compare status and clone workflow instructions.", params);
	}
	{
		Dictionary props;
		Dictionary url;
		url["type"] = "string";
		url["description"] = "GitHub URL or owner/repo. Works for Google AI Studio exports pushed to GitHub.";
		props["url"] = url;
		Dictionary branch;
		branch["type"] = "string";
		props["branch"] = branch;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("url");
		params["required"] = req;
		add("import_github_project", "Fetch a GitHub repo (AI Studio/web or Godot), analyze sources, copy assets, return a native Godot rebuild brief.", params);
	}
	{
		Dictionary props;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("get_last_github_import", "Return the last import_github_project analysis/assets/rebuild prompt.", params);
	}
	{
		Dictionary props;
		Dictionary dir;
		dir["type"] = "string";
		dir["description"] = "Absolute or res:// path to an already-downloaded project folder.";
		props["dir"] = dir;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("dir");
		params["required"] = req;
		add("analyze_local_project_dir", "Analyze a local project folder (AI Studio export unzipped, web game, or Godot) for native rebuild.", params);
	}
	{
		Dictionary props;
		Dictionary title;
		title["type"] = "string";
		props["title"] = title;
		Dictionary set_main;
		set_main["type"] = "boolean";
		set_main["default"] = true;
		props["set_main_scene"] = set_main;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("scaffold_3d_world", "ONE-SHOT AAAA 3D open-world starter: noise terrain, sun/env, player controller, director, menu music, HUD chrome.", params);
	}
	{
		Dictionary props;
		Dictionary intent;
		intent["type"] = "string";
		intent["description"] = "What to apply: terrain textures, menu music, character model, lighting, props…";
		props["intent"] = intent;
		Dictionary folder;
		folder["type"] = "string";
		folder["description"] = "Optional folder hint e.g. res://assets";
		props["folder_hint"] = folder;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		Array req;
		req.push_back("intent");
		params["required"] = req;
		add("apply_user_assets", "Scan project assets and apply them by user intent (textures→terrain, music→menu, models→character).", params);
	}
	{
		Dictionary props;
		Dictionary mood;
		mood["type"] = "string";
		mood["description"] = "cinematic | sunset | overcast";
		mood["default"] = "cinematic";
		props["mood"] = mood;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("improve_world_lighting", "Apply a better 3D lighting/environment mood via GameDirector (sun + WorldEnvironment).", params);
	}
	{
		Dictionary props;
		Dictionary notes;
		notes["type"] = "string";
		props["notes"] = notes;
		Dictionary params;
		params["type"] = "object";
		params["properties"] = props;
		add("scaffold_character_system", "Write/refresh the 3D player controller + camera pivot system (movement, look, health signal).", params);
	}

	return schemas;
}

Dictionary AIGameArchitectTools::call_tool(const String &p_name, const Dictionary &p_args) {
	if (p_name == "inspect_project_files") {
		return inspect_project_files();
	}
	if (p_name == "inspect_scene_tree") {
		return inspect_scene_tree(p_args.get("root_path", String()), p_args.get("include_children", true));
	}
	if (p_name == "create_or_update_scene") {
		return create_or_update_scene(p_args.get("scene_path", String()), p_args.get("nodes_tree", Dictionary()), p_args.get("save", true));
	}
	if (p_name == "write_gdscript") {
		return write_gdscript(p_args.get("script_path", String()), p_args.get("code", String()));
	}
	if (p_name == "attach_script") {
		return attach_script(p_args.get("node_path", String()), p_args.get("script_path", String()));
	}
	if (p_name == "read_runtime_errors") {
		return read_runtime_errors(p_args.get("limit", 50), p_args.get("clear", false));
	}
	if (p_name == "capture_viewport_preview") {
		return capture_viewport_preview(p_args.get("save_path", String()), p_args.get("is_3d", false), p_args.get("viewport_index", 0));
	}
	if (p_name == "ensure_design_system") {
		return ensure_design_system();
	}
	if (p_name == "validate_hud") {
		return validate_hud(p_args.get("node_path", String()));
	}
	if (p_name == "apply_hud_template") {
		return apply_hud_template(p_args.get("genre", String()), p_args.get("scene_path", String()), p_args.get("save", true));
	}
	if (p_name == "list_hud_templates") {
		return list_hud_templates();
	}
	if (p_name == "refresh_asset_library") {
		return refresh_asset_library();
	}
	if (p_name == "list_reusable_assets") {
		return list_reusable_assets(p_args.get("kind", String()), p_args.get("limit", 50));
	}
	if (p_name == "suggest_assets_for_task") {
		return suggest_assets_for_task(p_args.get("query", String()), p_args.get("limit", 12));
	}
	if (p_name == "run_autocorrect_cycle") {
		return run_autocorrect_cycle(p_args.get("max_passes", 2));
	}
	if (p_name == "scaffold_mobile_game") {
		return scaffold_mobile_game(p_args.get("genre", String("action_mobile")), p_args.get("game_title", String()), p_args.get("set_main_scene", true));
	}
	if (p_name == "list_game_templates") {
		return list_game_templates();
	}
	if (p_name == "run_quality_gate") {
		return run_quality_gate();
	}
	if (p_name == "configure_android_export") {
		return configure_android_export();
	}
	if (p_name == "get_engine_systems_map") {
		return get_engine_systems_map();
	}
	if (p_name == "get_engine_api_stats") {
		return get_engine_api_stats();
	}
	if (p_name == "find_api_for_intent") {
		return find_api_for_intent(p_args.get("intent", String()), p_args.get("limit", 20));
	}
	if (p_name == "search_engine_api") {
		return search_engine_api(p_args.get("query", String()), p_args.get("limit", 25));
	}
	if (p_name == "describe_engine_class") {
		return describe_engine_class(p_args.get("class_name", String()), p_args.get("include_methods", true), p_args.get("include_properties", true), p_args.get("include_signals", true), p_args.get("max_items", 80));
	}
	if (p_name == "list_classes_inheriting") {
		return list_classes_inheriting(p_args.get("base_class", String()), p_args.get("limit", 80));
	}
	if (p_name == "suggest_nodes_for_gameplay") {
		return suggest_nodes_for_gameplay(p_args.get("need", String()), p_args.get("limit", 20));
	}
	if (p_name == "ingest_hud_reference") {
		return ingest_hud_reference(p_args.get("image_path", String()));
	}
	if (p_name == "get_hud_reference") {
		return get_hud_reference();
	}
	if (p_name == "clear_hud_reference") {
		return clear_hud_reference();
	}
	if (p_name == "apply_hud_from_layout_spec") {
		return apply_hud_from_layout_spec(p_args.get("layout_spec", Dictionary()), p_args.get("scene_path", String()), p_args.get("save", true));
	}
	if (p_name == "get_hud_layout_spec_help") {
		return get_hud_layout_spec_help();
	}
	if (p_name == "extract_hud_skin_from_reference") {
		return extract_hud_skin_from_reference();
	}
	if (p_name == "crop_hud_icons_from_reference") {
		return crop_hud_icons_from_reference(p_args.get("icon_rects", Array()));
	}
	if (p_name == "compare_hud_to_reference") {
		return compare_hud_to_reference(p_args.get("preview_path", String()), p_args.get("pass_threshold", 0.82));
	}
	if (p_name == "get_hud_clone_status") {
		return get_hud_clone_status();
	}
	if (p_name == "import_github_project") {
		return import_github_project(p_args.get("url", String()), p_args.get("branch", String()));
	}
	if (p_name == "get_last_github_import") {
		return get_last_github_import();
	}
	if (p_name == "analyze_local_project_dir") {
		return analyze_local_project_dir(p_args.get("dir", String()));
	}
	if (p_name == "scaffold_3d_world") {
		return scaffold_3d_world(p_args.get("title", String()), p_args.get("set_main_scene", true));
	}
	if (p_name == "apply_user_assets") {
		return apply_user_assets(p_args.get("intent", String()), p_args.get("folder_hint", String()));
	}
	if (p_name == "improve_world_lighting") {
		return improve_world_lighting(p_args.get("mood", String("cinematic")));
	}
	if (p_name == "scaffold_character_system") {
		return scaffold_character_system(p_args.get("notes", String()));
	}

	Dictionary err;
	err["ok"] = false;
	err["error"] = "unknown_tool";
	err["tool"] = p_name;
	return err;
}

#ifdef TOOLS_ENABLED
void AIGameArchitectTools::_collect_filesystem(EditorFileSystemDirectory *p_dir, Dictionary &r_out) const {
	if (!p_dir) {
		return;
	}
	for (int i = 0; i < p_dir->get_file_count(); i++) {
		const String path = p_dir->get_file_path(i);
		const String ext = path.get_extension().to_lower();
		String bucket = "other";
		if (ext == "gd" || ext == "cs") {
			bucket = "scripts";
		} else if (ext == "tscn" || ext == "scn") {
			bucket = "scenes";
		} else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp" || ext == "svg") {
			bucket = "assets_2d";
		} else if (ext == "glb" || ext == "gltf" || ext == "obj" || ext == "fbx" || ext == "dae") {
			bucket = "assets_3d";
		} else if (ext == "ogg" || ext == "wav" || ext == "mp3") {
			bucket = "audio";
		} else if (ext == "gdshader" || ext == "glsl") {
			bucket = "shaders";
		} else if (ext == "tres" || ext == "theme" || ext == "res") {
			if (path.containsn("theme") || ext == "theme") {
				bucket = "themes";
			} else {
				bucket = "resources";
			}
		}
		Array list = r_out.get(bucket, Array());
		list.push_back(path);
		r_out[bucket] = list;
	}
	for (int i = 0; i < p_dir->get_subdir_count(); i++) {
		_collect_filesystem(p_dir->get_subdir(i), r_out);
	}
}
#endif

Dictionary AIGameArchitectTools::inspect_project_files() {
	Dictionary out;
	out["ok"] = true;
	out["scripts"] = Array();
	out["scenes"] = Array();
	out["assets_2d"] = Array();
	out["assets_3d"] = Array();
	out["audio"] = Array();
	out["themes"] = Array();
	out["resources"] = Array();
	out["shaders"] = Array();
	out["materials"] = Array();
	out["textures"] = Array();
	out["models_3d"] = Array();
	out["other"] = Array();

#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton() && EditorInterface::get_singleton()->get_resource_filesystem()) {
		_collect_filesystem(EditorInterface::get_singleton()->get_resource_filesystem()->get_filesystem(), out);
		AIGameAssetLibrary::enrich_project_file_buckets(out);
		out["project_name"] = ProjectSettings::get_singleton()->get_setting("application/config/name", "Unnamed");
		out["asset_library_hint"] = "Call refresh_asset_library then list_reusable_assets/suggest_assets_for_task to reuse existing content.";
		out["source"] = "editor_filesystem";
		return out;
	}
#endif
	// Fallback: walk res:// with DirAccess (works without EditorFileSystem).
	Ref<DirAccess> da = DirAccess::open("res://");
	if (da.is_null()) {
		out["ok"] = false;
		out["error"] = "res_unavailable";
		return out;
	}
	List<String> stack;
	stack.push_back("res://");
	while (!stack.is_empty()) {
		const String dir_path = stack.front()->get();
		stack.pop_front();
		Ref<DirAccess> d = DirAccess::open(dir_path);
		if (d.is_null()) {
			continue;
		}
		d->list_dir_begin();
		String fn = d->get_next();
		while (!fn.is_empty()) {
			if (fn == "." || fn == "..") {
				fn = d->get_next();
				continue;
			}
			const String path = dir_path.path_join(fn);
			if (d->current_is_dir()) {
				if (fn != ".git" && fn != ".godot") {
					stack.push_back(path);
				}
			} else {
				const String ext = path.get_extension().to_lower();
				String bucket = "other";
				if (ext == "gd" || ext == "cs") {
					bucket = "scripts";
				} else if (ext == "tscn" || ext == "scn") {
					bucket = "scenes";
				} else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp" || ext == "svg") {
					bucket = "assets_2d";
				} else if (ext == "glb" || ext == "gltf" || ext == "obj" || ext == "fbx") {
					bucket = "assets_3d";
				} else if (ext == "ogg" || ext == "wav" || ext == "mp3") {
					bucket = "audio";
				} else if (ext == "gdshader") {
					bucket = "shaders";
				} else if (ext == "tres" || ext == "theme" || ext == "res") {
					bucket = path.containsn("theme") ? "themes" : "resources";
				}
				Array list = out.get(bucket, Array());
				list.push_back(path);
				out[bucket] = list;
			}
			fn = d->get_next();
		}
	}
	AIGameAssetLibrary::enrich_project_file_buckets(out);
	out["source"] = "dir_access_fallback";
	out["project_name"] = ProjectSettings::get_singleton() ? ProjectSettings::get_singleton()->get_setting("application/config/name", "Unnamed") : "Unnamed";
	return out;
}

Dictionary AIGameArchitectTools::_inspect_node(Node *p_node, bool p_include_children) const {
	Dictionary d;
	if (!p_node) {
		return d;
	}
	d["name"] = p_node->get_name();
	d["type"] = p_node->get_class();
	d["path"] = String(p_node->get_path());
	d["owner"] = p_node->get_owner() ? String(p_node->get_owner()->get_path()) : String();

	Variant script_var = p_node->get_script();
	if (script_var.get_type() != Variant::NIL) {
		Ref<Script> script = script_var;
		if (script.is_valid()) {
			d["script"] = script->get_path();
		}
	}

	Dictionary props;
	List<PropertyInfo> plist;
	p_node->get_property_list(&plist);
	int kept = 0;
	for (const PropertyInfo &pi : plist) {
		if (!(pi.usage & PROPERTY_USAGE_EDITOR)) {
			continue;
		}
		if (pi.name == "script" || pi.name.begins_with("metadata/")) {
			continue;
		}
		// Keep a focused subset so the agent prompt stays within budget.
		const bool interesting = pi.name == "position" || pi.name == "rotation" || pi.name == "scale" ||
				pi.name == "visible" || pi.name == "modulate" || pi.name == "size" ||
				pi.name == "anchors_preset" || pi.name.begins_with("anchor_") || pi.name.begins_with("offset_") ||
				pi.name == "text" || pi.name == "theme" || pi.name == "theme_type_variation" ||
				pi.name == "collision_layer" || pi.name == "collision_mask" ||
				pi.name == "layer" || pi.name == "current" || pi.name == "fov";
		if (!interesting) {
			continue;
		}
		props[pi.name] = p_node->get(pi.name);
		kept++;
		if (kept >= 40) {
			break;
		}
	}
	d["properties"] = props;

	Array signals;
	List<Connection> conns;
	p_node->get_all_signal_connections(&conns);
	for (const Connection &c : conns) {
		Dictionary sd;
		sd["signal"] = String(c.signal.get_name());
		Object *target = c.callable.get_object();
		sd["target"] = target ? String(target->get_class()) : String();
		Node *tn = Object::cast_to<Node>(target);
		if (tn) {
			sd["target_path"] = String(tn->get_path());
		}
		sd["method"] = String(c.callable.get_method());
		signals.push_back(sd);
	}
	d["signals"] = signals;

	if (p_include_children) {
		Array children;
		for (int i = 0; i < p_node->get_child_count(); i++) {
			children.push_back(_inspect_node(p_node->get_child(i), true));
		}
		d["children"] = children;
	}
	return d;
}

Dictionary AIGameArchitectTools::inspect_scene_tree(const String &p_root_path, bool p_include_children) {
	Dictionary out;
#ifdef TOOLS_ENABLED
	if (!EditorNode::get_singleton() || !EditorInterface::get_singleton()) {
		out["ok"] = false;
		out["error"] = "editor_ui_not_available";
		return out;
	}
	Node *root = EditorInterface::get_singleton()->get_edited_scene_root();
	if (!root) {
		out["ok"] = false;
		out["error"] = "no_edited_scene";
		return out;
	}
	Node *target = root;
	if (!p_root_path.is_empty()) {
		target = root->get_node_or_null(NodePath(p_root_path));
		if (!target) {
			out["ok"] = false;
			out["error"] = "node_not_found";
			out["root_path"] = p_root_path;
			return out;
		}
	}
	out["ok"] = true;
	out["scene_file_path"] = root->get_scene_file_path();
	out["tree"] = _inspect_node(target, p_include_children);
#else
	out["ok"] = false;
	out["error"] = "editor_only";
#endif
	return out;
}

void AIGameArchitectTools::_apply_properties(Object *p_obj, const Dictionary &p_props, bool p_is_control, Array &r_ui_violations) const {
	ERR_FAIL_NULL(p_obj);
	Array keys = p_props.keys();
	for (int i = 0; i < keys.size(); i++) {
		const String key = keys[i];
		Variant value = p_props[key];

		if (p_is_control && (key == "position" || key == "global_position")) {
			Dictionary v;
			v["property"] = key;
			v["rule"] = "no_absolute_position";
			v["detail"] = "Rejected absolute Control position. Use anchors_preset / containers.";
			r_ui_violations.push_back(v);
			continue;
		}

		if (key == "anchors_preset" && p_is_control) {
			Control *c = Object::cast_to<Control>(p_obj);
			if (c) {
				c->set_anchors_and_offsets_preset((Control::LayoutPreset)(int)value);
				continue;
			}
		}

		if ((key == "theme" || key == "texture" || key == "icon") && value.get_type() == Variant::STRING) {
			Ref<Resource> res = ResourceLoader::load(value);
			p_obj->set(key, res);
			continue;
		}

		p_obj->set(key, value);
	}
}

Node *AIGameArchitectTools::_create_node_from_dict(const Dictionary &p_desc, Node *p_parent, Node *p_owner, Array &r_ui_violations) const {
	const String type_name = p_desc.get("type", "Node");
	const String node_name = p_desc.get("name", type_name);

	if (!ClassDB::class_exists(type_name) || !ClassDB::can_instantiate(type_name)) {
		Dictionary v;
		v["rule"] = "invalid_type";
		v["type"] = type_name;
		r_ui_violations.push_back(v);
		return nullptr;
	}

	Object *obj = ClassDB::instantiate(type_name);
	Node *node = Object::cast_to<Node>(obj);
	if (!node) {
		memdelete(obj);
		Dictionary v;
		v["rule"] = "not_a_node";
		v["type"] = type_name;
		r_ui_violations.push_back(v);
		return nullptr;
	}
	node->set_name(node_name);

	Control *control = Object::cast_to<Control>(node);
	if (control) {
		// Default to full-rect for root-like Controls unless specified.
		if (!p_desc.has("properties") || !Dictionary(p_desc["properties"]).has("anchors_preset")) {
			if (type_name == "Control" || type_name == "MarginContainer" || type_name == "ColorRect") {
				control->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
			}
		}
		AIGameHUDBuilder::apply_base_theme_to_control(control);
	}

	if (p_desc.has("properties")) {
		_apply_properties(node, p_desc["properties"], control != nullptr, r_ui_violations);
	}

	if (p_parent) {
		p_parent->add_child(node);
		node->set_owner(p_owner ? p_owner : p_parent);
		// MarginContainer children with zero size flags collapse → menus/buttons vanish or pile up.
		if (control && p_parent->is_class("MarginContainer")) {
			if (control->get_h_size_flags() == 0) {
				control->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			}
			if (control->get_v_size_flags() == 0) {
				control->set_v_size_flags(Control::SIZE_EXPAND_FILL);
			}
		}
	}

	if (p_desc.has("script")) {
		const String script_path = p_desc["script"];
		if (!script_path.is_empty() && ResourceLoader::exists(script_path)) {
			Ref<Script> script = ResourceLoader::load(script_path);
			node->set_script(script);
		}
	}

	if (p_desc.has("children")) {
		Array children = p_desc["children"];
		for (int i = 0; i < children.size(); i++) {
			Dictionary child_desc = children[i];
			_create_node_from_dict(child_desc, node, p_owner ? p_owner : node, r_ui_violations);
		}
	}

	return node;
}

Error AIGameArchitectTools::_ensure_parent_dirs(const String &p_path) const {
	const String base = p_path.get_base_dir();
	if (base.is_empty() || base == "res://" || base == "user://") {
		return OK;
	}
	return DirAccess::make_dir_recursive_absolute(base);
}

Dictionary AIGameArchitectTools::create_or_update_scene(const String &p_scene_path, const Dictionary &p_nodes_tree, bool p_save) {
	Dictionary out;
	Array ui_violations;

	if (p_scene_path.is_empty() || p_nodes_tree.is_empty()) {
		out["ok"] = false;
		out["error"] = "missing_args";
		return out;
	}

	// Auto-ensure design system before building UI-heavy scenes.
	ensure_design_system();

	Node *root = _create_node_from_dict(p_nodes_tree, nullptr, nullptr, ui_violations);
	if (!root) {
		out["ok"] = false;
		out["error"] = "failed_to_build_tree";
		out["ui_violations"] = ui_violations;
		return out;
	}
	root->set_owner(root);

	// Re-parent children owners.
	List<Node *> stack;
	stack.push_back(root);
	while (!stack.is_empty()) {
		Node *n = stack.front()->get();
		stack.pop_front();
		for (int i = 0; i < n->get_child_count(); i++) {
			Node *c = n->get_child(i);
			c->set_owner(root);
			stack.push_back(c);
		}
	}

	if (p_save) {
		Error dir_err = _ensure_parent_dirs(p_scene_path);
		if (dir_err != OK && dir_err != ERR_ALREADY_EXISTS) {
			out["ok"] = false;
			out["error"] = "cant_create_dirs";
			memdelete(root);
			return out;
		}
		Ref<PackedScene> packed;
		packed.instantiate();
		Error pack_err = packed->pack(root);
		if (pack_err != OK) {
			out["ok"] = false;
			out["error"] = "pack_failed";
			out["code"] = pack_err;
			memdelete(root);
			return out;
		}
		Error save_err = ResourceSaver::save(packed, p_scene_path);
		if (save_err != OK) {
			out["ok"] = false;
			out["error"] = "save_failed";
			out["code"] = save_err;
			memdelete(root);
			return out;
		}
#ifdef TOOLS_ENABLED
		if (EditorInterface::get_singleton()) {
			EditorInterface::get_singleton()->get_resource_filesystem()->update_file(p_scene_path);
			EditorInterface::get_singleton()->open_scene_from_path(p_scene_path);
		}
#endif
	}

#ifdef TOOLS_ENABLED
	Control *as_control = Object::cast_to<Control>(root);
	if (as_control) {
		Dictionary validation = AIGameHUDBuilder::validate_control_layout(as_control, true);
		out["hud_validation"] = validation;
	} else {
		// HUD roots are CanvasLayer — still validate SafeArea / Content subtree.
		CanvasLayer *layer = Object::cast_to<CanvasLayer>(root);
		if (layer) {
			Control *safe = nullptr;
			for (int i = 0; i < layer->get_child_count(); i++) {
				safe = Object::cast_to<Control>(layer->get_child(i));
				if (safe) {
					break;
				}
			}
			if (safe) {
				Dictionary validation = AIGameHUDBuilder::validate_control_layout(safe, true);
				out["hud_validation"] = validation;
				if (!(bool)validation.get("ok", true)) {
					Array more = validation.get("violations", Array());
					for (int i = 0; i < more.size(); i++) {
						ui_violations.push_back(more[i]);
					}
				}
			} else {
				Dictionary v;
				v["rule"] = "hud_missing_safe_area";
				v["detail"] = "HUD CanvasLayer has no Control/SafeArea child.";
				ui_violations.push_back(v);
			}
		}
	}
#endif

	out["ok"] = ui_violations.is_empty();
	out["scene_path"] = p_scene_path;
	out["root_type"] = root->get_class();
	out["root_name"] = String(root->get_name());
	out["ui_violations"] = ui_violations;

	// Working tree was packed (when saved) or discarded; free either way.
	memdelete(root);
	return out;
}

Dictionary AIGameArchitectTools::write_gdscript(const String &p_script_path, const String &p_code) {
	Dictionary out;
	if (p_script_path.is_empty()) {
		out["ok"] = false;
		out["error"] = "missing_path";
		return out;
	}
	if (!p_script_path.ends_with(".gd")) {
		out["ok"] = false;
		out["error"] = "expected_gd_extension";
		return out;
	}

	Error dir_err = _ensure_parent_dirs(p_script_path);
	if (dir_err != OK && dir_err != ERR_ALREADY_EXISTS) {
		out["ok"] = false;
		out["error"] = "cant_create_dirs";
		return out;
	}

	Ref<FileAccess> f = FileAccess::open(p_script_path, FileAccess::WRITE);
	if (f.is_null()) {
		out["ok"] = false;
		out["error"] = "cant_write";
		return out;
	}
	f->store_string(p_code);
	f.unref();

#ifdef MODULE_GDSCRIPT_ENABLED
	Ref<GDScript> script;
	script.instantiate();
	script->set_path(p_script_path, true);
	script->set_source_code(p_code);
	Error reload_err = script->reload(true);
	out["reload_ok"] = reload_err == OK;
	out["reload_code"] = reload_err;
	if (reload_err == OK) {
		ResourceSaver::save(script, p_script_path);
	} else {
		out["ok"] = false;
		out["error"] = "gdscript_reload_failed";
		out["script_path"] = p_script_path;
		return out;
	}
#else
	out["reload_ok"] = false;
#endif

#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(p_script_path);
	}
#endif

	out["ok"] = true;
	out["script_path"] = p_script_path;
	out["bytes"] = p_code.length();
	return out;
}

Dictionary AIGameArchitectTools::attach_script(const String &p_node_path, const String &p_script_path) {
	Dictionary out;
#ifdef TOOLS_ENABLED
	Node *root = EditorInterface::get_singleton()->get_edited_scene_root();
	if (!root) {
		out["ok"] = false;
		out["error"] = "no_edited_scene";
		return out;
	}
	Node *node = root->get_node_or_null(NodePath(p_node_path));
	if (!node) {
		// Also allow absolute-ish paths from scene root name.
		if (p_node_path == String(root->get_name()) || p_node_path == ".") {
			node = root;
		}
	}
	if (!node) {
		out["ok"] = false;
		out["error"] = "node_not_found";
		out["node_path"] = p_node_path;
		return out;
	}
	if (!ResourceLoader::exists(p_script_path)) {
		out["ok"] = false;
		out["error"] = "script_missing";
		out["script_path"] = p_script_path;
		return out;
	}
	Ref<Script> script = ResourceLoader::load(p_script_path);
	if (script.is_null()) {
		out["ok"] = false;
		out["error"] = "script_load_failed";
		return out;
	}
	node->set_script(script);
	EditorInterface::get_singleton()->mark_scene_as_unsaved();
	out["ok"] = true;
	out["node_path"] = String(node->get_path());
	out["script_path"] = p_script_path;
#else
	out["ok"] = false;
	out["error"] = "editor_only";
#endif
	return out;
}

Dictionary AIGameArchitectTools::read_runtime_errors(int p_limit, bool p_clear) {
	Dictionary out;
	Array errors;
	MutexLock lock(error_mutex);
	const int start = MAX(0, (int)captured_errors.size() - p_limit);
	for (int i = start; i < (int)captured_errors.size(); i++) {
		const CapturedError &e = captured_errors[i];
		Dictionary d;
		d["type"] = e.type;
		d["function"] = e.function;
		d["file"] = e.file;
		d["line"] = e.line;
		d["error"] = e.error;
		d["explanation"] = e.explanation;
		d["ticks_msec"] = e.ticks_msec;
		errors.push_back(d);
	}
	if (p_clear) {
		captured_errors.clear();
	}
	out["ok"] = true;
	out["count"] = errors.size();
	out["errors"] = errors;
	return out;
}

Dictionary AIGameArchitectTools::capture_viewport_preview(const String &p_save_path, bool p_is_3d, int p_viewport_index) {
	Dictionary out;
#ifdef TOOLS_ENABLED
	SubViewport *vp = nullptr;
	if (p_is_3d) {
		vp = EditorInterface::get_singleton()->get_editor_viewport_3d(p_viewport_index);
	} else {
		vp = EditorInterface::get_singleton()->get_editor_viewport_2d();
	}
	if (!vp) {
		out["ok"] = false;
		out["error"] = "viewport_unavailable";
		out["hint"] = "On Android editor, open a 2D/3D scene tab before capturing previews.";
		return out;
	}
	Ref<ViewportTexture> tex = vp->get_texture();
	if (tex.is_null()) {
		out["ok"] = false;
		out["error"] = "texture_unavailable";
		return out;
	}
	Ref<Image> img = tex->get_image();
	if (img.is_null() || img->is_empty()) {
		out["ok"] = false;
		out["error"] = "empty_image";
		return out;
	}

	String save_path = p_save_path;
	if (save_path.is_empty()) {
		save_path = String("res://ai_game_architect/previews/viewport_") + itos(OS::get_singleton()->get_ticks_msec()) + ".png";
	}
	_ensure_parent_dirs(save_path);
	Error err = img->save_png(save_path);
	out["ok"] = err == OK;
	out["path"] = save_path;
	out["width"] = img->get_width();
	out["height"] = img->get_height();
	if (err != OK) {
		out["error"] = "save_png_failed";
		out["code"] = err;
	}
#ifdef TOOLS_ENABLED
	else if (EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(save_path);
	}
#endif
#else
	out["ok"] = false;
	out["error"] = "editor_only";
#endif
	return out;
}

Dictionary AIGameArchitectTools::ensure_design_system() {
	Dictionary out;
	Error err = AIGameThemeFactory::ensure_design_system_on_disk();
	out["ok"] = err == OK || err == ERR_ALREADY_EXISTS;
	out["theme_path"] = AIGameThemeFactory::THEME_PATH;
	out["rules_path"] = AIGameThemeFactory::HUD_RULES_PATH;
	out["code"] = err;
	out["tokens"] = AIGameThemeFactory::get_design_tokens();
#ifdef TOOLS_ENABLED
	if (out["ok"] && EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->scan_changes();
	}
#endif
	return out;
}

Dictionary AIGameArchitectTools::validate_hud(const String &p_node_path) {
	Dictionary out;
#ifdef TOOLS_ENABLED
	Node *root = EditorInterface::get_singleton()->get_edited_scene_root();
	if (!root) {
		out["ok"] = false;
		out["error"] = "no_edited_scene";
		return out;
	}
	Node *node = root;
	if (!p_node_path.is_empty()) {
		node = root->get_node_or_null(NodePath(p_node_path));
		if (!node) {
			out["ok"] = false;
			out["error"] = "node_not_found";
			return out;
		}
	}
	Control *control = Object::cast_to<Control>(node);
	if (!control) {
		// Prefer first Control descendant.
		TypedArray<Node> controls = node->find_children("*", "Control", true, false);
		if (controls.is_empty()) {
			out["ok"] = false;
			out["error"] = "no_control_found";
			return out;
		}
		control = Object::cast_to<Control>(controls[0]);
	}
	out = AIGameHUDBuilder::validate_control_layout(control, true);
	out["node_path"] = String(control->get_path());
#else
	out["ok"] = false;
	out["error"] = "editor_only";
#endif
	return out;
}

Dictionary AIGameArchitectTools::apply_hud_template(const String &p_genre, const String &p_scene_path, bool p_save) {
	ensure_design_system();
	Dictionary tree = AIGameHUDBuilder::get_hud_template_tree(p_genre);
	String path = p_scene_path;
	if (path.is_empty()) {
		path = String("res://ai_game_architect/hud_templates/") + AIGameHUDBuilder::genre_to_string(AIGameHUDBuilder::genre_from_string(p_genre)) + "_hud.tscn";
	}
	Dictionary created = create_or_update_scene(path, tree, p_save);
	created["template_id"] = AIGameHUDBuilder::genre_to_string(AIGameHUDBuilder::genre_from_string(p_genre));
	// Also put the template HUD into the Play scene so buttons are not "side-file only".
	if (p_save) {
		created["merged_into_play"] = _merge_hud_tree_into_scene(_resolve_play_scene_path(), tree);
	}
	Dictionary auto_fix = run_autocorrect_cycle(1);
	created["autocorrect"] = auto_fix;
	return created;
}

Dictionary AIGameArchitectTools::list_hud_templates() {
	Dictionary out;
	out["ok"] = true;
	PackedStringArray ids = AIGameHUDBuilder::list_hud_template_ids();
	Array list;
	for (int i = 0; i < ids.size(); i++) {
		list.push_back(ids[i]);
	}
	out["templates"] = list;
	out["count"] = list.size();
	return out;
}

Dictionary AIGameArchitectTools::refresh_asset_library() {
	Dictionary files = inspect_project_files();
	Dictionary catalog = AIGameAssetLibrary::build_catalog(files);
	Error err = AIGameAssetLibrary::save_catalog(catalog);
	Dictionary out;
	out["ok"] = err == OK || err == ERR_ALREADY_EXISTS;
	out["code"] = err;
	out["path"] = AIGameAssetLibrary::CATALOG_PATH;
	out["count"] = catalog.get("count", 0);
	out["kinds"] = AIGameAssetLibrary::kind_names();
#ifdef TOOLS_ENABLED
	if (out["ok"] && EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(AIGameAssetLibrary::CATALOG_PATH);
	}
#endif
	return out;
}

Dictionary AIGameArchitectTools::list_reusable_assets(const String &p_kind, int p_limit) {
	Dictionary catalog = AIGameAssetLibrary::load_catalog();
	if (!(bool)catalog.get("ok", false)) {
		refresh_asset_library();
	}
	return AIGameAssetLibrary::list_reusable_assets(p_kind, p_limit);
}

Dictionary AIGameArchitectTools::suggest_assets_for_task(const String &p_query, int p_limit) {
	Dictionary catalog = AIGameAssetLibrary::load_catalog();
	if (!(bool)catalog.get("ok", false)) {
		refresh_asset_library();
	}
	return AIGameAssetLibrary::suggest_assets_for_task(p_query, p_limit);
}

Dictionary AIGameArchitectTools::run_autocorrect_cycle(int p_max_passes) {
	return AIGameAutocorrector::run_cycle(Ref<AIGameArchitectTools>(this), p_max_passes);
}

Dictionary AIGameArchitectTools::list_game_templates() {
	Dictionary out;
	out["ok"] = true;
	PackedStringArray ids = AIGameGameScaffolder::list_game_template_ids();
	Array list;
	for (int i = 0; i < ids.size(); i++) {
		list.push_back(AIGameGameScaffolder::describe_template(ids[i]));
	}
	out["templates"] = list;
	out["count"] = list.size();
	out["note"] = "These scaffolds produce playable native mobile starters, not web/canvas toys.";
	return out;
}

Dictionary AIGameArchitectTools::scaffold_mobile_game(const String &p_genre, const String &p_game_title, bool p_set_main_scene) {
	Dictionary out;
	const String genre = AIGameGameScaffolder::normalize_genre(p_genre);
	const String title = p_game_title.strip_edges().is_empty() ? String(AIGameGameScaffolder::describe_template(genre).get("title", "Mobile Game")) : p_game_title.strip_edges();

	Dictionary theme = ensure_design_system();
	Dictionary player_write = write_gdscript("res://scripts/player.gd", AIGameGameScaffolder::player_script_source(genre));
	Dictionary hud_write = write_gdscript("res://scripts/hud_controller.gd", AIGameGameScaffolder::hud_script_source(genre));
	Dictionary enemy_write;
	Dictionary coin_write;
	Dictionary gm_write;
	Dictionary joy_write;
	Array script_validations;
	script_validations.push_back(AIGameAAAAPack::validate_gdscript_source("res://scripts/player.gd", AIGameGameScaffolder::player_script_source(genre)));
	script_validations.push_back(AIGameAAAAPack::validate_gdscript_source("res://scripts/hud_controller.gd", AIGameGameScaffolder::hud_script_source(genre)));
	if (genre == "action_mobile") {
		enemy_write = write_gdscript("res://scripts/enemy.gd", AIGameAAAAPack::action_enemy_script());
		coin_write = write_gdscript("res://scripts/coin.gd", AIGameAAAAPack::action_coin_script());
		gm_write = write_gdscript("res://scripts/game_manager.gd", AIGameAAAAPack::action_game_manager_script());
		joy_write = write_gdscript("res://scripts/virtual_joystick.gd", AIGameAAAAPack::action_joystick_script());
	}
	if (!(bool)player_write.get("ok", false) || !(bool)hud_write.get("ok", false)) {
		out["ok"] = false;
		out["error"] = "script_write_failed";
		out["player"] = player_write;
		out["hud"] = hud_write;
		return out;
	}
	if (genre == "action_mobile") {
		if (!(bool)enemy_write.get("ok", false) || !(bool)coin_write.get("ok", false) || !(bool)gm_write.get("ok", false) || !(bool)joy_write.get("ok", false)) {
			out["ok"] = false;
			out["error"] = "aaaa_pack_script_write_failed";
			out["enemy"] = enemy_write;
			out["coin"] = coin_write;
			out["game_manager"] = gm_write;
			out["joystick"] = joy_write;
			return out;
		}
	}
	for (int i = 0; i < script_validations.size(); i++) {
		Dictionary v = script_validations[i];
		if (!(bool)v.get("ok", false)) {
			out["ok"] = false;
			out["error"] = "gdscript_validation_failed";
			out["validations"] = script_validations;
			return out;
		}
	}

	const String scene_path = "res://scenes/main.tscn";
	Error dir_err = _ensure_parent_dirs(scene_path);
	if (dir_err != OK && dir_err != ERR_ALREADY_EXISTS) {
		out["ok"] = false;
		out["error"] = "cant_create_scene_dir";
		return out;
	}

	const String tscn = AIGameGameScaffolder::build_main_scene_tscn(genre, title);
	Ref<FileAccess> f = FileAccess::open(scene_path, FileAccess::WRITE);
	if (f.is_null()) {
		out["ok"] = false;
		out["error"] = "cant_write_scene";
		return out;
	}
	f->store_string(tscn);
	f.unref();

	if (p_set_main_scene && ProjectSettings::get_singleton()) {
		ProjectSettings::get_singleton()->set_setting("application/config/name", title);
		ProjectSettings::get_singleton()->set_setting("application/run/main_scene", scene_path);
		ProjectSettings::get_singleton()->set_setting("display/window/stretch/mode", "canvas_items");
		ProjectSettings::get_singleton()->set_setting("display/window/stretch/aspect", "expand");
		ProjectSettings::get_singleton()->set_setting("input_devices/pointing/emulate_touch_from_mouse", true);
		ProjectSettings::get_singleton()->set_setting("rendering/renderer/rendering_method", "mobile");
		ProjectSettings::get_singleton()->save();
	}

#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(scene_path);
		EditorInterface::get_singleton()->get_resource_filesystem()->scan_changes();
		EditorInterface::get_singleton()->open_scene_from_path(scene_path);
	}
#endif

	Dictionary auto_fix = run_autocorrect_cycle(2);
	Dictionary quality = AIGameAAAAPack::run_static_quality_gate(genre);
	Dictionary android = configure_android_export();
	out["ok"] = (bool)quality.get("clean", false);
	out["genre"] = genre;
	out["game_title"] = title;
	out["scene_path"] = scene_path;
	Array scripts;
	scripts.push_back("res://scripts/player.gd");
	scripts.push_back("res://scripts/hud_controller.gd");
	if (genre == "action_mobile") {
		scripts.push_back("res://scripts/enemy.gd");
		scripts.push_back("res://scripts/coin.gd");
		scripts.push_back("res://scripts/game_manager.gd");
		scripts.push_back("res://scripts/virtual_joystick.gd");
	}
	out["scripts"] = scripts;
	out["design_system"] = theme;
	out["player_script"] = player_write;
	out["hud_script"] = hud_write;
	out["autocorrect"] = auto_fix;
	out["quality_gate"] = quality;
	out["android_export"] = android;
	out["script_validations"] = script_validations;
	out["template"] = AIGameGameScaffolder::describe_template(genre);
	out["grade"] = quality.get("grade", "UNKNOWN");
	out["next_step"] = "Press Play. Then use Godot Project > Export > Android for a native game APK (engine built-in).";
	if (!(bool)out["ok"]) {
		out["error"] = "quality_gate_failed";
	}
	return out;
}

Dictionary AIGameArchitectTools::run_quality_gate() {
	// Infer genre from main scene tokens when possible.
	String genre = "action_mobile";
	if (FileAccess::exists("res://scenes/main.tscn")) {
		Ref<FileAccess> f = FileAccess::open("res://scenes/main.tscn", FileAccess::READ);
		const String body = f.is_valid() ? f->get_as_text() : String();
		if (body.contains("AttackButton") && body.contains("MPBar")) {
			genre = "rpg_adventure";
		} else if (body.contains("NitroButton") && body.contains("LapLabel")) {
			genre = "racing";
		}
	}
	return AIGameAAAAPack::run_static_quality_gate(genre);
}

Dictionary AIGameArchitectTools::configure_android_export() {
	Dictionary out;
	const String path = "res://export_presets.cfg";
	Ref<FileAccess> f = FileAccess::open(path, FileAccess::WRITE);
	if (f.is_null()) {
		out["ok"] = false;
		out["error"] = "cant_write_export_presets";
		return out;
	}
	f->store_string(AIGameAAAAPack::android_export_presets_snippet());
	f.unref();
	if (ProjectSettings::get_singleton()) {
		ProjectSettings::get_singleton()->set_setting("rendering/renderer/rendering_method", "mobile");
		ProjectSettings::get_singleton()->set_setting("display/window/handheld/orientation", 0); // landscape default kept flexible
		ProjectSettings::get_singleton()->set_setting("input_devices/pointing/emulate_touch_from_mouse", true);
		ProjectSettings::get_singleton()->save();
	}
	out["ok"] = true;
	out["path"] = path;
	out["architectures"] = "arm64-v8a";
	out["note"] = "Godot already exports native game APKs via Project > Export > Android. This preset just pre-fills arm64 + mobile settings.";
	return out;
}

Dictionary AIGameArchitectTools::get_engine_systems_map() {
	return AIGameEngineKnowledge::get_engine_systems_map();
}

Dictionary AIGameArchitectTools::get_engine_api_stats() {
	return AIGameEngineKnowledge::get_engine_api_stats();
}

Dictionary AIGameArchitectTools::find_api_for_intent(const String &p_intent, int p_limit) {
	return AIGameEngineKnowledge::find_api_for_intent(p_intent, p_limit);
}

Dictionary AIGameArchitectTools::search_engine_api(const String &p_query, int p_limit) {
	return AIGameEngineKnowledge::search_engine_api(p_query, p_limit);
}

Dictionary AIGameArchitectTools::describe_engine_class(const String &p_class_name, bool p_include_methods, bool p_include_properties, bool p_include_signals, int p_max_items) {
	return AIGameEngineKnowledge::describe_engine_class(p_class_name, p_include_methods, p_include_properties, p_include_signals, p_max_items);
}

Dictionary AIGameArchitectTools::list_classes_inheriting(const String &p_base_class, int p_limit) {
	return AIGameEngineKnowledge::list_classes_inheriting(p_base_class, p_limit);
}

Dictionary AIGameArchitectTools::suggest_nodes_for_gameplay(const String &p_need, int p_limit) {
	return AIGameEngineKnowledge::suggest_nodes_for_gameplay(p_need, p_limit);
}

bool AIGameArchitectTools::has_hud_reference() const {
	return (bool)hud_reference.get("ok", false) && !String(hud_reference.get("base64", String())).is_empty();
}

Dictionary AIGameArchitectTools::ingest_hud_reference(const String &p_image_path) {
	Dictionary prepared = AIGameHUDBuilder::prepare_reference_image(p_image_path, 1280);
	if ((bool)prepared.get("ok", false)) {
		hud_reference = prepared;
#ifdef TOOLS_ENABLED
		if (EditorInterface::get_singleton()) {
			EditorInterface::get_singleton()->get_resource_filesystem()->update_file(String(prepared.get("path", String())));
		}
#endif
	}
	Dictionary out = prepared;
	// Never echo megabytes of base64 into chat/tool transcripts.
	out.erase("base64");
	out["attached"] = (bool)prepared.get("ok", false);
	return out;
}

Dictionary AIGameArchitectTools::get_hud_reference() const {
	Dictionary out = hud_reference;
	out.erase("base64");
	if (!(bool)out.get("ok", false)) {
		out["ok"] = false;
		out["error"] = "no_reference";
	}
	out["has_inline_payload"] = has_hud_reference();
	return out;
}

Dictionary AIGameArchitectTools::get_hud_reference_for_gemini() const {
	return hud_reference;
}

Dictionary AIGameArchitectTools::clear_hud_reference() {
	hud_reference = Dictionary();
	Dictionary out;
	out["ok"] = true;
	out["cleared"] = true;
	return out;
}

Dictionary AIGameArchitectTools::get_hud_layout_spec_help() const {
	Dictionary out;
	out["ok"] = true;
	out["instructions"] = AIGameHUDBuilder::get_layout_spec_instructions();
	out["clone_workflow"] = AIGameHUDClone::clone_workflow_instructions();
	out["reference"] = get_hud_reference();
	out["recommended_theme"] = AIGameHUDClone::REFERENCE_THEME_PATH;
	out["recommended_mode"] = "measured";
	return out;
}

Dictionary AIGameArchitectTools::extract_hud_skin_from_reference() {
	Dictionary out;
	if (!has_hud_reference()) {
		out["ok"] = false;
		out["error"] = "no_reference";
		return out;
	}
	const String path = hud_reference.get("path", String());
	Dictionary extracted = AIGameHUDClone::extract_skin_from_image(path);
	if (!(bool)extracted.get("ok", false)) {
		return extracted;
	}
	hud_skin = extracted.get("skin", Dictionary());
	Dictionary saved = AIGameHUDClone::save_reference_theme(hud_skin);
#ifdef TOOLS_ENABLED
	if ((bool)saved.get("ok", false) && EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(AIGameHUDClone::REFERENCE_THEME_PATH);
	}
#endif
	out["ok"] = (bool)saved.get("ok", false);
	out["skin"] = hud_skin;
	out["theme_path"] = saved.get("path", String());
	out["save"] = saved;
	out["next_step"] = "Build measured layout_spec with theme_path set to the reference theme, then apply_hud_from_layout_spec.";
	return out;
}

Dictionary AIGameArchitectTools::crop_hud_icons_from_reference(const Array &p_icon_rects) {
	if (!has_hud_reference()) {
		Dictionary out;
		out["ok"] = false;
		out["error"] = "no_reference";
		return out;
	}
	Dictionary cropped = AIGameHUDClone::crop_icons_from_reference(hud_reference.get("path", String()), p_icon_rects);
#ifdef TOOLS_ENABLED
	if ((bool)cropped.get("ok", false) && EditorInterface::get_singleton()) {
		Array icons = cropped.get("icons", Array());
		for (int i = 0; i < icons.size(); i++) {
			Dictionary it = icons[i];
			EditorInterface::get_singleton()->get_resource_filesystem()->update_file(String(it.get("path", "")));
		}
	}
#endif
	return cropped;
}

Dictionary AIGameArchitectTools::compare_hud_to_reference(const String &p_preview_path, float p_pass_threshold) {
	Dictionary out;
	if (!has_hud_reference()) {
		out["ok"] = false;
		out["error"] = "no_reference";
		return out;
	}
	String preview = p_preview_path;
	if (preview.is_empty()) {
		Dictionary cap = capture_viewport_preview(AIGameHUDClone::LAST_PREVIEW_PATH, false, 0);
		if (!(bool)cap.get("ok", false)) {
			out["ok"] = false;
			out["error"] = "preview_capture_failed";
			out["capture"] = cap;
			out["hint"] = "Open the HUD scene in the 2D editor (or Play once) so the viewport has pixels, then retry.";
			return out;
		}
		preview = cap.get("path", String(AIGameHUDClone::LAST_PREVIEW_PATH));
	}
	last_hud_preview_path = preview;
	Dictionary cmp = AIGameHUDClone::compare_images(hud_reference.get("path", String()), preview, p_pass_threshold);
	last_compare = cmp;
	cmp["clone_workflow"] = AIGameHUDClone::clone_workflow_instructions();
	if (!(bool)cmp.get("passed", false)) {
		cmp["refine"] = "Send measured layout_spec deltas (move/resize rects, recolor via extract_hud_skin_from_reference) then re-apply and compare again.";
	}
	return cmp;
}

Dictionary AIGameArchitectTools::get_hud_clone_status() const {
	Dictionary out;
	out["ok"] = true;
	out["reference"] = get_hud_reference();
	out["has_skin"] = !hud_skin.is_empty();
	out["skin"] = hud_skin;
	out["last_compare"] = last_compare;
	out["last_preview_path"] = last_hud_preview_path;
	out["theme_path"] = AIGameHUDClone::REFERENCE_THEME_PATH;
	out["workflow"] = AIGameHUDClone::clone_workflow_instructions();
	return out;
}

Dictionary AIGameArchitectTools::prepare_hud_clone_feedback_images() const {
	Dictionary out;
	Array images;
	if (has_hud_reference()) {
		Dictionary ref = AIGameHUDClone::encode_image_for_gemini(hud_reference.get("path", String()), 1024);
		if ((bool)ref.get("ok", false)) {
			ref["role_label"] = "reference";
			images.push_back(ref);
		}
	}
	if (!last_hud_preview_path.is_empty() && FileAccess::exists(last_hud_preview_path)) {
		Dictionary prev = AIGameHUDClone::encode_image_for_gemini(last_hud_preview_path, 1024);
		if ((bool)prev.get("ok", false)) {
			prev["role_label"] = "preview";
			images.push_back(prev);
		}
	}
	if (FileAccess::exists(AIGameHUDClone::DIFF_PATH)) {
		Dictionary diff = AIGameHUDClone::encode_image_for_gemini(AIGameHUDClone::DIFF_PATH, 1024);
		if ((bool)diff.get("ok", false)) {
			diff["role_label"] = "diff_heatmap";
			images.push_back(diff);
		}
	}
	out["ok"] = !images.is_empty();
	out["images"] = images;
	out["count"] = images.size();
	out["last_compare"] = last_compare;
	return out;
}

String AIGameArchitectTools::get_last_hud_preview_path() const {
	return last_hud_preview_path;
}

static Dictionary _slim_github_import_for_tool(const Dictionary &p_full) {
	Dictionary slim = p_full;
	if (slim.has("analysis")) {
		Dictionary analysis = slim["analysis"];
		Array samples = analysis.get("source_samples", Array());
		Array slim_samples;
		for (int i = 0; i < samples.size() && i < 8; i++) {
			Dictionary s = samples[i];
			Dictionary ss;
			ss["path"] = s.get("path", String());
			ss["chars"] = String(s.get("text", String())).length();
			slim_samples.push_back(ss);
		}
		analysis["source_samples"] = slim_samples;
		analysis["readme"] = String(analysis.get("readme", String())).left(1200);
		analysis["package_json"] = String(analysis.get("package_json", String())).left(800);
		slim["analysis"] = analysis;
	}
	// Full rebuild prompt stays in last_github_import; avoid flooding the tool transcript.
	slim["rebuild_prompt_chars"] = String(p_full.get("rebuild_prompt", String())).length();
	slim.erase("rebuild_prompt");
	return slim;
}

Dictionary AIGameArchitectTools::import_github_project(const String &p_url, const String &p_branch) {
	Dictionary result = AIGameGitHubImport::import_github_project(p_url, p_branch);
	last_github_import = result;
#ifdef TOOLS_ENABLED
	if ((bool)result.get("ok", false) && EditorInterface::get_singleton()) {
		Dictionary assets = result.get("assets", Dictionary());
		Array copied = assets.get("copied", Array());
		for (int i = 0; i < copied.size(); i++) {
			Dictionary c = copied[i];
			EditorInterface::get_singleton()->get_resource_filesystem()->update_file(String(c.get("to", "")));
		}
	}
#endif
	return _slim_github_import_for_tool(result);
}

Dictionary AIGameArchitectTools::get_last_github_import() const {
	if (last_github_import.is_empty()) {
		Dictionary out;
		out["ok"] = false;
		out["error"] = "no_import";
		return out;
	}
	return _slim_github_import_for_tool(last_github_import);
}

Dictionary AIGameArchitectTools::analyze_local_project_dir(const String &p_dir) {
	Dictionary analysis = AIGameGitHubImport::analyze_project_dir(p_dir);
	if (!(bool)analysis.get("ok", false)) {
		return analysis;
	}
	Dictionary assets = AIGameGitHubImport::copy_usable_assets(p_dir);
	Dictionary wrapped;
	wrapped["ok"] = true;
	wrapped["method"] = "local_dir";
	wrapped["local_dir"] = p_dir;
	wrapped["repo"] = String(p_dir).get_file();
	wrapped["https"] = "";
	wrapped["analysis"] = analysis;
	wrapped["assets"] = assets;
	wrapped["rebuild_prompt"] = AIGameGitHubImport::build_native_rebuild_prompt(wrapped);
	last_github_import = wrapped;
#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton()) {
		Array copied = assets.get("copied", Array());
		for (int i = 0; i < copied.size(); i++) {
			Dictionary c = copied[i];
			EditorInterface::get_singleton()->get_resource_filesystem()->update_file(String(c.get("to", "")));
		}
	}
#endif
	return _slim_github_import_for_tool(wrapped);
}

String AIGameArchitectTools::get_github_rebuild_prompt() const {
	return String(last_github_import.get("rebuild_prompt", String()));
}

Dictionary AIGameArchitectTools::scaffold_3d_world(const String &p_title, bool p_set_main_scene) {
	Dictionary out;
	ensure_design_system();
	Dictionary pack = AIGameWorld3D::scaffold_open_world_3d(p_title);
	Dictionary scripts = pack.get("scripts", Dictionary());
	Array written;
	Array keys = scripts.keys();
	for (int i = 0; i < keys.size(); i++) {
		const String path = keys[i];
		Dictionary w = write_gdscript(path, scripts[path]);
		written.push_back(w);
	}
	const String scene_path = pack.get("main_scene_path", String("res://scenes/main_3d.tscn"));
	_ensure_parent_dirs(scene_path);
	Ref<FileAccess> f = FileAccess::open(scene_path, FileAccess::WRITE);
	if (f.is_null()) {
		out["ok"] = false;
		out["error"] = "scene_write_failed";
		return out;
	}
	f->store_string(pack.get("main_scene_tscn", String()));
#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(scene_path);
		EditorInterface::get_singleton()->open_scene_from_path(scene_path);
	}
#endif
	if (p_set_main_scene) {
		ProjectSettings::get_singleton()->set_setting("application/run/main_scene", scene_path);
		ProjectSettings::get_singleton()->set_setting("rendering/renderer/rendering_method", "mobile");
		ProjectSettings::get_singleton()->save();
	}
	// Auto-apply any obvious assets already in the project.
	Dictionary assets = apply_user_assets("terrain textures menu music", "res://assets");
	Dictionary lighting = improve_world_lighting("cinematic");
	out["ok"] = true;
	out["scene_path"] = scene_path;
	out["scripts"] = written;
	out["assets"] = assets;
	out["lighting"] = lighting;
	out["pack"] = pack;
	out["next"] = "Press Play. Ask to apply textures from assets/, change lighting mood, or extend the character system.";
	return out;
}

Dictionary AIGameArchitectTools::apply_user_assets(const String &p_intent, const String &p_folder_hint) {
	Dictionary files = inspect_project_files();
	Dictionary plan = AIGameWorld3D::apply_assets_by_intent(p_intent, files, p_folder_hint);
	if (!(bool)plan.get("ok", false)) {
		return plan;
	}
	// Materialize: write a small bootstrap script the scene can call, and patch director defaults when possible.
	Array actions = plan.get("actions", Array());
	String bootstrap;
	bootstrap += "extends Node\nclass_name AGAAssetApplyBootstrap\nfunc _ready() -> void:\n";
	bool any = false;
	for (int i = 0; i < actions.size(); i++) {
		Dictionary a = actions[i];
		const String action = a.get("action", String());
		if (action == "apply_terrain_textures") {
			const String albedo = a.get("albedo", String());
			const String normal = a.get("normal", String());
			if (!albedo.is_empty()) {
				bootstrap += vformat("\tvar d := get_node_or_null(\"/root/Main/GameDirector\")\n\tif d: d.apply_terrain_textures(\"%s\", \"%s\")\n", albedo, normal);
				any = true;
			}
		} else if (action == "apply_menu_music") {
			const String track = a.get("path", String());
			if (!track.is_empty()) {
				bootstrap += vformat("\tvar m := get_node_or_null(\"/root/Main/MenuMusic\")\n\tif m: m.apply_track(\"%s\")\n", track);
				any = true;
			}
		} else if (action == "improve_lighting") {
			bootstrap += "\tvar d2 := get_node_or_null(\"/root/Main/GameDirector\")\n\tif d2: d2.set_lighting_mood(\"cinematic\")\n";
			any = true;
		}
	}
	if (any) {
		write_gdscript("res://scripts/apply_assets_bootstrap.gd", bootstrap);
		plan["bootstrap"] = "res://scripts/apply_assets_bootstrap.gd";
		plan["note"] = "Bootstrap written. Attach to Main or call methods from GameDirector after Play. Prefer live tool iteration.";
	}
	plan["refresh"] = refresh_asset_library();
	return plan;
}

Dictionary AIGameArchitectTools::improve_world_lighting(const String &p_mood) {
	Dictionary preset = AIGameWorld3D::improve_lighting_preset(p_mood);
	// Ensure director script exists so mood calls work after scaffold.
	if (!FileAccess::exists("res://scripts/game_director.gd")) {
		write_gdscript("res://scripts/game_director.gd", AIGameWorld3D::game_director_script());
	}
	preset["applied_via"] = "GameDirector.set_lighting_mood — run after scaffold_3d_world / with Main open";
	return preset;
}

Dictionary AIGameArchitectTools::scaffold_character_system(const String &p_notes) {
	Dictionary out;
	Dictionary player = write_gdscript("res://scripts/player_3d.gd", AIGameWorld3D::player_controller_script());
	Dictionary cam = write_gdscript("res://scripts/camera_follow.gd", AIGameWorld3D::camera_follow_script());
	out["ok"] = (bool)player.get("ok", false);
	out["player"] = player;
	out["camera"] = cam;
	out["notes"] = p_notes;
	out["contract"] = "WASD/arrows move, mouse look, Shift sprint, Space jump, Esc free cursor. Extend with describe_engine_class-backed combat/inventory as requested.";
	return out;
}

String AIGameArchitectTools::_resolve_play_scene_path() const {
	String main = ProjectSettings::get_singleton()->get_setting("application/run/main_scene", String());
	if (!main.is_empty() && (FileAccess::exists(main) || ResourceLoader::exists(main))) {
		return main;
	}
	if (FileAccess::exists("res://scenes/main.tscn") || ResourceLoader::exists("res://scenes/main.tscn")) {
		return "res://scenes/main.tscn";
	}
	if (FileAccess::exists("res://scenes/main_3d.tscn") || ResourceLoader::exists("res://scenes/main_3d.tscn")) {
		return "res://scenes/main_3d.tscn";
	}
	return "res://scenes/main.tscn";
}

Dictionary AIGameArchitectTools::_merge_hud_tree_into_scene(const String &p_scene_path, const Dictionary &p_hud_tree) {
	Dictionary out;
	Array ui_violations;
	ensure_design_system();
	_ensure_parent_dirs(p_scene_path);

	Node *scene_root = nullptr;
	bool created_fresh = false;
	if (ResourceLoader::exists(p_scene_path)) {
		Ref<PackedScene> packed = ResourceLoader::load(p_scene_path);
		if (packed.is_valid()) {
			scene_root = packed->instantiate();
		}
	}
	if (!scene_root) {
		scene_root = memnew(Node);
		scene_root->set_name("Main");
		created_fresh = true;
	}

	// Remove existing HUD / UI CanvasLayers so Play shows the rebuilt menu, not the old broken one.
	Vector<Node *> to_remove;
	for (int i = 0; i < scene_root->get_child_count(); i++) {
		Node *child = scene_root->get_child(i);
		CanvasLayer *layer = Object::cast_to<CanvasLayer>(child);
		if (!layer) {
			continue;
		}
		const String n = String(layer->get_name()).to_lower();
		if (n == "hud" || n == "ui" || n.contains("hud") || n.contains("menu")) {
			to_remove.push_back(child);
		}
	}
	for (Node *n : to_remove) {
		scene_root->remove_child(n);
		memdelete(n);
	}

	Node *hud = _create_node_from_dict(p_hud_tree, scene_root, scene_root, ui_violations);
	if (!hud) {
		out["ok"] = false;
		out["error"] = "hud_build_failed";
		out["ui_violations"] = ui_violations;
		memdelete(scene_root);
		return out;
	}

	List<Node *> stack;
	stack.push_back(scene_root);
	while (!stack.is_empty()) {
		Node *n = stack.front()->get();
		stack.pop_front();
		n->set_owner(scene_root);
		for (int i = 0; i < n->get_child_count(); i++) {
			stack.push_back(n->get_child(i));
		}
	}

	Ref<PackedScene> save_packed;
	save_packed.instantiate();
	Error pack_err = save_packed->pack(scene_root);
	if (pack_err != OK) {
		out["ok"] = false;
		out["error"] = "pack_failed";
		memdelete(scene_root);
		return out;
	}
	Error save_err = ResourceSaver::save(save_packed, p_scene_path);
	memdelete(scene_root);
	if (save_err != OK) {
		out["ok"] = false;
		out["error"] = "save_failed";
		return out;
	}
#ifdef TOOLS_ENABLED
	if (EditorInterface::get_singleton()) {
		EditorInterface::get_singleton()->get_resource_filesystem()->update_file(p_scene_path);
		EditorInterface::get_singleton()->open_scene_from_path(p_scene_path);
	}
#endif
	out["ok"] = ui_violations.is_empty();
	out["scene_path"] = p_scene_path;
	out["created_fresh"] = created_fresh;
	out["removed_old_hud_layers"] = to_remove.size();
	out["ui_violations"] = ui_violations;
	out["note"] = "HUD merged into the Play main scene — pressing Play now shows this layout.";
	return out;
}

Dictionary AIGameArchitectTools::merge_hud_into_play_scene(const Dictionary &p_hud_tree, const String &p_scene_path) {
	String path = p_scene_path;
	if (path.is_empty()) {
		path = _resolve_play_scene_path();
	}
	return _merge_hud_tree_into_scene(path, p_hud_tree);
}

Dictionary AIGameArchitectTools::apply_hud_from_layout_spec(const Dictionary &p_layout_spec, const String &p_scene_path, bool p_save) {
	ensure_design_system();
	Dictionary spec = p_layout_spec;
	if (!spec.has("theme_path") && FileAccess::exists(AIGameHUDClone::REFERENCE_THEME_PATH)) {
		spec["theme_path"] = AIGameHUDClone::REFERENCE_THEME_PATH;
	}
	if (!spec.has("mode") && spec.has("items")) {
		spec["mode"] = "measured";
	}
	Dictionary tree = AIGameHUDBuilder::build_tree_from_layout_spec(spec);

	// Always keep a side copy for compare_hud_to_reference.
	const String side_path = "res://scenes/hud_from_reference.tscn";
	Dictionary side = create_or_update_scene(side_path, tree, p_save);

	// CRITICAL: also merge into the scene Play actually runs. Previously the clone
	// lived only in hud_from_reference.tscn while Play used scaffold main.tscn →
	// menus/buttons looked completely wrong in-game.
	String play_path = p_scene_path;
	if (play_path.is_empty() || play_path == side_path) {
		play_path = _resolve_play_scene_path();
	}
	Dictionary merged = Dictionary();
	if (p_save) {
		merged = _merge_hud_tree_into_scene(play_path, tree);
	}

	Dictionary created = side;
	created["ok"] = (bool)side.get("ok", false) && (p_save ? (bool)merged.get("ok", false) : true);
	created["layout_title"] = spec.get("title", String());
	created["mode"] = spec.get("mode", String());
	created["theme_path"] = spec.get("theme_path", String());
	created["from_reference"] = get_hud_reference();
	created["side_scene"] = side_path;
	created["play_scene"] = play_path;
	created["merged_into_play"] = merged;
	// Autocorrect on the play scene (now measured-aware — will not inflate margins).
	Dictionary auto_fix = run_autocorrect_cycle(1);
	created["autocorrect"] = auto_fix;
	created["next_step"] = "Press Play — HUD is in the main scene. Then compare_hud_to_reference; if failed, refine measured rects (diff heatmap) and re-apply.";
	created["studio_rules"] = AIGameAAAAPack::studio_hud_rules_text();
	created["clone_workflow"] = AIGameHUDClone::clone_workflow_instructions();
	return created;
}

void AIGameArchitectTools::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_tool_schemas"), &AIGameArchitectTools::get_tool_schemas);
	ClassDB::bind_method(D_METHOD("call_tool", "name", "args"), &AIGameArchitectTools::call_tool);
	ClassDB::bind_method(D_METHOD("inspect_project_files"), &AIGameArchitectTools::inspect_project_files);
	ClassDB::bind_method(D_METHOD("inspect_scene_tree", "root_path", "include_children"), &AIGameArchitectTools::inspect_scene_tree, DEFVAL(String()), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("create_or_update_scene", "scene_path", "nodes_tree", "save"), &AIGameArchitectTools::create_or_update_scene, DEFVAL(true));
	ClassDB::bind_method(D_METHOD("write_gdscript", "script_path", "code"), &AIGameArchitectTools::write_gdscript);
	ClassDB::bind_method(D_METHOD("attach_script", "node_path", "script_path"), &AIGameArchitectTools::attach_script);
	ClassDB::bind_method(D_METHOD("read_runtime_errors", "limit", "clear"), &AIGameArchitectTools::read_runtime_errors, DEFVAL(50), DEFVAL(false));
	ClassDB::bind_method(D_METHOD("capture_viewport_preview", "save_path", "is_3d", "viewport_index"), &AIGameArchitectTools::capture_viewport_preview, DEFVAL(String()), DEFVAL(false), DEFVAL(0));
	ClassDB::bind_method(D_METHOD("ensure_design_system"), &AIGameArchitectTools::ensure_design_system);
	ClassDB::bind_method(D_METHOD("validate_hud", "node_path"), &AIGameArchitectTools::validate_hud, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("apply_hud_template", "genre", "scene_path", "save"), &AIGameArchitectTools::apply_hud_template, DEFVAL(String()), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("list_hud_templates"), &AIGameArchitectTools::list_hud_templates);
	ClassDB::bind_method(D_METHOD("refresh_asset_library"), &AIGameArchitectTools::refresh_asset_library);
	ClassDB::bind_method(D_METHOD("list_reusable_assets", "kind", "limit"), &AIGameArchitectTools::list_reusable_assets, DEFVAL(String()), DEFVAL(50));
	ClassDB::bind_method(D_METHOD("suggest_assets_for_task", "query", "limit"), &AIGameArchitectTools::suggest_assets_for_task, DEFVAL(12));
	ClassDB::bind_method(D_METHOD("run_autocorrect_cycle", "max_passes"), &AIGameArchitectTools::run_autocorrect_cycle, DEFVAL(2));
	ClassDB::bind_method(D_METHOD("scaffold_mobile_game", "genre", "game_title", "set_main_scene"), &AIGameArchitectTools::scaffold_mobile_game, DEFVAL("action_mobile"), DEFVAL(String()), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("list_game_templates"), &AIGameArchitectTools::list_game_templates);
	ClassDB::bind_method(D_METHOD("run_quality_gate"), &AIGameArchitectTools::run_quality_gate);
	ClassDB::bind_method(D_METHOD("configure_android_export"), &AIGameArchitectTools::configure_android_export);
	ClassDB::bind_method(D_METHOD("get_engine_systems_map"), &AIGameArchitectTools::get_engine_systems_map);
	ClassDB::bind_method(D_METHOD("get_engine_api_stats"), &AIGameArchitectTools::get_engine_api_stats);
	ClassDB::bind_method(D_METHOD("find_api_for_intent", "intent", "limit"), &AIGameArchitectTools::find_api_for_intent, DEFVAL(20));
	ClassDB::bind_method(D_METHOD("search_engine_api", "query", "limit"), &AIGameArchitectTools::search_engine_api, DEFVAL(25));
	ClassDB::bind_method(D_METHOD("describe_engine_class", "class_name", "include_methods", "include_properties", "include_signals", "max_items"), &AIGameArchitectTools::describe_engine_class, DEFVAL(true), DEFVAL(true), DEFVAL(true), DEFVAL(80));
	ClassDB::bind_method(D_METHOD("list_classes_inheriting", "base_class", "limit"), &AIGameArchitectTools::list_classes_inheriting, DEFVAL(80));
	ClassDB::bind_method(D_METHOD("suggest_nodes_for_gameplay", "need", "limit"), &AIGameArchitectTools::suggest_nodes_for_gameplay, DEFVAL(20));
	ClassDB::bind_method(D_METHOD("ingest_hud_reference", "image_path"), &AIGameArchitectTools::ingest_hud_reference);
	ClassDB::bind_method(D_METHOD("get_hud_reference"), &AIGameArchitectTools::get_hud_reference);
	ClassDB::bind_method(D_METHOD("get_hud_reference_for_gemini"), &AIGameArchitectTools::get_hud_reference_for_gemini);
	ClassDB::bind_method(D_METHOD("clear_hud_reference"), &AIGameArchitectTools::clear_hud_reference);
	ClassDB::bind_method(D_METHOD("apply_hud_from_layout_spec", "layout_spec", "scene_path", "save"), &AIGameArchitectTools::apply_hud_from_layout_spec, DEFVAL(String()), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("merge_hud_into_play_scene", "hud_tree", "scene_path"), &AIGameArchitectTools::merge_hud_into_play_scene, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("get_hud_layout_spec_help"), &AIGameArchitectTools::get_hud_layout_spec_help);
	ClassDB::bind_method(D_METHOD("has_hud_reference"), &AIGameArchitectTools::has_hud_reference);
	ClassDB::bind_method(D_METHOD("extract_hud_skin_from_reference"), &AIGameArchitectTools::extract_hud_skin_from_reference);
	ClassDB::bind_method(D_METHOD("crop_hud_icons_from_reference", "icon_rects"), &AIGameArchitectTools::crop_hud_icons_from_reference);
	ClassDB::bind_method(D_METHOD("compare_hud_to_reference", "preview_path", "pass_threshold"), &AIGameArchitectTools::compare_hud_to_reference, DEFVAL(String()), DEFVAL(0.82));
	ClassDB::bind_method(D_METHOD("get_hud_clone_status"), &AIGameArchitectTools::get_hud_clone_status);
	ClassDB::bind_method(D_METHOD("prepare_hud_clone_feedback_images"), &AIGameArchitectTools::prepare_hud_clone_feedback_images);
	ClassDB::bind_method(D_METHOD("get_last_hud_preview_path"), &AIGameArchitectTools::get_last_hud_preview_path);
	ClassDB::bind_method(D_METHOD("import_github_project", "url", "branch"), &AIGameArchitectTools::import_github_project, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("get_last_github_import"), &AIGameArchitectTools::get_last_github_import);
	ClassDB::bind_method(D_METHOD("analyze_local_project_dir", "dir"), &AIGameArchitectTools::analyze_local_project_dir);
	ClassDB::bind_method(D_METHOD("get_github_rebuild_prompt"), &AIGameArchitectTools::get_github_rebuild_prompt);
	ClassDB::bind_method(D_METHOD("scaffold_3d_world", "title", "set_main_scene"), &AIGameArchitectTools::scaffold_3d_world, DEFVAL(String()), DEFVAL(true));
	ClassDB::bind_method(D_METHOD("apply_user_assets", "intent", "folder_hint"), &AIGameArchitectTools::apply_user_assets, DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("improve_world_lighting", "mood"), &AIGameArchitectTools::improve_world_lighting, DEFVAL("cinematic"));
	ClassDB::bind_method(D_METHOD("scaffold_character_system", "notes"), &AIGameArchitectTools::scaffold_character_system, DEFVAL(String()));
}
