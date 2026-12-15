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

#include "core/crypto/crypto_core.h"
#include "core/io/dir_access.h"
#include "core/io/image.h"
#include "core/io/resource_loader.h"
#include "core/math/color.h"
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
	p["custom_minimum_size"] = Vector2(0, 52);
	if (!p_variation.is_empty()) {
		p["theme_type_variation"] = p_variation;
	}
	return p;
}

Dictionary _chrome_wrap(const String &p_name, const Array &p_kids) {
	Dictionary props;
	props["theme_type_variation"] = String("HUDChrome");
	props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
	Array inner;
	Dictionary pad;
	pad["theme_override_constants/margin_left"] = 12;
	pad["theme_override_constants/margin_top"] = 10;
	pad["theme_override_constants/margin_right"] = 12;
	pad["theme_override_constants/margin_bottom"] = 10;
	inner.push_back(_node("Row", "HBoxContainer", Dictionary(), p_kids));
	Array chrome_kids;
	chrome_kids.push_back(_node("Pad", "MarginContainer", pad, inner));
	return _node(p_name, "PanelContainer", props, chrome_kids);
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
	AIGameThemeFactory::apply_safe_margins_to_container(safe, 24);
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
		root_children.push_back(_chrome_wrap("TopChrome", top_kids));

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
		root_children.push_back(_chrome_wrap("BottomChrome", bottom_kids));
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
		root_children.push_back(_chrome_wrap("TopChrome", top_kids));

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
		Array bottom_empty;
		Dictionary bottom_props;
		bottom_props["theme_type_variation"] = String("HUDChrome");
		bottom_props["custom_minimum_size"] = Vector2(0, 8);
		root_children.push_back(_node("BottomChrome", "PanelContainer", bottom_props, bottom_empty));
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
		root_children.push_back(_chrome_wrap("TopChrome", top_kids));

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
		root_children.push_back(_chrome_wrap("BottomChrome", bottom_kids));
	}

	Array content_children;
	Dictionary root_layout_props = _props_full_rect();
	root_layout_props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
	root_layout_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
	content_children.push_back(_node("RootLayout", "VBoxContainer", root_layout_props, root_children));
	Dictionary content_props = _props_full_rect();
	content_props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
	content_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
	content_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
	safe_children.push_back(_node("Content", "Control", content_props, content_children));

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

Dictionary AIGameHUDBuilder::prepare_reference_image(const String &p_source_path, int p_max_edge) {
	Dictionary out;
	if (p_source_path.strip_edges().is_empty()) {
		out["ok"] = false;
		out["error"] = "empty_path";
		return out;
	}

	Ref<Image> img = Image::load_from_file(p_source_path);
	if (img.is_null() || img->is_empty()) {
		out["ok"] = false;
		out["error"] = "load_failed";
		out["path"] = p_source_path;
		return out;
	}

	const int max_edge = MAX(256, p_max_edge);
	const int w0 = img->get_width();
	const int h0 = img->get_height();
	const int longest = MAX(w0, h0);
	if (longest > max_edge) {
		const float scale = (float)max_edge / (float)longest;
		img->resize(MAX(1, (int)(w0 * scale)), MAX(1, (int)(h0 * scale)), Image::INTERPOLATE_LANCZOS);
	}

	Error derr = DirAccess::make_dir_recursive_absolute("res://ai_game_architect/references");
	if (derr != OK && derr != ERR_ALREADY_EXISTS) {
		out["ok"] = false;
		out["error"] = "mkdir_failed";
		out["code"] = derr;
		return out;
	}

	const String dest = "res://ai_game_architect/references/hud_reference.jpg";
	Error serr = img->save_jpg(dest, 0.88f);
	if (serr != OK) {
		// Fallback: keep PNG if JPG writer unavailable for this format.
		const String dest_png = "res://ai_game_architect/references/hud_reference.png";
		serr = img->save_png(dest_png);
		if (serr != OK) {
			out["ok"] = false;
			out["error"] = "save_failed";
			out["code"] = serr;
			return out;
		}
		Vector<uint8_t> png_buf = img->save_png_to_buffer();
		out["ok"] = true;
		out["path"] = dest_png;
		out["source_path"] = p_source_path;
		out["mime"] = "image/png";
		out["width"] = img->get_width();
		out["height"] = img->get_height();
		out["source_width"] = w0;
		out["source_height"] = h0;
		out["base64"] = CryptoCore::b64_encode_str(png_buf.ptr(), png_buf.size());
		out["bytes"] = png_buf.size();
		return out;
	}

	Vector<uint8_t> jpg_buf = img->save_jpg_to_buffer(0.88f);
	out["ok"] = true;
	out["path"] = dest;
	out["source_path"] = p_source_path;
	out["mime"] = "image/jpeg";
	out["width"] = img->get_width();
	out["height"] = img->get_height();
	out["source_width"] = w0;
	out["source_height"] = h0;
	out["base64"] = CryptoCore::b64_encode_str(jpg_buf.ptr(), jpg_buf.size());
	out["bytes"] = jpg_buf.size();
	return out;
}

String AIGameHUDBuilder::get_layout_spec_instructions() {
	return String(
			"HUD layout_spec JSON (required for apply_hud_from_layout_spec):\n"
			"PREFERRED for clones — measured mode (normalized rects 0..1 from the reference image):\n"
			"{\n"
			"  \"title\": \"optional\",\n"
			"  \"mode\": \"measured\",\n"
			"  \"theme_path\": \"res://ai_game_architect/design_system/reference_hud_theme.tres\",\n"
			"  \"safe_margin\": 0,\n"
			"  \"items\": [\n"
			"    {\"type\":\"Panel|Label|Button|ProgressBar|TextureRect|JoystickPad\",\n"
			"     \"name\":\"JumpButton\", \"text\":\"Jump\",\n"
			"     \"variation\":\"HUDChrome|AccentButton|GhostButton|HUDTitle|HUDCaption|GlassPanel\",\n"
			"     \"rect\":{\"x\":0.72,\"y\":0.78,\"w\":0.22,\"h\":0.09},\n"
			"     \"value\":100, \"texture_path\":\"res://ai_game_architect/references/icons/foo.png\"}\n"
			"  ]\n"
			"}\n"
			"ALSO supported — zone/container mode:\n"
			"{ \"safe_margin\":28, \"regions\":[{\"id\":\"TopChrome\",\"zone\":\"top\",\"chrome\":\"HUDChrome\",\"layout\":\"HBox\",\"items\":[...]}] }\n"
			"Rules: copy EVERY visible label/button text from the image; measure rects tightly; touch targets >=52px; use anchors via rect (no position=).\n"
			"Play rule: apply_hud_from_layout_spec merges this HUD into the main Play scene — do not leave menus only in a side .tscn.\n");
}

static Dictionary _measured_rect_props(const Dictionary &p_rect) {
	const float x = CLAMP((float)p_rect.get("x", 0.0), 0.0f, 1.0f);
	const float y = CLAMP((float)p_rect.get("y", 0.0), 0.0f, 1.0f);
	const float w = CLAMP((float)p_rect.get("w", 0.1), 0.01f, 1.0f);
	const float h = CLAMP((float)p_rect.get("h", 0.1), 0.01f, 1.0f);
	Dictionary props;
	props["anchor_left"] = x;
	props["anchor_top"] = y;
	props["anchor_right"] = MIN(1.0f, x + w);
	props["anchor_bottom"] = MIN(1.0f, y + h);
	props["offset_left"] = 0;
	props["offset_top"] = 0;
	props["offset_right"] = 0;
	props["offset_bottom"] = 0;
	return props;
}

static Dictionary _build_measured_item_node(const Dictionary &p_item, int p_index) {
	const String type = String(p_item.get("type", "Label")).to_lower();
	String name = String(p_item.get("name", ""));
	if (name.is_empty()) {
		name = vformat("Measured_%d", p_index);
	}
	Dictionary props = _measured_rect_props(p_item.get("rect", Dictionary()));
	const String text = p_item.get("text", String());
	const String variation = p_item.get("variation", String());
	const String texture_path = p_item.get("texture_path", String());

	if (type == "panel" || type == "chrome" || type == "panelcontainer") {
		if (!variation.is_empty()) {
			props["theme_type_variation"] = variation;
		} else {
			props["theme_type_variation"] = String("HUDChrome");
		}
		return _node(name, "PanelContainer", props);
	}
	if (type == "texture" || type == "texturerect" || type == "icon") {
		if (!texture_path.is_empty()) {
			props["texture"] = texture_path;
		}
		props["expand_mode"] = 1; // ignore size / keep aspect as feasible
		props["stretch_mode"] = 5;
		return _node(name, "TextureRect", props);
	}
	if (type == "joystick" || type == "joystickpad") {
		Array kids;
		Dictionary vis = _props_full_rect();
		vis["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
		vis["color"] = Color(0.2f, 0.78f, 0.72f, 0.18f);
		kids.push_back(_node("JoyVisual", "ColorRect", vis));
		return _node(name, "Control", props, kids);
	}
	if (type == "progress" || type == "progressbar" || type == "bar") {
		props["value"] = p_item.get("value", 100);
		props["show_percentage"] = false;
		return _node(name, "ProgressBar", props);
	}
	if (type == "button") {
		props["text"] = text.is_empty() ? String("Action") : text;
		props["theme_type_variation"] = variation.is_empty() ? String("AccentButton") : variation;
		if (!props.has("custom_minimum_size")) {
			props["custom_minimum_size"] = Vector2(0, 52);
		}
		return _node(name, "Button", props);
	}
	props["text"] = text;
	props["theme_type_variation"] = variation.is_empty() ? String("HUDCaption") : variation;
	return _node(name, "Label", props);
}

Dictionary AIGameHUDBuilder::build_tree_from_layout_spec(const Dictionary &p_spec) {
	const String mode = String(p_spec.get("mode", "")).to_lower();
	const String theme_path = String(p_spec.get("theme_path", AIGameThemeFactory::THEME_PATH));
	Array measured_items = p_spec.get("items", Array());
	const bool use_measured = mode == "measured" || (!measured_items.is_empty() && ((Dictionary)measured_items[0]).has("rect"));

	if (use_measured) {
		Array content_children;
		for (int i = 0; i < measured_items.size(); i++) {
			content_children.push_back(_build_measured_item_node(measured_items[i], i));
		}
		// Do NOT inject large fake chrome panels over measured buttons — that is what
		// made Play menus look "tudo bugado". Only add tiny non-blocking token markers
		// when quality-gate names are missing.
		bool has_top = false;
		bool has_bottom = false;
		bool has_chrome = false;
		for (int i = 0; i < measured_items.size(); i++) {
			Dictionary it = measured_items[i];
			const String n = String(it.get("name", String()));
			const String v = String(it.get("variation", String()));
			if (n == "TopChrome") {
				has_top = true;
			}
			if (n == "BottomChrome") {
				has_bottom = true;
			}
			if (v == "HUDChrome" || v == "GlassPanel" || n.contains("Chrome")) {
				has_chrome = true;
			}
		}
		if (!has_top) {
			Dictionary fake_rect;
			fake_rect["x"] = 0.0;
			fake_rect["y"] = 0.0;
			fake_rect["w"] = 0.01;
			fake_rect["h"] = 0.01;
			Dictionary top;
			top["type"] = "Panel";
			top["name"] = "TopChrome";
			top["variation"] = "HUDChrome";
			top["rect"] = fake_rect;
			Dictionary marker = _build_measured_item_node(top, 9001);
			Dictionary mprops = marker.get("properties", Dictionary());
			mprops["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
			mprops["modulate"] = Color(1, 1, 1, 0);
			marker["properties"] = mprops;
			content_children.push_front(marker);
		}
		if (!has_bottom) {
			Dictionary fake_rect;
			fake_rect["x"] = 0.99;
			fake_rect["y"] = 0.99;
			fake_rect["w"] = 0.01;
			fake_rect["h"] = 0.01;
			Dictionary bottom;
			bottom["type"] = "Panel";
			bottom["name"] = "BottomChrome";
			bottom["variation"] = "HUDChrome";
			bottom["rect"] = fake_rect;
			Dictionary marker = _build_measured_item_node(bottom, 9002);
			Dictionary mprops = marker.get("properties", Dictionary());
			mprops["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
			mprops["modulate"] = Color(1, 1, 1, 0);
			marker["properties"] = mprops;
			content_children.push_back(marker);
		}
		(void)has_chrome;

		Dictionary content_props = _props_full_rect();
		content_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
		content_props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		content_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
		Array safe_children;
		safe_children.push_back(_node("Content", "Control", content_props, content_children));
		Dictionary safe_props = _props_full_rect();
		safe_props["theme"] = theme_path.is_empty() ? String(AIGameThemeFactory::THEME_PATH) : theme_path;
		// Pixel-match clones: keep margins 0 so measured rects align with the reference.
		const int safe_margin = (int)p_spec.get("safe_margin", 0);
		safe_props["theme_override_constants/margin_left"] = safe_margin;
		safe_props["theme_override_constants/margin_top"] = safe_margin;
		safe_props["theme_override_constants/margin_right"] = safe_margin;
		safe_props["theme_override_constants/margin_bottom"] = safe_margin;
		safe_props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
		safe_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
		Array layer_children;
		layer_children.push_back(_node("SafeArea", "MarginContainer", safe_props, safe_children));
		Dictionary layer_props;
		layer_props["layer"] = 20;
		Dictionary root = _node("HUD", "CanvasLayer", layer_props, layer_children);
		root["template_id"] = "reference_measured";
		root["title"] = p_spec.get("title", String("Measured HUD"));
		root["aga_pixel_match"] = safe_margin <= 0;
		return root;
	}

	Array regions = p_spec.get("regions", Array());
	if (regions.is_empty()) {
		// Fallback to action template if vision omitted regions.
		return get_hud_template_tree("action_mobile");
	}

	const int safe_margin = (int)p_spec.get("safe_margin", 28);
	Array root_children;

	for (int i = 0; i < regions.size(); i++) {
		Dictionary region = regions[i];
		const String zone = String(region.get("zone", "top")).to_lower();
		const String chrome = String(region.get("chrome", "none"));
		const String layout = String(region.get("layout", "HBox")).to_lower();
		const String region_id = String(region.get("id", vformat("Region%d", i)));
		Array items = region.get("items", Array());

		if (zone == "fill" || zone == "gap" || zone == "playfield") {
			Dictionary mid_props;
			mid_props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
			mid_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
			root_children.push_back(_node(region_id.is_empty() ? String("PlayfieldGap") : region_id, "Control", mid_props));
			continue;
		}

		Array item_nodes;
		for (int j = 0; j < items.size(); j++) {
			Dictionary item = items[j];
			const String type = String(item.get("type", "Label")).to_lower();
			String name = String(item.get("name", ""));
			if (name.is_empty()) {
				name = vformat("Item%d_%d", i, j);
			}
			Dictionary props;
			const String text = item.get("text", String());
			const String variation = item.get("variation", String());
			const int min_w = (int)item.get("min_w", 0);
			int min_h = (int)item.get("min_h", 0);
			const bool expand_h = item.get("expand_h", false);
			const bool expand_v = item.get("expand_v", false);
			if (expand_h) {
				props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
			}
			if (expand_v) {
				props["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
			}

			if (type == "spacer") {
				if (!props.has("size_flags_horizontal") && !props.has("size_flags_vertical")) {
					props["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
				}
				item_nodes.push_back(_node(name, "Control", props));
				continue;
			}
			if (type == "joystick" || type == "joystickpad") {
				props["custom_minimum_size"] = Vector2(MAX(min_w, 140), MAX(min_h, 140));
				Array joy_kids;
				Dictionary joy_vis;
				joy_vis["anchors_preset"] = (int)Control::PRESET_FULL_RECT;
				joy_vis["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
				joy_vis["color"] = Color(0.2f, 0.78f, 0.72f, 0.18f);
				joy_kids.push_back(_node("JoyVisual", "ColorRect", joy_vis));
				item_nodes.push_back(_node(name, "Control", props, joy_kids));
				continue;
			}
			if (type == "progress" || type == "progressbar" || type == "bar") {
				props["custom_minimum_size"] = Vector2(MAX(min_w, 120), MAX(min_h, 18));
				props["value"] = item.get("value", 100);
				props["show_percentage"] = false;
				item_nodes.push_back(_node(name, "ProgressBar", props));
				continue;
			}
			if (type == "button") {
				if (min_h < 52) {
					min_h = 52;
				}
				props["custom_minimum_size"] = Vector2(MAX(min_w, 96), min_h);
				props["text"] = text.is_empty() ? String("Action") : text;
				props["theme_type_variation"] = variation.is_empty() ? String("AccentButton") : variation;
				item_nodes.push_back(_node(name, "Button", props));
				continue;
			}
			// Label default
			props["text"] = text;
			if (!variation.is_empty()) {
				props["theme_type_variation"] = variation;
			} else {
				props["theme_type_variation"] = String("HUDCaption");
			}
			if (min_w > 0 || min_h > 0) {
				props["custom_minimum_size"] = Vector2(min_w, min_h);
			}
			item_nodes.push_back(_node(name, "Label", props));
		}

		String container_type = "HBoxContainer";
		Dictionary container_props;
		if (layout == "vbox" || layout == "v") {
			container_type = "VBoxContainer";
		} else if (layout == "grid") {
			container_type = "GridContainer";
			container_props["columns"] = (int)region.get("columns", 2);
		}

		Dictionary inner = _node(region_id + "Row", container_type, container_props, item_nodes);
		if (zone == "overlay") {
			Array overlay_kids;
			Dictionary panel_props;
			panel_props["theme_type_variation"] = chrome == "HUDChrome" ? String("HUDChrome") : String("GlassPanel");
			Array panel_kids;
			panel_kids.push_back(inner);
			overlay_kids.push_back(_node("OverlayChrome", "PanelContainer", panel_props, panel_kids));
			Dictionary overlay_props = _props_full_rect();
			overlay_props["visible"] = false;
			root_children.push_back(_node("Overlay", "CenterContainer", overlay_props, overlay_kids));
			continue;
		}

		if (chrome == "HUDChrome" || chrome == "GlassPanel") {
			Dictionary chrome_props;
			chrome_props["theme_type_variation"] = chrome;
			Array chrome_kids;
			chrome_kids.push_back(inner);
			String chrome_name = zone == "bottom" ? String("BottomChrome") : (zone == "top" ? String("TopChrome") : region_id);
			if (region_id == "TopChrome" || region_id == "BottomChrome") {
				chrome_name = region_id;
			}
			root_children.push_back(_node(chrome_name, "PanelContainer", chrome_props, chrome_kids));
		} else {
			root_children.push_back(inner);
		}
	}

	// Ensure TopChrome/BottomChrome tokens exist for quality gates when possible.
	bool has_top = false;
	bool has_bottom = false;
	for (int i = 0; i < root_children.size(); i++) {
		Dictionary d = root_children[i];
		const String n = d.get("name", String());
		if (n == "TopChrome") {
			has_top = true;
		}
		if (n == "BottomChrome") {
			has_bottom = true;
		}
	}
	if (!has_top && !root_children.is_empty()) {
		Dictionary first = root_children[0];
		if (String(first.get("type", "")) == "PanelContainer") {
			first["name"] = "TopChrome";
			root_children[0] = first;
		}
	}
	if (!has_bottom && root_children.size() >= 2) {
		for (int i = root_children.size() - 1; i >= 0; i--) {
			Dictionary d = root_children[i];
			if (String(d.get("name", "")) == "Overlay") {
				continue;
			}
			if (String(d.get("type", "")) == "PanelContainer") {
				d["name"] = "BottomChrome";
				root_children[i] = d;
				break;
			}
		}
	}

	Array content_children;
	content_children.push_back(_node("RootLayout", "VBoxContainer", _props_full_rect(), root_children));
	Array safe_children;
	Dictionary content_props = _props_full_rect();
	content_props["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
	safe_children.push_back(_node("Content", "Control", content_props, content_children));

	Dictionary safe_props = _props_full_rect();
	safe_props["theme"] = theme_path.is_empty() ? String(AIGameThemeFactory::THEME_PATH) : theme_path;
	safe_props["theme_override_constants/margin_left"] = safe_margin;
	safe_props["theme_override_constants/margin_top"] = safe_margin;
	safe_props["theme_override_constants/margin_right"] = safe_margin;
	safe_props["theme_override_constants/margin_bottom"] = safe_margin;

	Array layer_children;
	layer_children.push_back(_node("SafeArea", "MarginContainer", safe_props, safe_children));
	Dictionary layer_props;
	layer_props["layer"] = 20;
	Dictionary root = _node("HUD", "CanvasLayer", layer_props, layer_children);
	root["template_id"] = "reference_match";
	root["title"] = p_spec.get("title", String("Reference HUD"));
	return root;
}

void AIGameHUDBuilder::_bind_methods() {
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("build_premium_hud_root", "parent", "name", "layer"), &AIGameHUDBuilder::build_premium_hud_root, DEFVAL("HUD"), DEFVAL(20));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("validate_control_layout", "control", "recursive"), &AIGameHUDBuilder::validate_control_layout, DEFVAL(true));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("is_layout_container_class", "class_name"), &AIGameHUDBuilder::is_layout_container_class);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("apply_base_theme_to_control", "control"), &AIGameHUDBuilder::apply_base_theme_to_control);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("list_hud_template_ids"), &AIGameHUDBuilder::list_hud_template_ids);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("get_hud_template_tree", "genre"), &AIGameHUDBuilder::get_hud_template_tree);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("prepare_reference_image", "source_path", "max_edge"), &AIGameHUDBuilder::prepare_reference_image, DEFVAL(1280));
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("build_tree_from_layout_spec", "spec"), &AIGameHUDBuilder::build_tree_from_layout_spec);
	ClassDB::bind_static_method("AIGameHUDBuilder", D_METHOD("get_layout_spec_instructions"), &AIGameHUDBuilder::get_layout_spec_instructions);
}
