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

namespace {
Dictionary _node(const String &p_name, const String &p_type, const Dictionary &p_props = Dictionary(), const Array &p_children = Array()) {
	Dictionary d;
	d["name"] = p_name;
	d["type"] = p_type;
	if (!p_props.is_empty()) {
		d["properties"] = p_props;
	}
	if (!p_children.is_empty()) {
		d["children"] = p_children;
	}
	return d;
}

Dictionary _props_full_rect() {
	Dictionary p;
	p["anchors_preset"] = (int)Control::PRESET_FULL_RECT;
	return p;
}

Dictionary _label_props(const String &p_text, const String &p_variation = "HUDCaption") {
	Dictionary p;
	p["text"] = p_text;
	if (!p_variation.is_empty()) {
		p["theme_type_variation"] = p_variation;
	}
	return p;
}

Dictionary _button_props(const String &p_text, const String &p_variation = "AccentButton") {
	Dictionary p;
	p["text"] = p_text;
	p["custom_minimum_size"] = Vector2(0, 48);
	if (!p_variation.is_empty()) {
		p["theme_type_variation"] = p_variation;
	}
	return p;
}
} // namespace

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

AIGameHUDBuilder::Genre AIGameHUDBuilder::genre_from_string(const String &p_genre) {
	const String g = p_genre.strip_edges().to_lower();
	if (g == "rpg" || g == "rpg_adventure" || g == "adventure") {
		return Genre::RPG_ADVENTURE;
	}
	if (g == "racing" || g == "race" || g == "driving") {
		return Genre::RACING;
	}
	return Genre::ACTION_MOBILE;
}

String AIGameHUDBuilder::genre_to_string(Genre p_genre) {
	switch (p_genre) {
		case Genre::RPG_ADVENTURE:
			return "rpg_adventure";
		case Genre::RACING:
			return "racing";
		case Genre::ACTION_MOBILE:
		default:
			return "action_mobile";
	}
}

PackedStringArray AIGameHUDBuilder::list_hud_template_ids() {
	PackedStringArray ids;
	ids.push_back("action_mobile");
	ids.push_back("rpg_adventure");
	ids.push_back("racing");
	return ids;
}

Dictionary AIGameHUDBuilder::get_hud_template_tree(const String &p_genre) {
	const Genre genre = genre_from_string(p_genre);
	Dictionary theme_prop;
	theme_prop["theme"] = AIGameThemeFactory::THEME_PATH;

	Array safe_children;
	Array root_children;

	if (genre == Genre::ACTION_MOBILE) {
		Array top_kids;
		top_kids.push_back(_node("HealthLabel", "Label", _label_props("HP 100", "HUDTitle")));
		Dictionary bar_props;
		bar_props["custom_minimum_size"] = Vector2(160, 18);
		bar_props["value"] = 75;
		top_kids.push_back(_node("HealthBar", "ProgressBar", bar_props));
		Dictionary spacer_props;
		spacer_props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		top_kids.push_back(_node("TopSpacer", "Control", spacer_props));
		top_kids.push_back(_node("ScoreLabel", "Label", _label_props("Score 0", "HUDCaption")));
		root_children.push_back(_node("TopBar", "HBoxContainer", Dictionary(), top_kids));

		Dictionary mid_props;
		mid_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
		mid_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
		root_children.push_back(_node("PlayfieldGap", "Control", mid_props));

		Array left_btns;
		left_btns.push_back(_node("JumpButton", "Button", _button_props("Jump")));
		left_btns.push_back(_node("DashButton", "Button", _button_props("Dash")));
		Array right_btns;
		right_btns.push_back(_node("FireButton", "Button", _button_props("Fire")));
		right_btns.push_back(_node("ReloadButton", "Button", _button_props("Reload")));
		Array bottom_kids;
		bottom_kids.push_back(_node("LeftActions", "VBoxContainer", Dictionary(), left_btns));
		Dictionary bottom_spacer;
		bottom_spacer["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		bottom_kids.push_back(_node("BottomSpacer", "Control", bottom_spacer));
		bottom_kids.push_back(_node("RightActions", "VBoxContainer", Dictionary(), right_btns));
		root_children.push_back(_node("BottomBar", "HBoxContainer", Dictionary(), bottom_kids));
	} else if (genre == Genre::RPG_ADVENTURE) {
		Array top_kids;
		top_kids.push_back(_node("PartyLabel", "Label", _label_props("Party", "HUDTitle")));
		Dictionary hp;
		hp["custom_minimum_size"] = Vector2(140, 16);
		hp["value"] = 80;
		top_kids.push_back(_node("HPBar", "ProgressBar", hp));
		Dictionary mp;
		mp["custom_minimum_size"] = Vector2(140, 16);
		mp["value"] = 55;
		top_kids.push_back(_node("MPBar", "ProgressBar", mp));
		root_children.push_back(_node("StatusRow", "HBoxContainer", Dictionary(), top_kids));

		Dictionary mid_props;
		mid_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
		mid_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
		root_children.push_back(_node("WorldGap", "Control", mid_props));

		Array menu_btns;
		menu_btns.push_back(_node("AttackButton", "Button", _button_props("Attack")));
		menu_btns.push_back(_node("SkillButton", "Button", _button_props("Skill")));
		menu_btns.push_back(_node("ItemButton", "Button", _button_props("Item")));
		menu_btns.push_back(_node("FleeButton", "Button", _button_props("Flee", "Button")));
		Array center_kids;
		center_kids.push_back(_node("ActionMenu", "VBoxContainer", Dictionary(), menu_btns));
		root_children.push_back(_node("MenuCenter", "CenterContainer", Dictionary(), center_kids));
	} else { // RACING
		Array top_kids;
		Dictionary top_spacer_l;
		top_spacer_l["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		top_kids.push_back(_node("TopLeftSpace", "Control", top_spacer_l));
		Array center_top;
		center_top.push_back(_node("LapLabel", "Label", _label_props("Lap 1/3", "HUDTitle")));
		center_top.push_back(_node("TimeLabel", "Label", _label_props("00:00.000", "HUDCaption")));
		top_kids.push_back(_node("RaceInfo", "VBoxContainer", Dictionary(), center_top));
		Dictionary top_spacer_r;
		top_spacer_r["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		top_kids.push_back(_node("TopRightSpace", "Control", top_spacer_r));
		root_children.push_back(_node("TopRaceBar", "HBoxContainer", Dictionary(), top_kids));

		Dictionary mid_props;
		mid_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
		mid_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
		root_children.push_back(_node("TrackGap", "Control", mid_props));

		Array bottom_kids;
		bottom_kids.push_back(_node("BrakeButton", "Button", _button_props("Brake", "Button")));
		Dictionary speed_props;
		speed_props["text"] = "0 km/h";
		speed_props["theme_type_variation"] = "HUDTitle";
		speed_props["horizontal_alignment"] = 1; // center
		bottom_kids.push_back(_node("SpeedLabel", "Label", speed_props));
		bottom_kids.push_back(_node("NitroButton", "Button", _button_props("Nitro")));
		root_children.push_back(_node("BottomRaceBar", "HBoxContainer", Dictionary(), bottom_kids));
	}

	Array content_children;
	content_children.push_back(_node("RootLayout", "VBoxContainer", _props_full_rect(), root_children));
	safe_children.push_back(_node("Content", "Control", _props_full_rect(), content_children));

	Dictionary safe_props = _props_full_rect();
	safe_props["theme"] = AIGameThemeFactory::THEME_PATH;

	Array layer_children;
	layer_children.push_back(_node("SafeArea", "MarginContainer", safe_props, safe_children));

	Dictionary layer_props;
	layer_props["layer"] = 20;
	Dictionary root = _node("HUD", "CanvasLayer", layer_props, layer_children);
	root["template_id"] = genre_to_string(genre);
	return root;
}

void AIGameHUDBuilder::_bind_methods() {
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("build_premium_hud_root", "parent", "name", "layer"), &AIGameHUDBuilder::build_premium_hud_root, DEFVAL("HUD"), DEFVAL(20));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("validate_control_layout", "control", "recursive"), &AIGameHUDBuilder::validate_control_layout, DEFVAL(true));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("is_layout_container_class", "class_name"), &AIGameHUDBuilder::is_layout_container_class);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("apply_base_theme_to_control", "control"), &AIGameHUDBuilder::apply_base_theme_to_control);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("list_hud_template_ids"), &AIGameHUDBuilder::list_hud_template_ids);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("get_hud_template_tree", "genre"), &AIGameHUDBuilder::get_hud_template_tree);
}
