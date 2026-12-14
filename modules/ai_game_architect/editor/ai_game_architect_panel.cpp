/**************************************************************************/
/*  ai_game_architect_panel.cpp                                           */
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

#include "ai_game_architect_panel.h"

#include "core/io/json.h"
#include "core/object/callable_mp.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/rich_text_label.h"
#include "scene/gui/box_container.h"
#include "scene/gui/text_edit.h"
#include "scene/scene_string_names.h"

void AIGameArchitectPanel::_append_log(const String &p_text) {
	ERR_FAIL_NULL(log_label);
	log_label->append_text(p_text + "\n");
}

void AIGameArchitectPanel::_on_ensure_theme_pressed() {
	Dictionary res = tools->ensure_design_system();
	_append_log("[ensure_design_system] " + JSON::stringify(res));
}

void AIGameArchitectPanel::_on_inspect_pressed() {
	Dictionary files = tools->inspect_project_files();
	Dictionary tree = tools->inspect_scene_tree();
	_append_log("[inspect_project_files] scripts=" + itos(Array(files.get("scripts", Array())).size()) +
			" scenes=" + itos(Array(files.get("scenes", Array())).size()));
	_append_log("[inspect_scene_tree] " + JSON::stringify(tree.get("ok", false)));
}

void AIGameArchitectPanel::_on_start_pressed() {
	orchestrator->set_api_key(api_key_edit->get_text().strip_edges());
	orchestrator->set_model_name(model_edit->get_text().strip_edges());
	Dictionary res = orchestrator->start_run(brief_edit->get_text());
	_append_log("[start_run] " + JSON::stringify(res));
}

void AIGameArchitectPanel::_on_step_pressed() {
	Dictionary res = orchestrator->step_once();
	_append_log("[step_once] " + JSON::stringify(res));
}

void AIGameArchitectPanel::_on_stop_pressed() {
	orchestrator->stop_run();
	_append_log("[stop_run] stopped");
}

void AIGameArchitectPanel::_notification(int p_what) {
	if (p_what == NOTIFICATION_THEME_CHANGED || p_what == NOTIFICATION_ENTER_TREE) {
		// Keep touch-friendly minimum sizes.
		if (btn_start) {
			btn_start->set_custom_minimum_size(Size2(0, 48));
		}
		if (btn_step) {
			btn_step->set_custom_minimum_size(Size2(0, 48));
		}
		if (btn_stop) {
			btn_stop->set_custom_minimum_size(Size2(0, 48));
		}
		if (btn_ensure_theme) {
			btn_ensure_theme->set_custom_minimum_size(Size2(0, 44));
		}
		if (btn_inspect) {
			btn_inspect->set_custom_minimum_size(Size2(0, 44));
		}
	}
}

void AIGameArchitectPanel::_bind_methods() {
}

AIGameArchitectPanel::AIGameArchitectPanel() {
	set_title(TTRC("AI Game Architect"));
	set_layout_key("AIGameArchitect");
	set_default_slot(EditorDock::DOCK_SLOT_RIGHT_UL);
	set_icon_name("Script");

	tools.instantiate();
	orchestrator.instantiate();
	orchestrator->set_tools(tools);

	VBoxContainer *root = memnew(VBoxContainer);
	root->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	add_child(root);

	Label *heading = memnew(Label);
	heading->set_text(TTR("Autonomous Game Architect"));
	heading->set_theme_type_variation("HeaderSmall");
	root->add_child(heading);

	Label *api_lbl = memnew(Label);
	api_lbl->set_text(TTR("Gemini API key"));
	root->add_child(api_lbl);

	api_key_edit = memnew(LineEdit);
	api_key_edit->set_secret(true);
	api_key_edit->set_placeholder(TTR("AIza..."));
	api_key_edit->set_custom_minimum_size(Size2(0, 40));
	root->add_child(api_key_edit);

	Label *model_lbl = memnew(Label);
	model_lbl->set_text(TTR("Model"));
	root->add_child(model_lbl);

	model_edit = memnew(LineEdit);
	model_edit->set_text("gemini-2.0-flash");
	model_edit->set_custom_minimum_size(Size2(0, 40));
	root->add_child(model_edit);

	Label *brief_lbl = memnew(Label);
	brief_lbl->set_text(TTR("Game brief"));
	root->add_child(brief_lbl);

	brief_edit = memnew(TextEdit);
	brief_edit->set_custom_minimum_size(Size2(0, 120));
	brief_edit->set_placeholder(TTR("Describe the game to generate..."));
	root->add_child(brief_edit);

	btn_ensure_theme = memnew(Button);
	btn_ensure_theme->set_text(TTR("Install Design System"));
	btn_ensure_theme->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_ensure_theme_pressed));
	root->add_child(btn_ensure_theme);

	btn_inspect = memnew(Button);
	btn_inspect->set_text(TTR("Inspect Project + Scene"));
	btn_inspect->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_inspect_pressed));
	root->add_child(btn_inspect);

	btn_start = memnew(Button);
	btn_start->set_text(TTR("Start Autonomous Run"));
	btn_start->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_start_pressed));
	root->add_child(btn_start);

	btn_step = memnew(Button);
	btn_step->set_text(TTR("Step Phase"));
	btn_step->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_step_pressed));
	root->add_child(btn_step);

	btn_stop = memnew(Button);
	btn_stop->set_text(TTR("Stop"));
	btn_stop->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_stop_pressed));
	root->add_child(btn_stop);

	Label *log_hdr = memnew(Label);
	log_hdr->set_text(TTR("Agent log"));
	root->add_child(log_hdr);

	log_label = memnew(RichTextLabel);
	log_label->set_fit_content(false);
	log_label->set_scroll_active(true);
	log_label->set_selection_enabled(true);
	log_label->set_use_bbcode(false);
	log_label->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	log_label->set_custom_minimum_size(Size2(0, 160));
	root->add_child(log_label);

	_append_log("Phase 1 ready: tools + design system + orchestrator scaffold.");
}
