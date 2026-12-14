/**************************************************************************/
/*  ai_game_hud_builder.cpp                                               */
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

#include "ai_game_hud_builder.h"

#include "ai_game_theme_factory.h"

#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#include "scene/gui/control.h"
#include "scene/gui/margin_container.h"
#include "scene/main/canvas_layer.h"
#include "scene/main/scene_tree.h"
#include "scene/resources/theme.h"

bool AIGameHUDBuilder::is_layout_container_class(const String &p_class_name) {
	return p_class_name == "MarginContainer" ||
			p_class_name == "CenterContainer" ||
			p_class_name == "HBoxContainer" ||
			p_class_name == "VBoxContainer" ||
			p_class_name == "GridContainer" ||
			p_class_name == "BoxContainer" ||
			p_class_name == "AspectRatioContainer" ||
			p_class_name == "ScrollContainer" ||
			p_class_name == "PanelContainer" ||
			p_class_name == "SubViewportContainer";
}

Error AIGameHUDBuilder::apply_base_theme_to_control(Control *p_control) {
	ERR_FAIL_NULL_V(p_control, ERR_INVALID_PARAMETER);
	Ref<Theme> theme;
	if (ResourceLoader::exists(AIGameThemeFactory::THEME_PATH)) {
		theme = ResourceLoader::load(AIGameThemeFactory::THEME_PATH);
	}
	if (theme.is_null()) {
		theme = AIGameThemeFactory::create_base_game_theme();
	}
	p_control->set_theme(theme);
	return OK;
}

CanvasLayer *AIGameHUDBuilder::build_premium_hud_root(Node *p_parent, const String &p_name, int p_layer) {
	ERR_FAIL_NULL_V(p_parent, nullptr);

	CanvasLayer *layer = memnew(CanvasLayer);
	layer->set_name(p_name);
	layer->set_layer(p_layer);
	p_parent->add_child(layer);
	if (p_parent->get_owner()) {
		layer->set_owner(p_parent->get_owner());
	} else if (p_parent->is_inside_tree() && p_parent == p_parent->get_tree()->get_edited_scene_root()) {
		layer->set_owner(p_parent);
	} else {
		layer->set_owner(p_parent);
	}

	MarginContainer *safe = memnew(MarginContainer);
	safe->set_name("SafeArea");
	safe->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	Dictionary tokens = AIGameThemeFactory::get_design_tokens();
	const int margin = tokens.get("safe_margin", 24);
	safe->add_theme_constant_override("margin_left", margin);
	safe->add_theme_constant_override("margin_top", margin);
	safe->add_theme_constant_override("margin_right", margin);
	safe->add_theme_constant_override("margin_bottom", margin);
	layer->add_child(safe);
	safe->set_owner(layer->get_owner());
	apply_base_theme_to_control(safe);

	Control *content = memnew(Control);
	content->set_name("Content");
	content->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	content->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
	safe->add_child(content);
	content->set_owner(layer->get_owner());
	apply_base_theme_to_control(content);

	return layer;
}

Dictionary AIGameHUDBuilder::validate_control_layout(Control *p_control, bool p_recursive) {
	Dictionary result;
	Array violations;
	Array warnings;

	if (p_control == nullptr) {
		result["ok"] = false;
		violations.push_back("null_control");
		result["violations"] = violations;
		result["warnings"] = warnings;
		return result;
	}

	const String class_name = p_control->get_class();
	const bool is_container = is_layout_container_class(class_name) || p_control->is_class("Container");

	// Absolute position without anchors is banned for non-container leaf Controls that look "loose".
	if (!is_container) {
		const real_t left = p_control->get_anchor(SIDE_LEFT);
		const real_t right = p_control->get_anchor(SIDE_RIGHT);
		const real_t top = p_control->get_anchor(SIDE_TOP);
		const real_t bottom = p_control->get_anchor(SIDE_BOTTOM);
		const bool uses_anchors = !(Math::is_zero_approx(left) && Math::is_zero_approx(top) && Math::is_zero_approx(right) && Math::is_zero_approx(bottom));
		const Vector2 pos = p_control->get_position();
		if (!uses_anchors && (Math::abs(pos.x) > 0.01 || Math::abs(pos.y) > 0.01)) {
			Dictionary v;
			v["node"] = String(p_control->get_path());
			v["rule"] = "no_absolute_position";
			v["detail"] = "Control uses absolute position without anchors_preset. Prefer containers or anchors.";
			violations.push_back(v);
		}
	}

	if (p_control->get_theme().is_null() && p_control->get_theme_type_variation().is_empty()) {
		// Soft warning: missing local theme is OK if an ancestor provides one.
		bool ancestor_has_theme = false;
		Node *n = p_control->get_parent();
		while (n) {
			Control *c = Object::cast_to<Control>(n);
			if (c && c->get_theme().is_valid()) {
				ancestor_has_theme = true;
				break;
			}
			n = n->get_parent();
		}
		if (!ancestor_has_theme) {
			Dictionary w;
			w["node"] = String(p_control->get_path());
			w["rule"] = "missing_theme";
			w["detail"] = "No base_game_theme applied on this Control or ancestors.";
			warnings.push_back(w);
		}
	}

	if (p_recursive) {
		for (int i = 0; i < p_control->get_child_count(); i++) {
			Control *child = Object::cast_to<Control>(p_control->get_child(i));
			if (!child) {
				continue;
			}
			Dictionary child_res = validate_control_layout(child, true);
			Array child_v = child_res.get("violations", Array());
			Array child_w = child_res.get("warnings", Array());
			for (int j = 0; j < child_v.size(); j++) {
				violations.push_back(child_v[j]);
			}
			for (int j = 0; j < child_w.size(); j++) {
				warnings.push_back(child_w[j]);
			}
		}
	}

	result["ok"] = violations.is_empty();
	result["violations"] = violations;
	result["warnings"] = warnings;
	return result;
}

void AIGameHUDBuilder::_bind_methods() {
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("build_premium_hud_root", "parent", "name", "layer"), &AIGameHUDBuilder::build_premium_hud_root, DEFVAL("HUD"), DEFVAL(20));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("validate_control_layout", "control", "recursive"), &AIGameHUDBuilder::validate_control_layout, DEFVAL(true));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("is_layout_container_class", "class_name"), &AIGameHUDBuilder::is_layout_container_class);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("apply_base_theme_to_control", "control"), &AIGameHUDBuilder::apply_base_theme_to_control);
}
