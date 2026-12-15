/**************************************************************************/
/*  ai_game_architect_tools.h                                             */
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

#include "core/error/error_macros.h"
#include "core/object/ref_counted.h"
#include "core/templates/local_vector.h"
#include "core/variant/dictionary.h"

class Node;
class Control;

// Structured tool-calling surface for the autonomous game architect agent.
class AIGameArchitectTools : public RefCounted {
	GDCLASS(AIGameArchitectTools, RefCounted);

public:
	struct CapturedError {
		String function;
		String file;
		int line = 0;
		String error;
		String explanation;
		String type;
		uint64_t ticks_msec = 0;
	};

private:
	static ErrorHandlerList error_handler;
	static bool error_handler_installed;
	static LocalVector<CapturedError> captured_errors;
	static Mutex error_mutex;

	static void _error_handler_cb(void *p_self, const char *p_func, const char *p_file, int p_line, const char *p_error, const char *p_errorexp, bool p_editor_notify, ErrorHandlerType p_type);

	Dictionary _inspect_node(Node *p_node, bool p_include_children) const;
	Node *_create_node_from_dict(const Dictionary &p_desc, Node *p_parent, Node *p_owner, Array &r_ui_violations) const;
	void _apply_properties(Object *p_obj, const Dictionary &p_props, bool p_is_control, Array &r_ui_violations) const;
#ifdef TOOLS_ENABLED
	void _collect_filesystem(class EditorFileSystemDirectory *p_dir, Dictionary &r_out) const;
#endif
	Error _ensure_parent_dirs(const String &p_path) const;
	String _resolve_play_scene_path() const;
	Dictionary _merge_hud_tree_into_scene(const String &p_scene_path, const Dictionary &p_hud_tree);

protected:
	static void _bind_methods();

public:
	static void initialize_error_capture();
	static void finalize_error_capture();

	Dictionary get_tool_schemas() const;
	Dictionary call_tool(const String &p_name, const Dictionary &p_args);

	Dictionary inspect_project_files();
	Dictionary inspect_scene_tree(const String &p_root_path = String(), bool p_include_children = true);
	Dictionary create_or_update_scene(const String &p_scene_path, const Dictionary &p_nodes_tree, bool p_save = true);
	Dictionary write_gdscript(const String &p_script_path, const String &p_code);
	Dictionary attach_script(const String &p_node_path, const String &p_script_path);
	Dictionary read_runtime_errors(int p_limit = 50, bool p_clear = false);
	Dictionary capture_viewport_preview(const String &p_save_path = String(), bool p_is_3d = false, int p_viewport_index = 0);
	Dictionary ensure_design_system();
	Dictionary validate_hud(const String &p_node_path = String());
	Dictionary apply_hud_template(const String &p_genre, const String &p_scene_path = String(), bool p_save = true);
	Dictionary list_hud_templates();
	Dictionary refresh_asset_library();
	Dictionary list_reusable_assets(const String &p_kind = String(), int p_limit = 50);
	Dictionary suggest_assets_for_task(const String &p_query, int p_limit = 12);
	Dictionary run_autocorrect_cycle(int p_max_passes = 2);
	Dictionary scaffold_mobile_game(const String &p_genre = "action_mobile", const String &p_game_title = String(), bool p_set_main_scene = true);
	Dictionary list_game_templates();
	Dictionary run_quality_gate();
	Dictionary configure_android_export();
	Dictionary get_engine_systems_map();
	Dictionary get_engine_api_stats();
	Dictionary find_api_for_intent(const String &p_intent, int p_limit = 20);
	Dictionary search_engine_api(const String &p_query, int p_limit = 25);
	Dictionary describe_engine_class(const String &p_class_name, bool p_include_methods = true, bool p_include_properties = true, bool p_include_signals = true, int p_max_items = 80);
	Dictionary list_classes_inheriting(const String &p_base_class, int p_limit = 80);
	Dictionary suggest_nodes_for_gameplay(const String &p_need, int p_limit = 20);

	Dictionary ingest_hud_reference(const String &p_image_path);
	Dictionary get_hud_reference() const; // metadata only (no base64) for tool results
	Dictionary get_hud_reference_for_gemini() const; // includes base64 inline_data payload
	Dictionary clear_hud_reference();
	Dictionary apply_hud_from_layout_spec(const Dictionary &p_layout_spec, const String &p_scene_path = String(), bool p_save = true);
	Dictionary merge_hud_into_play_scene(const Dictionary &p_hud_tree, const String &p_scene_path = String());
	Dictionary get_hud_layout_spec_help() const;
	bool has_hud_reference() const;
	Dictionary extract_hud_skin_from_reference();
	Dictionary crop_hud_icons_from_reference(const Array &p_icon_rects);
	Dictionary compare_hud_to_reference(const String &p_preview_path = String(), float p_pass_threshold = 0.82f);
	Dictionary get_hud_clone_status() const;
	Dictionary prepare_hud_clone_feedback_images() const; // encode ref+preview(+diff) for multimodal refine
	String get_last_hud_preview_path() const;

	Dictionary import_github_project(const String &p_url, const String &p_branch = String());
	Dictionary get_last_github_import() const;
	Dictionary analyze_local_project_dir(const String &p_dir);
	String get_github_rebuild_prompt() const;

	Dictionary scaffold_3d_world(const String &p_title = String(), bool p_set_main_scene = true);
	Dictionary apply_user_assets(const String &p_intent, const String &p_folder_hint = String());
	Dictionary improve_world_lighting(const String &p_mood = "cinematic");
	Dictionary scaffold_character_system(const String &p_notes = String());

	AIGameArchitectTools();
	~AIGameArchitectTools();

private:
	Dictionary hud_reference; // session-scoped vision reference {ok,path,mime,base64,width,height,...}
	Dictionary hud_skin;
	Dictionary last_compare;
	String last_hud_preview_path;
	Dictionary last_github_import;
};
