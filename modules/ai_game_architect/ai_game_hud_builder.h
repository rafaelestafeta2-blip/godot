/**************************************************************************/
/*  ai_game_hud_builder.h                                                 */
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
#include "core/variant/dictionary.h"

class CanvasLayer;
class Control;
class Node;

class AIGameHUDBuilder : public RefCounted {
	GDCLASS(AIGameHUDBuilder, RefCounted);

protected:
	static void _bind_methods();

public:
	enum class Genre {
		ACTION_MOBILE = 0,
		RPG_ADVENTURE = 1,
		RACING = 2,
	};

	// Builds: CanvasLayer -> MarginContainer(safe) -> content root Control with theme.
	static CanvasLayer *build_premium_hud_root(Node *p_parent, const String &p_name = "HUD", int p_layer = 20);
	static Dictionary validate_control_layout(Control *p_control, bool p_recursive = true);
	static bool is_layout_container_class(const String &p_class_name);
	static Error apply_base_theme_to_control(Control *p_control);

	static PackedStringArray list_hud_template_ids();
	static Dictionary get_hud_template_tree(const String &p_genre);
	static Genre genre_from_string(const String &p_genre);
	static String genre_to_string(Genre p_genre);

	// Vision → HUD: prepare a reference screenshot for Gemini multimodal + rebuild from a measured layout spec.
	static Dictionary prepare_reference_image(const String &p_source_path, int p_max_edge = 1280);
	static Dictionary build_tree_from_layout_spec(const Dictionary &p_spec);
	static String get_layout_spec_instructions();
};
