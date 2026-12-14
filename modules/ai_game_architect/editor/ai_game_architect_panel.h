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
#include "../ai_game_orchestrator.h"

#include "editor/docks/editor_dock.h"

class Button;
class LineEdit;
class TextEdit;
class RichTextLabel;
class VBoxContainer;

class AIGameArchitectPanel : public EditorDock {
	GDCLASS(AIGameArchitectPanel, EditorDock);

	Ref<AIGameArchitectTools> tools;
	Ref<AIGameOrchestrator> orchestrator;

	LineEdit *api_key_edit = nullptr;
	LineEdit *model_edit = nullptr;
	TextEdit *brief_edit = nullptr;
	RichTextLabel *log_label = nullptr;
	Button *btn_ensure_theme = nullptr;
	Button *btn_inspect = nullptr;
	Button *btn_start = nullptr;
	Button *btn_step = nullptr;
	Button *btn_stop = nullptr;

	void _append_log(const String &p_text);
	void _on_ensure_theme_pressed();
	void _on_inspect_pressed();
	void _on_start_pressed();
	void _on_step_pressed();
	void _on_stop_pressed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	AIGameArchitectPanel();
};
