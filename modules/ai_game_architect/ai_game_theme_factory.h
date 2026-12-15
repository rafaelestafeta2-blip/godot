/**************************************************************************/
/*  ai_game_theme_factory.h                                               */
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

#include "core/object/ref_counted.h"
#include "scene/resources/theme.h"

class AIGameThemeFactory : public RefCounted {
	GDCLASS(AIGameThemeFactory, RefCounted);

public:
	static constexpr const char *DESIGN_SYSTEM_DIR = "res://ai_game_architect/design_system";
	static constexpr const char *THEME_PATH = "res://ai_game_architect/design_system/base_game_theme.tres";
	static constexpr const char *HUD_RULES_PATH = "res://ai_game_architect/design_system/HUD_UI_RULES.md";

protected:
	static void _bind_methods();

public:
	static Ref<Theme> create_base_game_theme();
	static Ref<Theme> create_theme_from_tokens(const Dictionary &p_token_overrides);
	static Error ensure_design_system_on_disk(const String &p_project_dir = String());
	static Dictionary get_design_tokens();
	static String get_hud_ui_rules_text();
	// Mobile-aware insets: max(base_margin, display safe-area padding).
	static int compute_safe_margin(int p_base_margin = 24);
	static void apply_safe_margins_to_container(class MarginContainer *p_container, int p_base_margin = 24);
	static bool is_touch_primary_platform();
};
