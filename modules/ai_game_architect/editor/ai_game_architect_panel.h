/**************************************************************************/
/*  ai_game_architect_panel.h                                             */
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

#include "../ai_game_architect_tools.h"
#include "../ai_game_gemini_client.h"
#include "../ai_game_mcp_server.h"
#include "../ai_game_orchestrator.h"

#include "editor/docks/editor_dock.h"

class Button;
class CheckButton;
class EditorFileDialog;
class Label;
class LineEdit;
class RichTextLabel;
class TextEdit;
class VBoxContainer;
class HBoxContainer;
class PanelContainer;

class AIGameArchitectPanel : public EditorDock {
	GDCLASS(AIGameArchitectPanel, EditorDock);

	Ref<AIGameArchitectTools> tools;
	Ref<AIGameOrchestrator> orchestrator;
	AIGameGeminiClient *gemini = nullptr;
	AIGameMCPServer *mcp_server = nullptr;

	LineEdit *api_key_edit = nullptr;
	LineEdit *model_edit = nullptr;
	Label *state_label = nullptr;
	Label *phase_label = nullptr;
	Label *hud_ref_label = nullptr;
	Label *mcp_status_label = nullptr;
	RichTextLabel *chat_view = nullptr;
	TextEdit *input_edit = nullptr;
	Button *btn_send = nullptr;
	Button *btn_stop = nullptr;
	Button *btn_clear = nullptr;
	Button *btn_ensure_theme = nullptr;
	Button *btn_save_settings = nullptr;
	Button *btn_scaffold_action = nullptr;
	Button *btn_scaffold_3d = nullptr;
	Button *btn_attach_hud = nullptr;
	Button *btn_clear_hud_ref = nullptr;
	Button *btn_import_github = nullptr;
	Button *btn_mcp_toggle = nullptr;
	CheckButton *mcp_enable_check = nullptr;
	LineEdit *mcp_port_edit = nullptr;
	LineEdit *mcp_token_edit = nullptr;
	LineEdit *github_url_edit = nullptr;
	EditorFileDialog *hud_ref_dialog = nullptr;
	VBoxContainer *checklist_box = nullptr;

	String pending_hud_ref_path;

	void _load_settings();
	void _save_settings();
	void _apply_settings_to_orchestrator();
	void _set_touch_min_sizes();
	void _append_chat_bubble(const Dictionary &p_msg);
	void _refresh_checklist(const Array &p_checklist);
	void _set_busy_ui(bool p_busy);
	void _refresh_hud_ref_label();
	void _refresh_mcp_status();
	void _apply_mcp_from_settings(bool p_start_if_enabled);

	void _on_send_pressed();
	void _on_stop_pressed();
	void _on_clear_pressed();
	void _on_ensure_theme_pressed();
	void _on_save_settings_pressed();
	void _on_scaffold_action_pressed();
	void _on_scaffold_3d_pressed();
	void _on_attach_hud_pressed();
	void _on_clear_hud_ref_pressed();
	void _on_hud_ref_file_selected(const String &p_path);
	void _on_import_github_pressed();
	void _on_mcp_toggle_pressed();
	static bool _looks_like_github_url(const String &p_text);

	void _on_chat_message(const Dictionary &p_msg);
	void _on_agent_state_changed(const String &p_state, const String &p_label, const String &p_detail);
	void _on_phase_changed(const String &p_phase, const Array &p_checklist);
	void _on_loop_started(const Dictionary &p_info);
	void _on_turn_processed(const Dictionary &p_turn);
	void _on_loop_finished(const Dictionary &p_result);
	void _on_loop_failed(const String &p_error);
	void _on_loop_cancelled();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	AIGameArchitectPanel();
};
