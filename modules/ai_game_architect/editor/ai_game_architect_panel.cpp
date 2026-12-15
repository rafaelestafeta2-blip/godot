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

#include "../ai_game_theme_factory.h"

#include "core/object/callable_mp.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/settings/editor_settings.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/check_button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/rich_text_label.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/separator.h"
#include "scene/gui/text_edit.h"
#include "scene/scene_string_names.h"
#include "servers/text/text_server.h"

namespace {
constexpr const char *SETTING_API_KEY = "ai_game_architect/gemini_api_key";
constexpr const char *SETTING_MODEL = "ai_game_architect/gemini_model";
constexpr const char *SETTING_MAX_TURNS = "ai_game_architect/max_tool_turns";
constexpr const char *SETTING_MCP_ENABLED = "ai_game_architect/mcp_enabled";
constexpr const char *SETTING_MCP_PORT = "ai_game_architect/mcp_port";
constexpr const char *SETTING_MCP_TOKEN = "ai_game_architect/mcp_token";
} // namespace

void AIGameArchitectPanel::_load_settings() {
	EDITOR_DEF(SETTING_API_KEY, "");
	EDITOR_DEF(SETTING_MODEL, "gemini-2.0-flash");
	EDITOR_DEF(SETTING_MAX_TURNS, 24);
	EDITOR_DEF(SETTING_MCP_ENABLED, false);
	EDITOR_DEF(SETTING_MCP_PORT, AIGameMCPServer::DEFAULT_PORT);
	EDITOR_DEF(SETTING_MCP_TOKEN, "");

	if (api_key_edit) {
		api_key_edit->set_text(EDITOR_GET(SETTING_API_KEY));
	}
	if (model_edit) {
		model_edit->set_text(EDITOR_GET(SETTING_MODEL));
	}
	if (mcp_enable_check) {
		mcp_enable_check->set_pressed((bool)EDITOR_GET(SETTING_MCP_ENABLED));
	}
	if (mcp_port_edit) {
		mcp_port_edit->set_text(String::num_int64((int)EDITOR_GET(SETTING_MCP_PORT)));
	}
	if (mcp_token_edit) {
		mcp_token_edit->set_text(EDITOR_GET(SETTING_MCP_TOKEN));
	}
	_apply_settings_to_orchestrator();
	_apply_mcp_from_settings(true);
}

void AIGameArchitectPanel::_save_settings() {
	EditorSettings::get_singleton()->set(SETTING_API_KEY, api_key_edit->get_text().strip_edges());
	EditorSettings::get_singleton()->set(SETTING_MODEL, model_edit->get_text().strip_edges());
	if (mcp_enable_check) {
		EditorSettings::get_singleton()->set(SETTING_MCP_ENABLED, mcp_enable_check->is_pressed());
	}
	if (mcp_port_edit) {
		EditorSettings::get_singleton()->set(SETTING_MCP_PORT, mcp_port_edit->get_text().strip_edges().to_int());
	}
	if (mcp_token_edit) {
		EditorSettings::get_singleton()->set(SETTING_MCP_TOKEN, mcp_token_edit->get_text().strip_edges());
	}
	EditorSettings::get_singleton()->save();
	_apply_settings_to_orchestrator();
	_apply_mcp_from_settings(true);
}

void AIGameArchitectPanel::_apply_settings_to_orchestrator() {
	if (orchestrator.is_null()) {
		return;
	}
	orchestrator->set_api_key(api_key_edit ? api_key_edit->get_text().strip_edges() : String(EDITOR_GET(SETTING_API_KEY)));
	orchestrator->set_model_name(model_edit ? model_edit->get_text().strip_edges() : String(EDITOR_GET(SETTING_MODEL)));
	orchestrator->set_max_turns((int)EDITOR_GET(SETTING_MAX_TURNS));
}

void AIGameArchitectPanel::_set_touch_min_sizes() {
	const bool touch = AIGameThemeFactory::is_touch_primary_platform();
	const float action_h = touch ? 52.0f : 48.0f;
	const float secondary_h = touch ? 48.0f : 44.0f;
	const float field_h = touch ? 44.0f : 40.0f;
	if (btn_send) {
		btn_send->set_custom_minimum_size(Size2(0, action_h));
	}
	if (btn_stop) {
		btn_stop->set_custom_minimum_size(Size2(0, action_h));
	}
	if (btn_clear) {
		btn_clear->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_ensure_theme) {
		btn_ensure_theme->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_save_settings) {
		btn_save_settings->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_scaffold_action) {
		btn_scaffold_action->set_custom_minimum_size(Size2(0, action_h));
	}
	if (btn_scaffold_3d) {
		btn_scaffold_3d->set_custom_minimum_size(Size2(0, action_h));
	}
	if (btn_mcp_toggle) {
		btn_mcp_toggle->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_attach_hud) {
		btn_attach_hud->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_clear_hud_ref) {
		btn_clear_hud_ref->set_custom_minimum_size(Size2(0, secondary_h));
	}
	if (btn_import_github) {
		btn_import_github->set_custom_minimum_size(Size2(0, action_h));
	}
	if (github_url_edit) {
		github_url_edit->set_custom_minimum_size(Size2(0, field_h));
	}
	if (api_key_edit) {
		api_key_edit->set_custom_minimum_size(Size2(0, field_h));
	}
	if (model_edit) {
		model_edit->set_custom_minimum_size(Size2(0, field_h));
	}
	if (input_edit) {
		input_edit->set_custom_minimum_size(Size2(0, touch ? 112.0f : 96.0f));
	}
	if (chat_view) {
		chat_view->set_custom_minimum_size(Size2(0, touch ? 180.0f : 220.0f));
	}
}

void AIGameArchitectPanel::_append_chat_bubble(const Dictionary &p_msg) {
	ERR_FAIL_NULL(chat_view);
	const String role = p_msg.get("role", "assistant");
	const String text = p_msg.get("text", "");
	const String kind = p_msg.get("kind", "message");

	Color accent = Color(0.20f, 0.78f, 0.72f);
	Color muted = Color(0.70f, 0.76f, 0.82f);
	Color user_c = Color(0.85f, 0.90f, 0.95f);
	Color err_c = Color(0.95f, 0.45f, 0.45f);

	String prefix;
	Color color = muted;
	if (role == "user") {
		prefix = "You";
		color = user_c;
	} else if (kind == "plan") {
		prefix = "Plan";
		color = accent;
	} else if (kind == "tool_call") {
		prefix = "Tool";
		color = accent.lightened(0.15f);
	} else if (kind == "tool_result") {
		prefix = "Result";
		color = muted;
	} else if (kind == "error") {
		prefix = "Error";
		color = err_c;
	} else if (kind == "status") {
		prefix = "Status";
		color = muted;
	} else {
		prefix = "Agent";
		color = Color(0.92f, 0.95f, 0.98f);
	}

	chat_view->push_color(color);
	chat_view->add_text(prefix + " · ");
	chat_view->pop();
	chat_view->add_text(text);
	chat_view->add_text("\n\n");
	chat_view->scroll_to_line(chat_view->get_line_count());
}

void AIGameArchitectPanel::_refresh_checklist(const Array &p_checklist) {
	ERR_FAIL_NULL(checklist_box);
	while (checklist_box->get_child_count() > 0) {
		Node *c = checklist_box->get_child(0);
		checklist_box->remove_child(c);
		c->queue_free();
	}
	for (int i = 0; i < p_checklist.size(); i++) {
		Dictionary d = p_checklist[i];
		Label *row = memnew(Label);
		const bool done = d.get("done", false);
		row->set_text(String(done ? "✓ " : "○ ") + String(d.get("title", "")) + " — " + String(d.get("goal", "")));
		row->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
		row->add_theme_font_size_override("font_size", 12);
		checklist_box->add_child(row);
	}
}

void AIGameArchitectPanel::_set_busy_ui(bool p_busy) {
	if (btn_send) {
		btn_send->set_disabled(p_busy);
	}
	if (btn_stop) {
		btn_stop->set_disabled(!p_busy);
	}
	if (input_edit) {
		input_edit->set_editable(!p_busy);
	}
}

void AIGameArchitectPanel::_refresh_hud_ref_label() {
	if (!hud_ref_label) {
		return;
	}
	if (tools.is_valid() && tools->has_hud_reference()) {
		Dictionary ref = tools->get_hud_reference();
		hud_ref_label->set_text(vformat(TTR("HUD ref: %s (%dx%d)"), String(ref.get("path", "")).get_file(), (int)ref.get("width", 0), (int)ref.get("height", 0)));
	} else if (!pending_hud_ref_path.is_empty()) {
		hud_ref_label->set_text(vformat(TTR("HUD ref ready: %s"), pending_hud_ref_path.get_file()));
	} else {
		hud_ref_label->set_text(TTR("HUD ref: none — attach a screenshot to clone layout"));
	}
}

bool AIGameArchitectPanel::_looks_like_github_url(const String &p_text) {
	const String t = p_text.strip_edges().to_lower();
	if (t.contains("github.com/")) {
		return true;
	}
	// owner/repo shorthand
	if (!t.contains(" ") && t.count("/") == 1 && !t.begins_with("http") && !t.begins_with("res://")) {
		return true;
	}
	return false;
}

void AIGameArchitectPanel::_on_import_github_pressed() {
	_save_settings();
	ERR_FAIL_NULL(gemini);
	String url = github_url_edit ? github_url_edit->get_text().strip_edges() : String();
	if (url.is_empty() && input_edit) {
		url = input_edit->get_text().strip_edges();
	}
	if (url.is_empty()) {
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = "error";
		m["text"] = "Paste a public GitHub URL (AI Studio export / web game / Godot repo).";
		_append_chat_bubble(m);
		return;
	}
	_set_busy_ui(true);
	Dictionary status;
	status["role"] = "assistant";
	status["kind"] = "status";
	status["text"] = "Importing GitHub project and starting native Godot rebuild…";
	_append_chat_bubble(status);
	Error err = gemini->start_github_import_rebuild(url, String());
	if (err != OK) {
		_set_busy_ui(false);
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = "error";
		m["text"] = err == ERR_BUSY ? "Agent is already running." : "GitHub import failed (public repo? API key set?).";
		_append_chat_bubble(m);
	}
}

void AIGameArchitectPanel::_on_send_pressed() {
	_save_settings();
	ERR_FAIL_NULL(gemini);
	String msg = input_edit->get_text().strip_edges();
	const bool has_pending_ref = !pending_hud_ref_path.is_empty() || (tools.is_valid() && tools->has_hud_reference());
	if (msg.is_empty()) {
		if (has_pending_ref) {
			msg = "Recreate this HUD exactly from the attached reference image — same buttons, labels, bars, and zones, studio polish.";
		} else {
			return;
		}
	}
	// Convenience: pasting a GitHub link in chat triggers import→native rebuild.
	if (_looks_like_github_url(msg) && pending_hud_ref_path.is_empty()) {
		if (github_url_edit) {
			github_url_edit->set_text(msg);
		}
		input_edit->set_text("");
		_on_import_github_pressed();
		return;
	}
	input_edit->set_text("");
	_set_busy_ui(true);
	Error err = OK;
	if (!pending_hud_ref_path.is_empty()) {
		err = gemini->start_user_message_with_hud_reference(msg, pending_hud_ref_path);
	} else if (tools.is_valid() && tools->has_hud_reference()) {
		err = gemini->start_user_message_with_hud_reference(msg, String());
	} else {
		err = gemini->start_user_message(msg);
	}
	if (err != OK) {
		_set_busy_ui(false);
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = "error";
		m["text"] = err == ERR_BUSY ? "Agent is already running." : "Could not start Gemini loop (check API key / image).";
		_append_chat_bubble(m);
	} else {
		pending_hud_ref_path.clear();
		_refresh_hud_ref_label();
	}
}

void AIGameArchitectPanel::_on_attach_hud_pressed() {
	ERR_FAIL_NULL(hud_ref_dialog);
	hud_ref_dialog->popup_file_dialog();
}

void AIGameArchitectPanel::_on_clear_hud_ref_pressed() {
	pending_hud_ref_path.clear();
	if (tools.is_valid()) {
		tools->clear_hud_reference();
	}
	_refresh_hud_ref_label();
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = "status";
	m["text"] = "HUD reference cleared.";
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_on_hud_ref_file_selected(const String &p_path) {
	pending_hud_ref_path = p_path;
	if (tools.is_valid()) {
		Dictionary ingested = tools->ingest_hud_reference(p_path);
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = (bool)ingested.get("ok", false) ? "status" : "error";
		if ((bool)ingested.get("ok", false)) {
			m["text"] = vformat("HUD reference attached (%dx%d). Describe what to match, then Send — Gemini will see the image.", (int)ingested.get("width", 0), (int)ingested.get("height", 0));
		} else {
			m["text"] = String("Failed to load HUD reference: ") + String(ingested.get("error", "unknown"));
			pending_hud_ref_path.clear();
		}
		_append_chat_bubble(m);
	}
	_refresh_hud_ref_label();
}

void AIGameArchitectPanel::_on_stop_pressed() {
	ERR_FAIL_NULL(gemini);
	gemini->cancel();
	_set_busy_ui(false);
}

void AIGameArchitectPanel::_on_clear_pressed() {
	if (chat_view) {
		chat_view->clear();
	}
	if (checklist_box) {
		_refresh_checklist(Array());
	}
}

void AIGameArchitectPanel::_on_ensure_theme_pressed() {
	Dictionary res = tools->ensure_design_system();
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = "status";
	m["text"] = String(res.get("ok", false) ? "Design system installed at " : "Design system failed: ") + String(res.get("theme_path", ""));
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_on_save_settings_pressed() {
	_save_settings();
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = "status";
	m["text"] = "Settings saved to EditorSettings.";
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_on_scaffold_action_pressed() {
	ERR_FAIL_COND(tools.is_null());
	Dictionary res = tools->scaffold_mobile_game("action_mobile", "Phone Action", true);
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = (bool)res.get("ok", false) ? "status" : "error";
	if ((bool)res.get("ok", false)) {
		m["text"] = String("Scaffolded native mobile game → ") + String(res.get("scene_path", "")) +
				". Press Play. Autocorrect clean=" + String((bool)Dictionary(res.get("autocorrect", Dictionary())).get("clean", false) ? "yes" : "no");
	} else {
		m["text"] = String("Scaffold failed: ") + String(res.get("error", "unknown"));
	}
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_on_scaffold_3d_pressed() {
	ERR_FAIL_COND(tools.is_null());
	Dictionary res = tools->scaffold_3d_world("Open World", true);
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = (bool)res.get("ok", false) ? "status" : "error";
	if ((bool)res.get("ok", false)) {
		m["text"] = String("Scaffolded AAAA 3D world → ") + String(res.get("scene_path", "")) +
				". Press Play (WASD + mouse). Ask the agent to apply textures/music or improve lighting.";
	} else {
		m["text"] = String("3D scaffold failed: ") + String(res.get("error", "unknown"));
	}
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_refresh_mcp_status() {
	if (!mcp_status_label) {
		return;
	}
	if (!mcp_server || !mcp_server->is_listening()) {
		mcp_status_label->set_text(TTR("MCP: off — enable to let Cursor drive this Godot."));
		if (btn_mcp_toggle) {
			btn_mcp_toggle->set_text(TTR("Start MCP"));
		}
		return;
	}
	mcp_status_label->set_text(vformat(TTR("MCP: ON 127.0.0.1:%d — Cursor bridge ready"), mcp_server->get_port()));
	if (btn_mcp_toggle) {
		btn_mcp_toggle->set_text(TTR("Stop MCP"));
	}
	if (mcp_token_edit && mcp_token_edit->get_text().strip_edges().is_empty()) {
		mcp_token_edit->set_text(mcp_server->get_auth_token());
	}
}

void AIGameArchitectPanel::_apply_mcp_from_settings(bool p_start_if_enabled) {
	if (!mcp_server) {
		return;
	}
	mcp_server->set_tools(tools);
	const bool want = mcp_enable_check ? mcp_enable_check->is_pressed() : (bool)EDITOR_GET(SETTING_MCP_ENABLED);
	if (!want) {
		mcp_server->stop();
		_refresh_mcp_status();
		return;
	}
	if (!p_start_if_enabled && !mcp_server->is_listening()) {
		_refresh_mcp_status();
		return;
	}
	int port = mcp_port_edit ? mcp_port_edit->get_text().strip_edges().to_int() : (int)EDITOR_GET(SETTING_MCP_PORT);
	if (port < 1024) {
		port = AIGameMCPServer::DEFAULT_PORT;
	}
	String token = mcp_token_edit ? mcp_token_edit->get_text().strip_edges() : String(EDITOR_GET(SETTING_MCP_TOKEN));
	Error err = mcp_server->start(port, token);
	if (err != OK) {
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = "error";
		m["text"] = vformat("MCP listen failed on port %d (err %d). Is another process using it?", port, err);
		_append_chat_bubble(m);
	} else if (mcp_token_edit) {
		mcp_token_edit->set_text(mcp_server->get_auth_token());
		EditorSettings::get_singleton()->set(SETTING_MCP_TOKEN, mcp_server->get_auth_token());
	}
	_refresh_mcp_status();
}

void AIGameArchitectPanel::_on_mcp_toggle_pressed() {
	if (!mcp_server) {
		return;
	}
	if (mcp_server->is_listening()) {
		if (mcp_enable_check) {
			mcp_enable_check->set_pressed(false);
		}
		mcp_server->stop();
		_save_settings();
		_refresh_mcp_status();
		Dictionary m;
		m["role"] = "assistant";
		m["kind"] = "status";
		m["text"] = "MCP stopped.";
		_append_chat_bubble(m);
		return;
	}
	if (mcp_enable_check) {
		mcp_enable_check->set_pressed(true);
	}
	_save_settings();
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = mcp_server->is_listening() ? "status" : "error";
	if (mcp_server->is_listening()) {
		m["text"] = vformat(
				"MCP listening on 127.0.0.1:%d. Point Cursor mcp.json at scripts/mcp_godot_bridge.py with AGA_MCP_TOKEN=%s — see docs/MCP_CURSOR.md",
				mcp_server->get_port(), mcp_server->get_auth_token());
	} else {
		m["text"] = "MCP failed to start.";
	}
	_append_chat_bubble(m);
}

void AIGameArchitectPanel::_on_chat_message(const Dictionary &p_msg) {
	_append_chat_bubble(p_msg);
}

void AIGameArchitectPanel::_on_agent_state_changed(const String &, const String &p_label, const String &p_detail) {
	if (state_label) {
		state_label->set_text(p_detail.is_empty() ? p_label : (p_label + " — " + p_detail));
	}
}

void AIGameArchitectPanel::_on_phase_changed(const String &p_phase, const Array &p_checklist) {
	if (phase_label) {
		phase_label->set_text(TTR("Phase:") + " " + p_phase);
	}
	_refresh_checklist(p_checklist);
}

void AIGameArchitectPanel::_on_loop_started(const Dictionary &) {
	_set_busy_ui(true);
}

void AIGameArchitectPanel::_on_turn_processed(const Dictionary &) {
	// Chat/state updates already streamed via orchestrator signals.
}

void AIGameArchitectPanel::_on_loop_finished(const Dictionary &) {
	_set_busy_ui(false);
	if (state_label) {
		state_label->set_text(TTR("Completed"));
	}
}

void AIGameArchitectPanel::_on_loop_failed(const String &p_error) {
	_set_busy_ui(false);
	Dictionary m;
	m["role"] = "assistant";
	m["kind"] = "error";
	m["text"] = p_error;
	_append_chat_bubble(m);
	if (state_label) {
		state_label->set_text(TTR("Error"));
	}
}

void AIGameArchitectPanel::_on_loop_cancelled() {
	_set_busy_ui(false);
}

void AIGameArchitectPanel::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED:
		case NOTIFICATION_ENTER_TREE: {
			_set_touch_min_sizes();
			if (p_what == NOTIFICATION_ENTER_TREE) {
				_load_settings();
			}
		} break;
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

	gemini = memnew(AIGameGeminiClient);
	add_child(gemini);
	gemini->set_orchestrator(orchestrator);

	mcp_server = memnew(AIGameMCPServer);
	add_child(mcp_server);
	mcp_server->set_tools(tools);

	orchestrator->connect(SNAME("chat_message"), callable_mp(this, &AIGameArchitectPanel::_on_chat_message));
	orchestrator->connect(SNAME("agent_state_changed"), callable_mp(this, &AIGameArchitectPanel::_on_agent_state_changed));
	orchestrator->connect(SNAME("phase_changed"), callable_mp(this, &AIGameArchitectPanel::_on_phase_changed));
	gemini->connect(SNAME("loop_started"), callable_mp(this, &AIGameArchitectPanel::_on_loop_started));
	gemini->connect(SNAME("turn_processed"), callable_mp(this, &AIGameArchitectPanel::_on_turn_processed));
	gemini->connect(SNAME("loop_finished"), callable_mp(this, &AIGameArchitectPanel::_on_loop_finished));
	gemini->connect(SNAME("loop_failed"), callable_mp(this, &AIGameArchitectPanel::_on_loop_failed));
	gemini->connect(SNAME("loop_cancelled"), callable_mp(this, &AIGameArchitectPanel::_on_loop_cancelled));

	// Scrollable body keeps the dock usable on short Android/tablet viewports.
	ScrollContainer *scroller = memnew(ScrollContainer);
	scroller->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	scroller->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
	add_child(scroller);

	VBoxContainer *root = memnew(VBoxContainer);
	root->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	root->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	scroller->add_child(root);

	Label *heading = memnew(Label);
	heading->set_text(TTR("AI Game Architect"));
	heading->set_theme_type_variation("HeaderSmall");
	root->add_child(heading);

	Label *api_lbl = memnew(Label);
	api_lbl->set_text(TTR("Gemini API key"));
	root->add_child(api_lbl);
	api_key_edit = memnew(LineEdit);
	api_key_edit->set_secret(true);
	api_key_edit->set_placeholder("AIza...");
	root->add_child(api_key_edit);

	Label *model_lbl = memnew(Label);
	model_lbl->set_text(TTR("Model"));
	root->add_child(model_lbl);
	model_edit = memnew(LineEdit);
	model_edit->set_text("gemini-2.0-flash");
	root->add_child(model_edit);

	HBoxContainer *settings_row = memnew(HBoxContainer);
	root->add_child(settings_row);
	btn_save_settings = memnew(Button);
	btn_save_settings->set_text(TTR("Save settings"));
	btn_save_settings->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_save_settings->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_save_settings_pressed));
	settings_row->add_child(btn_save_settings);
	btn_ensure_theme = memnew(Button);
	btn_ensure_theme->set_text(TTR("Install theme"));
	btn_ensure_theme->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_ensure_theme->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_ensure_theme_pressed));
	settings_row->add_child(btn_ensure_theme);

	Label *mcp_lbl = memnew(Label);
	mcp_lbl->set_text(TTR("Cursor MCP (live Godot tools)"));
	mcp_lbl->set_theme_type_variation("HeaderSmall");
	root->add_child(mcp_lbl);

	mcp_enable_check = memnew(CheckButton);
	mcp_enable_check->set_text(TTR("Enable MCP for Cursor"));
	root->add_child(mcp_enable_check);

	HBoxContainer *mcp_row = memnew(HBoxContainer);
	root->add_child(mcp_row);
	Label *port_lbl = memnew(Label);
	port_lbl->set_text(TTR("Port"));
	mcp_row->add_child(port_lbl);
	mcp_port_edit = memnew(LineEdit);
	mcp_port_edit->set_text(String::num_int64(AIGameMCPServer::DEFAULT_PORT));
	mcp_port_edit->set_custom_minimum_size(Size2(72, 0));
	mcp_row->add_child(mcp_port_edit);
	btn_mcp_toggle = memnew(Button);
	btn_mcp_toggle->set_text(TTR("Start MCP"));
	btn_mcp_toggle->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_mcp_toggle->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_mcp_toggle_pressed));
	mcp_row->add_child(btn_mcp_toggle);

	Label *token_lbl = memnew(Label);
	token_lbl->set_text(TTR("MCP token (for Cursor AGA_MCP_TOKEN)"));
	root->add_child(token_lbl);
	mcp_token_edit = memnew(LineEdit);
	mcp_token_edit->set_placeholder("auto");
	root->add_child(mcp_token_edit);

	mcp_status_label = memnew(Label);
	mcp_status_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	mcp_status_label->set_text(TTR("MCP: off"));
	root->add_child(mcp_status_label);

	btn_scaffold_action = memnew(Button);
	btn_scaffold_action->set_text(TTR("Scaffold phone game"));
	btn_scaffold_action->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_scaffold_action->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_scaffold_action_pressed));
	root->add_child(btn_scaffold_action);

	btn_scaffold_3d = memnew(Button);
	btn_scaffold_3d->set_text(TTR("Scaffold 3D world"));
	btn_scaffold_3d->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_scaffold_3d->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_scaffold_3d_pressed));
	root->add_child(btn_scaffold_3d);

	Label *gh_lbl = memnew(Label);
	gh_lbl->set_text(TTR("GitHub / AI Studio export"));
	root->add_child(gh_lbl);
	github_url_edit = memnew(LineEdit);
	github_url_edit->set_placeholder("https://github.com/owner/repo");
	root->add_child(github_url_edit);
	btn_import_github = memnew(Button);
	btn_import_github->set_text(TTR("Import → native Godot"));
	btn_import_github->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_import_github->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_import_github_pressed));
	root->add_child(btn_import_github);

	HBoxContainer *hud_ref_row = memnew(HBoxContainer);
	root->add_child(hud_ref_row);
	btn_attach_hud = memnew(Button);
	btn_attach_hud->set_text(TTR("Attach HUD image"));
	btn_attach_hud->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_attach_hud->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_attach_hud_pressed));
	hud_ref_row->add_child(btn_attach_hud);
	btn_clear_hud_ref = memnew(Button);
	btn_clear_hud_ref->set_text(TTR("Clear ref"));
	btn_clear_hud_ref->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_clear_hud_ref_pressed));
	hud_ref_row->add_child(btn_clear_hud_ref);

	hud_ref_label = memnew(Label);
	hud_ref_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	root->add_child(hud_ref_label);
	_refresh_hud_ref_label();

	hud_ref_dialog = memnew(EditorFileDialog);
	hud_ref_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_FILE);
	hud_ref_dialog->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
	hud_ref_dialog->clear_filters();
	hud_ref_dialog->add_filter("*.png", "PNG");
	hud_ref_dialog->add_filter("*.jpg", "JPEG");
	hud_ref_dialog->add_filter("*.jpeg", "JPEG");
	hud_ref_dialog->add_filter("*.webp", "WebP");
	hud_ref_dialog->connect("file_selected", callable_mp(this, &AIGameArchitectPanel::_on_hud_ref_file_selected));
	add_child(hud_ref_dialog);

	root->add_child(memnew(HSeparator));

	state_label = memnew(Label);
	state_label->set_text(TTR("Idle"));
	state_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	root->add_child(state_label);

	phase_label = memnew(Label);
	phase_label->set_text(TTR("Phase: —"));
	root->add_child(phase_label);

	Label *plan_hdr = memnew(Label);
	plan_hdr->set_text(TTR("Phase checklist"));
	root->add_child(plan_hdr);
	checklist_box = memnew(VBoxContainer);
	root->add_child(checklist_box);

	root->add_child(memnew(HSeparator));

	Label *chat_hdr = memnew(Label);
	chat_hdr->set_text(TTR("Chat"));
	root->add_child(chat_hdr);

	chat_view = memnew(RichTextLabel);
	chat_view->set_fit_content(false);
	chat_view->set_scroll_active(true);
	chat_view->set_selection_enabled(true);
	chat_view->set_use_bbcode(false);
	chat_view->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	chat_view->set_custom_minimum_size(Size2(0, 220));
	root->add_child(chat_view);

	input_edit = memnew(TextEdit);
	input_edit->set_placeholder(TTR("Describe the game — or attach a HUD image and ask to match it…"));
	root->add_child(input_edit);

	HBoxContainer *actions = memnew(HBoxContainer);
	root->add_child(actions);

	btn_send = memnew(Button);
	btn_send->set_text(TTR("Send"));
	btn_send->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_send->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_send_pressed));
	actions->add_child(btn_send);

	btn_stop = memnew(Button);
	btn_stop->set_text(TTR("Stop"));
	btn_stop->set_disabled(true);
	btn_stop->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	btn_stop->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_stop_pressed));
	actions->add_child(btn_stop);

	btn_clear = memnew(Button);
	btn_clear->set_text(TTR("Clear"));
	btn_clear->connect(SceneStringName(pressed), callable_mp(this, &AIGameArchitectPanel::_on_clear_pressed));
	root->add_child(btn_clear);

	Dictionary welcome;
	welcome["role"] = "assistant";
	welcome["kind"] = "status";
	welcome["text"] = "Native Godot agent: scaffold games, clone HUDs from screenshots, or paste a GitHub URL (Google AI Studio / web export) → Import to rebuild as native Godot scenes + GDScript.";
	_append_chat_bubble(welcome);

	_set_touch_min_sizes();
}
