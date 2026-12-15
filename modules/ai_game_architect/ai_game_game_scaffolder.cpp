/**************************************************************************/
/*  ai_game_game_scaffolder.cpp                                           */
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

#include "ai_game_game_scaffolder.h"

#include "ai_game_aaaa_pack.h"
#include "ai_game_hud_builder.h"
#include "ai_game_theme_factory.h"

#include "core/object/class_db.h"
#include "scene/gui/control.h"

namespace {
Dictionary _node(const String &p_name, const String &p_type, const Dictionary &p_props = Dictionary(), const Array &p_children = Array(), const String &p_script = String()) {
	Dictionary d;
	d["name"] = p_name;
	d["type"] = p_type;
	if (!p_props.is_empty()) {
		d["properties"] = p_props;
	}
	if (!p_children.is_empty()) {
		d["children"] = p_children;
	}
	if (!p_script.is_empty()) {
		d["script"] = p_script;
	}
	return d;
}

Dictionary _btn(const String &p_text) {
	Dictionary p;
	p["text"] = p_text;
	p["custom_minimum_size"] = Vector2(0, 52);
	p["theme_type_variation"] = "AccentButton";
	return p;
}

Dictionary _label(const String &p_text, const String &p_variation = "HUDCaption") {
	Dictionary p;
	p["text"] = p_text;
	p["theme_type_variation"] = p_variation;
	return p;
}
} // namespace

PackedStringArray AIGameGameScaffolder::list_game_template_ids() {
	PackedStringArray ids;
	ids.push_back("action_mobile");
	ids.push_back("rpg_adventure");
	ids.push_back("racing");
	return ids;
}

String AIGameGameScaffolder::normalize_genre(const String &p_genre) {
	return AIGameHUDBuilder::genre_to_string(AIGameHUDBuilder::genre_from_string(p_genre));
}

Dictionary AIGameGameScaffolder::describe_template(const String &p_genre) {
	const String g = normalize_genre(p_genre);
	Dictionary d;
	d["id"] = g;
	if (g == "rpg_adventure") {
		d["title"] = "Mobile RPG skirmish";
		d["pitch"] = "AAAA: 3-wave touch combat, HP/MP, Attack/Skill/Item/Flee, win/lose overlay, studio HUD chrome.";
	} else if (g == "racing") {
		d["title"] = "Mobile lane racer";
		d["pitch"] = "AAAA: steer/brake/nitro, 3 laps, soft walls, finish overlay, studio HUD chrome.";
	} else {
		d["title"] = "Mobile action platformer";
		d["pitch"] = "AAAA: platforms, enemies, coins, goal, joystick, pause/win-lose, HUDChrome glass bars.";
	}
	d["native"] = true;
	d["platform_focus"] = "android_phone";
	Array outputs;
	outputs.push_back("res://scripts/player.gd");
	outputs.push_back("res://scripts/hud_controller.gd");
	outputs.push_back("res://scenes/main.tscn");
	outputs.push_back(AIGameThemeFactory::THEME_PATH);
	d["outputs"] = outputs;
	return d;
}

String AIGameGameScaffolder::player_script_source(const String &p_genre) {
	const String g = normalize_genre(p_genre);
	if (g == "rpg_adventure") {
		return AIGameAAAAPack::rpg_player_script();
	}
	if (g == "racing") {
		return AIGameAAAAPack::racing_player_script();
	}
	return AIGameAAAAPack::action_player_script();
}

String AIGameGameScaffolder::hud_script_source(const String &p_genre) {
	const String g = normalize_genre(p_genre);
	if (g == "rpg_adventure") {
		return AIGameAAAAPack::rpg_hud_script();
	}
	if (g == "racing") {
		return AIGameAAAAPack::racing_hud_script();
	}
	return AIGameAAAAPack::action_hud_script();
}

String AIGameGameScaffolder::build_main_scene_tscn(const String &p_genre, const String &p_game_title) {
	const String g = normalize_genre(p_genre);
	const String title = p_game_title.is_empty() ? String("Mobile Game") : p_game_title;
	if (g == "rpg_adventure") {
		return AIGameAAAAPack::rpg_main_scene_tscn(title);
	}
	if (g == "racing") {
		return AIGameAAAAPack::racing_main_scene_tscn(title);
	}
	return AIGameAAAAPack::action_main_scene_tscn(title);
}

Dictionary AIGameGameScaffolder::build_game_scene_tree(const String &p_genre, const String &p_game_title) {
	const String g = normalize_genre(p_genre);
	Dictionary hud = AIGameHUDBuilder::get_hud_template_tree(g);
	// Upgrade action_mobile HUD with explicit left/right pads for phones.
	if (g == "action_mobile") {
		Array layer_children = hud.get("children", Array());
		if (!layer_children.is_empty()) {
			Dictionary safe = layer_children[0];
			Array safe_children = safe.get("children", Array());
			if (!safe_children.is_empty()) {
				Dictionary content = safe_children[0];
				Array content_children = content.get("children", Array());
				if (!content_children.is_empty()) {
					Dictionary root_layout = content_children[0];
					// Rebuild bottom bar with Left/Right pads.
					Array top_kids;
					top_kids.push_back(_node("HealthLabel", "Label", _label("HP 100", "HUDTitle")));
					Dictionary bar;
					bar["custom_minimum_size"] = Vector2(160, 18);
					bar["value"] = 100;
					bar["show_percentage"] = false;
					top_kids.push_back(_node("HealthBar", "ProgressBar", bar));
					Dictionary spacer;
					spacer["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
					top_kids.push_back(_node("TopSpacer", "Control", spacer));
					top_kids.push_back(_node("ScoreLabel", "Label", _label("Score 0")));
					Array left_btns;
					left_btns.push_back(_node("LeftButton", "Button", _btn("◀")));
					left_btns.push_back(_node("RightButton", "Button", _btn("▶")));
					left_btns.push_back(_node("JumpButton", "Button", _btn("Jump")));
					left_btns.push_back(_node("DashButton", "Button", _btn("Dash")));
					Array right_btns;
					right_btns.push_back(_node("FireButton", "Button", _btn("Fire")));
					right_btns.push_back(_node("ReloadButton", "Button", _btn("Reload")));
					Array bottom_kids;
					bottom_kids.push_back(_node("LeftActions", "VBoxContainer", Dictionary(), left_btns));
					Dictionary bottom_spacer;
					bottom_spacer["size_flags_horizontal"] = (int)Control::SIZE_EXPAND_FILL;
					bottom_kids.push_back(_node("BottomSpacer", "Control", bottom_spacer));
					bottom_kids.push_back(_node("RightActions", "VBoxContainer", Dictionary(), right_btns));
					Dictionary mid;
					mid["size_flags_vertical"] = (int)Control::SIZE_EXPAND_FILL;
					mid["mouse_filter"] = (int)Control::MOUSE_FILTER_IGNORE;
					Array new_root;
					new_root.push_back(_node("TopBar", "HBoxContainer", Dictionary(), top_kids));
					new_root.push_back(_node("PlayfieldGap", "Control", mid));
					new_root.push_back(_node("BottomBar", "HBoxContainer", Dictionary(), bottom_kids));
					root_layout["children"] = new_root;
					content_children[0] = root_layout;
					content["children"] = content_children;
					safe_children[0] = content;
					safe["children"] = safe_children;
					layer_children[0] = safe;
					hud["children"] = layer_children;
				}
			}
		}
	} else if (g == "rpg_adventure") {
		// Inject battle log label into template root layout.
		Array layer_children = hud.get("children", Array());
		if (!layer_children.is_empty()) {
			Dictionary safe = layer_children[0];
			Array safe_children = safe.get("children", Array());
			if (!safe_children.is_empty()) {
				Dictionary content = safe_children[0];
				Array content_children = content.get("children", Array());
				if (!content_children.is_empty()) {
					Dictionary root_layout = content_children[0];
					Array root_kids = root_layout.get("children", Array());
					root_kids.push_back(_node("LogLabel", "Label", _label("Ready", "HUDCaption")));
					root_layout["children"] = root_kids;
					content_children[0] = root_layout;
					content["children"] = content_children;
					safe_children[0] = content;
					safe["children"] = safe_children;
					layer_children[0] = safe;
					hud["children"] = layer_children;
				}
			}
		}
	}

	hud["script"] = "res://scripts/hud_controller.gd";
	Dictionary title_props;
	title_props["text"] = p_game_title.is_empty() ? String("Mobile Game") : p_game_title;

	Array world_children;
	if (g == "rpg_adventure") {
		Array hero_kids;
		Dictionary hero_visual;
		hero_visual["color"] = Color(0.2f, 0.78f, 0.72f, 1.0f);
		Dictionary hero_rect;
		hero_rect["custom_minimum_size"] = Vector2(48, 64);
		hero_kids.push_back(_node("Body", "ColorRect", hero_rect));
		world_children.push_back(_node("Hero", "Node2D", Dictionary(), hero_kids, "res://scripts/player.gd"));
		Array foe_kids;
		Dictionary foe_rect;
		foe_rect["custom_minimum_size"] = Vector2(48, 64);
		foe_rect["color"] = Color(0.92f, 0.32f, 0.38f, 1.0f);
		foe_kids.push_back(_node("Body", "ColorRect", foe_rect));
		Dictionary foe_props;
		foe_props["position"] = Vector2(420, 360);
		world_children.push_back(_node("Enemy", "Node2D", foe_props, foe_kids));
	} else if (g == "racing") {
		Array track_kids;
		Dictionary road;
		road["color"] = Color(0.12f, 0.14f, 0.18f, 1.0f);
		road["custom_minimum_size"] = Vector2(720, 900);
		track_kids.push_back(_node("Road", "ColorRect", road));
		Dictionary car;
		car["color"] = Color(0.2f, 0.78f, 0.72f, 1.0f);
		car["custom_minimum_size"] = Vector2(36, 56);
		track_kids.push_back(_node("Car", "ColorRect", car));
		world_children.push_back(_node("Track", "Node2D", Dictionary(), track_kids, "res://scripts/player.gd"));
	} else {
		Array floor_kids;
		Dictionary floor_shape; // marker only; collision added as ColorRect visual + StaticBody via CharacterBody world
		floor_shape["color"] = Color(0.12f, 0.16f, 0.22f, 1.0f);
		floor_shape["custom_minimum_size"] = Vector2(1600, 40);
		floor_kids.push_back(_node("FloorVisual", "ColorRect", floor_shape));
		Dictionary floor_props;
		floor_props["position"] = Vector2(640, 680);
		world_children.push_back(_node("Floor", "StaticBody2D", floor_props, floor_kids));

		Array player_kids;
		Dictionary body;
		body["color"] = Color(0.2f, 0.78f, 0.72f, 1.0f);
		body["custom_minimum_size"] = Vector2(28, 40);
		player_kids.push_back(_node("Body", "ColorRect", body));
		player_kids.push_back(_node("Camera2D", "Camera2D", Dictionary()));
		Dictionary player_props;
		player_props["position"] = Vector2(180, 520);
		world_children.push_back(_node("Player", "CharacterBody2D", player_props, player_kids, "res://scripts/player.gd"));
	}

	Array root_children;
	root_children.push_back(_node("World", "Node2D", Dictionary(), world_children));
	root_children.push_back(hud);

	Dictionary root = _node("Main", "Node2D", Dictionary(), root_children);
	root["template_id"] = g;
	root["game_title"] = p_game_title;
	return root;
}

void AIGameGameScaffolder::_bind_methods() {
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("list_game_template_ids"), &AIGameGameScaffolder::list_game_template_ids);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("normalize_genre", "genre"), &AIGameGameScaffolder::normalize_genre);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("player_script_source", "genre"), &AIGameGameScaffolder::player_script_source);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("hud_script_source", "genre"), &AIGameGameScaffolder::hud_script_source);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("build_game_scene_tree", "genre", "game_title"), &AIGameGameScaffolder::build_game_scene_tree);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("build_main_scene_tscn", "genre", "game_title"), &AIGameGameScaffolder::build_main_scene_tscn);
	ClassDB::bind_static_method("AIGameGameScaffolder", D_METHOD("describe_template", "genre"), &AIGameGameScaffolder::describe_template);
}
