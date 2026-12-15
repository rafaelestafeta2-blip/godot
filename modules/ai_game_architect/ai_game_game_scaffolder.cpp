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
		d["pitch"] = "Turn-style touch combat loop with party HP/MP bars and action menu.";
	} else if (g == "racing") {
		d["title"] = "Mobile endless racer";
		d["pitch"] = "Lane racer with brake/nitro touch controls, lap/time HUD, native 2D.";
	} else {
		d["title"] = "Mobile action platformer";
		d["pitch"] = "Side-view platformer with jump/dash/fire and left/right touch pads.";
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
		return String(
				"extends Node2D\n"
				"\n"
				"signal health_changed(value: int)\n"
				"signal mana_changed(value: int)\n"
				"signal score_changed(value: int)\n"
				"signal log_message(text: String)\n"
				"\n"
				"@export var max_health: int = 100\n"
				"@export var max_mana: int = 80\n"
				"\n"
				"var health: int = 100\n"
				"var mana: int = 80\n"
				"var score: int = 0\n"
				"var enemy_hp: int = 60\n"
				"\n"
				"func _ready() -> void:\n"
				"\thealth = max_health\n"
				"\tmana = max_mana\n"
				"\thealth_changed.emit(health)\n"
				"\tmana_changed.emit(mana)\n"
				"\tscore_changed.emit(score)\n"
				"\tlog_message.emit(\"Battle start\")\n"
				"\n"
				"func on_attack() -> void:\n"
				"\tenemy_hp = maxi(0, enemy_hp - 12)\n"
				"\tscore += 8\n"
				"\tscore_changed.emit(score)\n"
				"\tlog_message.emit(\"Attack hits. Enemy HP %d\" % enemy_hp)\n"
				"\t_enemy_counter()\n"
				"\n"
				"func on_skill() -> void:\n"
				"\tif mana < 15:\n"
				"\t\tlog_message.emit(\"Not enough MP\")\n"
				"\t\treturn\n"
				"\tmana -= 15\n"
				"\tmana_changed.emit(mana)\n"
				"\tenemy_hp = maxi(0, enemy_hp - 28)\n"
				"\tscore += 18\n"
				"\tscore_changed.emit(score)\n"
				"\tlog_message.emit(\"Skill bang. Enemy HP %d\" % enemy_hp)\n"
				"\t_enemy_counter()\n"
				"\n"
				"func on_item() -> void:\n"
				"\thealth = mini(max_health, health + 22)\n"
				"\thealth_changed.emit(health)\n"
				"\tlog_message.emit(\"Potion +22 HP\")\n"
				"\n"
				"func on_flee() -> void:\n"
				"\tlog_message.emit(\"Escaped the skirmish\")\n"
				"\n"
				"func _enemy_counter() -> void:\n"
				"\tif enemy_hp <= 0:\n"
				"\t\tscore += 50\n"
				"\t\tscore_changed.emit(score)\n"
				"\t\tlog_message.emit(\"Victory!\")\n"
				"\t\tenemy_hp = 60\n"
				"\t\treturn\n"
				"\thealth = maxi(0, health - 8)\n"
				"\thealth_changed.emit(health)\n"
				"\tlog_message.emit(\"Enemy strikes. HP %d\" % health)\n");
	}
	if (g == "racing") {
		return String(
				"extends Node2D\n"
				"\n"
				"signal speed_changed(kmh: int)\n"
				"signal lap_changed(lap: int)\n"
				"signal time_changed(text: String)\n"
				"\n"
				"@export var acceleration: float = 38.0\n"
				"@export var brake_force: float = 55.0\n"
				"@export var max_speed: float = 220.0\n"
				"\n"
				"var speed: float = 0.0\n"
				"var nitro: float = 1.0\n"
				"var braking: bool = false\n"
				"var nitro_active: bool = false\n"
				"var lap: int = 1\n"
				"var distance: float = 0.0\n"
				"var elapsed: float = 0.0\n"
				"\n"
				"func _process(delta: float) -> void:\n"
				"\tvar target_accel := acceleration\n"
				"\tif nitro_active and nitro > 0.0:\n"
				"\t\ttarget_accel *= 1.8\n"
				"\t\tnitro = maxf(0.0, nitro - delta * 0.35)\n"
				"\telse:\n"
				"\t\tnitro_active = false\n"
				"\t\tnitro = minf(1.0, nitro + delta * 0.12)\n"
				"\tif braking:\n"
				"\t\tspeed = maxf(0.0, speed - brake_force * delta)\n"
				"\telse:\n"
				"\t\tspeed = minf(max_speed, speed + target_accel * delta)\n"
				"\tdistance += speed * delta\n"
				"\telapsed += delta\n"
				"\tif distance > 1200.0:\n"
				"\t\tdistance = 0.0\n"
				"\t\tlap += 1\n"
				"\t\tlap_changed.emit(lap)\n"
				"\tspeed_changed.emit(int(speed))\n"
				"\tvar m := int(elapsed) / 60\n"
				"\tvar s := int(elapsed) % 60\n"
				"\tvar ms := int((elapsed - floorf(elapsed)) * 1000.0)\n"
				"\ttime_changed.emit(\"%02d:%02d.%03d\" % [m, s, ms])\n"
				"\tvar car := get_node_or_null(\"Car\") as Control\n"
				"\tif car:\n"
				"\t\tcar.position = Vector2(180.0 + sin(elapsed * 2.0) * 12.0, 420.0 - clampf(speed * 0.15, 0.0, 40.0))\n"
				"\n"
				"func on_brake(pressed: bool) -> void:\n"
				"\tbraking = pressed\n"
				"\n"
				"func on_nitro() -> void:\n"
				"\tif nitro > 0.2:\n"
				"\t\tnitro_active = true\n");
	}
	// action_mobile platformer
	return String(
			"extends CharacterBody2D\n"
			"\n"
			"signal health_changed(value: int)\n"
			"signal score_changed(value: int)\n"
			"\n"
			"@export var move_speed: float = 230.0\n"
			"@export var jump_velocity: float = -430.0\n"
			"@export var gravity: float = 980.0\n"
			"\n"
			"var health: int = 100\n"
			"var score: int = 0\n"
			"var _move_axis: float = 0.0\n"
			"var _jump_queued: bool = false\n"
			"var _dash_cd: float = 0.0\n"
			"\n"
			"func _ready() -> void:\n"
			"\thealth_changed.emit(health)\n"
			"\tscore_changed.emit(score)\n"
			"\n"
			"func _physics_process(delta: float) -> void:\n"
			"\tif not is_on_floor():\n"
			"\t\tvelocity.y += gravity * delta\n"
			"\tvar axis := _move_axis\n"
			"\tif Input.is_action_pressed(\"ui_left\"):\n"
			"\t\taxis = -1.0\n"
			"\telif Input.is_action_pressed(\"ui_right\"):\n"
			"\t\taxis = 1.0\n"
			"\tvelocity.x = axis * move_speed\n"
			"\tif (_jump_queued or Input.is_action_just_pressed(\"ui_accept\")) and is_on_floor():\n"
			"\t\tvelocity.y = jump_velocity\n"
			"\t_jump_queued = false\n"
			"\tif _dash_cd > 0.0:\n"
			"\t\t_dash_cd -= delta\n"
			"\tmove_and_slide()\n"
			"\tif global_position.y > 900.0:\n"
			"\t\tglobal_position = Vector2(180, 420)\n"
			"\t\tvelocity = Vector2.ZERO\n"
			"\t\ttake_damage(15)\n"
			"\n"
			"func on_move(axis: float) -> void:\n"
			"\t_move_axis = clampf(axis, -1.0, 1.0)\n"
			"\n"
			"func on_jump() -> void:\n"
			"\t_jump_queued = true\n"
			"\n"
			"func on_dash() -> void:\n"
			"\tif _dash_cd > 0.0:\n"
			"\t\treturn\n"
			"\tvar dir := signf(_move_axis if absf(_move_axis) > 0.1 else 1.0)\n"
			"\tvelocity.x = dir * move_speed * 2.3\n"
			"\t_dash_cd = 0.45\n"
			"\n"
			"func on_fire() -> void:\n"
			"\tscore += 10\n"
			"\tscore_changed.emit(score)\n"
			"\n"
			"func take_damage(amount: int) -> void:\n"
			"\thealth = maxi(0, health - amount)\n"
			"\thealth_changed.emit(health)\n");
}

String AIGameGameScaffolder::hud_script_source(const String &p_genre) {
	const String g = normalize_genre(p_genre);
	if (g == "rpg_adventure") {
		return String(
				"extends CanvasLayer\n"
				"\n"
				"@onready var party_label: Label = $SafeArea/Content/RootLayout/StatusRow/PartyLabel\n"
				"@onready var hp_bar: ProgressBar = $SafeArea/Content/RootLayout/StatusRow/HPBar\n"
				"@onready var mp_bar: ProgressBar = $SafeArea/Content/RootLayout/StatusRow/MPBar\n"
				"@onready var log_label: Label = $SafeArea/Content/RootLayout/LogLabel\n"
				"@onready var attack_button: Button = $SafeArea/Content/RootLayout/MenuCenter/ActionMenu/AttackButton\n"
				"@onready var skill_button: Button = $SafeArea/Content/RootLayout/MenuCenter/ActionMenu/SkillButton\n"
				"@onready var item_button: Button = $SafeArea/Content/RootLayout/MenuCenter/ActionMenu/ItemButton\n"
				"@onready var flee_button: Button = $SafeArea/Content/RootLayout/MenuCenter/ActionMenu/FleeButton\n"
				"\n"
				"@export var player_path: NodePath = ^\"../World/Hero\"\n"
				"var _player: Node\n"
				"\n"
				"func _ready() -> void:\n"
				"\t_player = get_node_or_null(player_path)\n"
				"\tattack_button.pressed.connect(func() -> void: _call(\"on_attack\"))\n"
				"\tskill_button.pressed.connect(func() -> void: _call(\"on_skill\"))\n"
				"\titem_button.pressed.connect(func() -> void: _call(\"on_item\"))\n"
				"\tflee_button.pressed.connect(func() -> void: _call(\"on_flee\"))\n"
				"\tif _player:\n"
				"\t\tif _player.has_signal(\"health_changed\"):\n"
				"\t\t\t_player.health_changed.connect(func(v: int) -> void: hp_bar.value = float(v))\n"
				"\t\tif _player.has_signal(\"mana_changed\"):\n"
				"\t\t\t_player.mana_changed.connect(func(v: int) -> void: mp_bar.value = float(v))\n"
				"\t\tif _player.has_signal(\"log_message\"):\n"
				"\t\t\t_player.log_message.connect(func(t: String) -> void: log_label.text = t)\n"
				"\n"
				"func _call(method_name: String) -> void:\n"
				"\tif _player and _player.has_method(method_name):\n"
				"\t\t_player.call(method_name)\n");
	}
	if (g == "racing") {
		return String(
				"extends CanvasLayer\n"
				"\n"
				"@onready var lap_label: Label = $SafeArea/Content/RootLayout/TopRaceBar/RaceInfo/LapLabel\n"
				"@onready var time_label: Label = $SafeArea/Content/RootLayout/TopRaceBar/RaceInfo/TimeLabel\n"
				"@onready var speed_label: Label = $SafeArea/Content/RootLayout/BottomRaceBar/SpeedLabel\n"
				"@onready var brake_button: Button = $SafeArea/Content/RootLayout/BottomRaceBar/BrakeButton\n"
				"@onready var nitro_button: Button = $SafeArea/Content/RootLayout/BottomRaceBar/NitroButton\n"
				"\n"
				"@export var player_path: NodePath = ^\"../World/Track\"\n"
				"var _player: Node\n"
				"\n"
				"func _ready() -> void:\n"
				"\t_player = get_node_or_null(player_path)\n"
				"\tbrake_button.button_down.connect(func() -> void: _brake(true))\n"
				"\tbrake_button.button_up.connect(func() -> void: _brake(false))\n"
				"\tnitro_button.pressed.connect(func() -> void:\n"
				"\t\tif _player and _player.has_method(\"on_nitro\"):\n"
				"\t\t\t_player.on_nitro()\n"
				"\t)\n"
				"\tif _player:\n"
				"\t\tif _player.has_signal(\"speed_changed\"):\n"
				"\t\t\t_player.speed_changed.connect(func(v: int) -> void: speed_label.text = \"%d km/h\" % v)\n"
				"\t\tif _player.has_signal(\"lap_changed\"):\n"
				"\t\t\t_player.lap_changed.connect(func(v: int) -> void: lap_label.text = \"Lap %d/3\" % mini(v, 3))\n"
				"\t\tif _player.has_signal(\"time_changed\"):\n"
				"\t\t\t_player.time_changed.connect(func(t: String) -> void: time_label.text = t)\n"
				"\n"
				"func _brake(pressed: bool) -> void:\n"
				"\tif _player and _player.has_method(\"on_brake\"):\n"
				"\t\t_player.on_brake(pressed)\n");
	}
	return String(
			"extends CanvasLayer\n"
			"\n"
			"@onready var health_label: Label = $SafeArea/Content/RootLayout/TopBar/HealthLabel\n"
			"@onready var health_bar: ProgressBar = $SafeArea/Content/RootLayout/TopBar/HealthBar\n"
			"@onready var score_label: Label = $SafeArea/Content/RootLayout/TopBar/ScoreLabel\n"
			"@onready var left_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/LeftButton\n"
			"@onready var right_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/RightButton\n"
			"@onready var jump_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/JumpButton\n"
			"@onready var dash_button: Button = $SafeArea/Content/RootLayout/BottomBar/LeftActions/DashButton\n"
			"@onready var fire_button: Button = $SafeArea/Content/RootLayout/BottomBar/RightActions/FireButton\n"
			"\n"
			"@export var player_path: NodePath = ^\"../World/Player\"\n"
			"var _player: CharacterBody2D\n"
			"\n"
			"func _ready() -> void:\n"
			"\t_player = get_node_or_null(player_path) as CharacterBody2D\n"
			"\tleft_button.button_down.connect(func() -> void: _move(-1.0))\n"
			"\tleft_button.button_up.connect(func() -> void: _move(0.0))\n"
			"\tright_button.button_down.connect(func() -> void: _move(1.0))\n"
			"\tright_button.button_up.connect(func() -> void: _move(0.0))\n"
			"\tjump_button.pressed.connect(func() -> void:\n"
			"\t\tif _player and _player.has_method(\"on_jump\"):\n"
			"\t\t\t_player.on_jump()\n"
			"\t)\n"
			"\tdash_button.pressed.connect(func() -> void:\n"
			"\t\tif _player and _player.has_method(\"on_dash\"):\n"
			"\t\t\t_player.on_dash()\n"
			"\t)\n"
			"\tfire_button.pressed.connect(func() -> void:\n"
			"\t\tif _player and _player.has_method(\"on_fire\"):\n"
			"\t\t\t_player.on_fire()\n"
			"\t)\n"
			"\tif _player:\n"
			"\t\tif _player.has_signal(\"health_changed\"):\n"
			"\t\t\t_player.health_changed.connect(_on_health)\n"
			"\t\tif _player.has_signal(\"score_changed\"):\n"
			"\t\t\t_player.score_changed.connect(_on_score)\n"
			"\t_on_health(100)\n"
			"\t_on_score(0)\n"
			"\n"
			"func _move(axis: float) -> void:\n"
			"\tif _player and _player.has_method(\"on_move\"):\n"
			"\t\t_player.on_move(axis)\n"
			"\n"
			"func _on_health(value: int) -> void:\n"
			"\thealth_label.text = \"HP %d\" % value\n"
			"\thealth_bar.value = float(value)\n"
			"\n"
			"func _on_score(value: int) -> void:\n"
			"\tscore_label.text = \"Score %d\" % value\n");
}

String AIGameGameScaffolder::build_main_scene_tscn(const String &p_genre, const String &p_game_title) {
	const String g = normalize_genre(p_genre);
	const String title = p_game_title.is_empty() ? String("Mobile Game") : p_game_title;
	if (g == "rpg_adventure") {
		return String(
				"[gd_scene load_steps=3 format=3]\n\n"
				"[ext_resource type=\"Script\" path=\"res://scripts/player.gd\" id=\"1_player\"]\n"
				"[ext_resource type=\"Script\" path=\"res://scripts/hud_controller.gd\" id=\"2_hud\"]\n"
				"[ext_resource type=\"Theme\" path=\"res://ai_game_architect/design_system/base_game_theme.tres\" id=\"3_theme\"]\n\n"
				"[node name=\"Main\" type=\"Node2D\"]\n\n"
				"[node name=\"World\" type=\"Node2D\" parent=\".\"]\n\n"
				"[node name=\"Hero\" type=\"Node2D\" parent=\"World\"]\n"
				"position = Vector2(220, 420)\n"
				"script = ExtResource(\"1_player\")\n\n"
				"[node name=\"Body\" type=\"ColorRect\" parent=\"World/Hero\"]\n"
				"offset_left = -24.0\n"
				"offset_top = -32.0\n"
				"offset_right = 24.0\n"
				"offset_bottom = 32.0\n"
				"color = Color(0.2, 0.78, 0.72, 1)\n\n"
				"[node name=\"Enemy\" type=\"Node2D\" parent=\"World\"]\n"
				"position = Vector2(860, 420)\n\n"
				"[node name=\"Body\" type=\"ColorRect\" parent=\"World/Enemy\"]\n"
				"offset_left = -24.0\n"
				"offset_top = -32.0\n"
				"offset_right = 24.0\n"
				"offset_bottom = 32.0\n"
				"color = Color(0.92, 0.32, 0.38, 1)\n\n"
				"[node name=\"HUD\" type=\"CanvasLayer\" parent=\".\"]\n"
				"layer = 20\n"
				"script = ExtResource(\"2_hud\")\n\n"
				"[node name=\"SafeArea\" type=\"MarginContainer\" parent=\"HUD\"]\n"
				"anchors_preset = 15\n"
				"anchor_right = 1.0\n"
				"anchor_bottom = 1.0\n"
				"grow_horizontal = 2\n"
				"grow_vertical = 2\n"
				"theme = ExtResource(\"3_theme\")\n"
				"theme_override_constants/margin_left = 28\n"
				"theme_override_constants/margin_top = 28\n"
				"theme_override_constants/margin_right = 28\n"
				"theme_override_constants/margin_bottom = 28\n\n"
				"[node name=\"Content\" type=\"Control\" parent=\"HUD/SafeArea\"]\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n"
				"size_flags_vertical = 3\n"
				"mouse_filter = 2\n\n"
				"[node name=\"RootLayout\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content\"]\n"
				"layout_mode = 1\n"
				"anchors_preset = 15\n"
				"anchor_right = 1.0\n"
				"anchor_bottom = 1.0\n"
				"grow_horizontal = 2\n"
				"grow_vertical = 2\n\n"
				"[node name=\"StatusRow\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
				"layout_mode = 2\n\n"
				"[node name=\"PartyLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/StatusRow\"]\n"
				"layout_mode = 2\n"
				"theme_type_variation = &\"HUDTitle\"\n"
				"text = \"") +
				title + String("\"\n\n"
							   "[node name=\"HPBar\" type=\"ProgressBar\" parent=\"HUD/SafeArea/Content/RootLayout/StatusRow\"]\n"
							   "custom_minimum_size = Vector2(140, 16)\n"
							   "layout_mode = 2\n"
							   "value = 100.0\n"
							   "show_percentage = false\n\n"
							   "[node name=\"MPBar\" type=\"ProgressBar\" parent=\"HUD/SafeArea/Content/RootLayout/StatusRow\"]\n"
							   "custom_minimum_size = Vector2(140, 16)\n"
							   "layout_mode = 2\n"
							   "value = 80.0\n"
							   "show_percentage = false\n\n"
							   "[node name=\"WorldGap\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
							   "layout_mode = 2\n"
							   "size_flags_vertical = 3\n"
							   "mouse_filter = 2\n\n"
							   "[node name=\"LogLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
							   "layout_mode = 2\n"
							   "theme_type_variation = &\"HUDCaption\"\n"
							   "text = \"Battle ready\"\n\n"
							   "[node name=\"MenuCenter\" type=\"CenterContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
							   "layout_mode = 2\n\n"
							   "[node name=\"ActionMenu\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/MenuCenter\"]\n"
							   "layout_mode = 2\n\n"
							   "[node name=\"AttackButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/MenuCenter/ActionMenu\"]\n"
							   "custom_minimum_size = Vector2(0, 52)\n"
							   "layout_mode = 2\n"
							   "theme_type_variation = &\"AccentButton\"\n"
							   "text = \"Attack\"\n\n"
							   "[node name=\"SkillButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/MenuCenter/ActionMenu\"]\n"
							   "custom_minimum_size = Vector2(0, 52)\n"
							   "layout_mode = 2\n"
							   "theme_type_variation = &\"AccentButton\"\n"
							   "text = \"Skill\"\n\n"
							   "[node name=\"ItemButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/MenuCenter/ActionMenu\"]\n"
							   "custom_minimum_size = Vector2(0, 52)\n"
							   "layout_mode = 2\n"
							   "theme_type_variation = &\"AccentButton\"\n"
							   "text = \"Item\"\n\n"
							   "[node name=\"FleeButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/MenuCenter/ActionMenu\"]\n"
							   "custom_minimum_size = Vector2(0, 52)\n"
							   "layout_mode = 2\n"
							   "text = \"Flee\"\n");
	}
	if (g == "racing") {
		return String(
				"[gd_scene load_steps=3 format=3]\n\n"
				"[ext_resource type=\"Script\" path=\"res://scripts/player.gd\" id=\"1_player\"]\n"
				"[ext_resource type=\"Script\" path=\"res://scripts/hud_controller.gd\" id=\"2_hud\"]\n"
				"[ext_resource type=\"Theme\" path=\"res://ai_game_architect/design_system/base_game_theme.tres\" id=\"3_theme\"]\n\n"
				"[node name=\"Main\" type=\"Node2D\"]\n\n"
				"[node name=\"World\" type=\"Node2D\" parent=\".\"]\n\n"
				"[node name=\"Track\" type=\"Node2D\" parent=\"World\"]\n"
				"script = ExtResource(\"1_player\")\n\n"
				"[node name=\"Road\" type=\"ColorRect\" parent=\"World/Track\"]\n"
				"offset_right = 720.0\n"
				"offset_bottom = 1280.0\n"
				"color = Color(0.12, 0.14, 0.18, 1)\n\n"
				"[node name=\"Car\" type=\"ColorRect\" parent=\"World/Track\"]\n"
				"offset_left = 160.0\n"
				"offset_top = 400.0\n"
				"offset_right = 196.0\n"
				"offset_bottom = 456.0\n"
				"color = Color(0.2, 0.78, 0.72, 1)\n\n"
				"[node name=\"HUD\" type=\"CanvasLayer\" parent=\".\"]\n"
				"layer = 20\n"
				"script = ExtResource(\"2_hud\")\n\n"
				"[node name=\"SafeArea\" type=\"MarginContainer\" parent=\"HUD\"]\n"
				"anchors_preset = 15\n"
				"anchor_right = 1.0\n"
				"anchor_bottom = 1.0\n"
				"grow_horizontal = 2\n"
				"grow_vertical = 2\n"
				"theme = ExtResource(\"3_theme\")\n"
				"theme_override_constants/margin_left = 28\n"
				"theme_override_constants/margin_top = 28\n"
				"theme_override_constants/margin_right = 28\n"
				"theme_override_constants/margin_bottom = 28\n\n"
				"[node name=\"Content\" type=\"Control\" parent=\"HUD/SafeArea\"]\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n"
				"size_flags_vertical = 3\n"
				"mouse_filter = 2\n\n"
				"[node name=\"RootLayout\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content\"]\n"
				"layout_mode = 1\n"
				"anchors_preset = 15\n"
				"anchor_right = 1.0\n"
				"anchor_bottom = 1.0\n"
				"grow_horizontal = 2\n"
				"grow_vertical = 2\n\n"
				"[node name=\"TopRaceBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
				"layout_mode = 2\n\n"
				"[node name=\"TopLeftSpace\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/TopRaceBar\"]\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n\n"
				"[node name=\"RaceInfo\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/TopRaceBar\"]\n"
				"layout_mode = 2\n\n"
				"[node name=\"LapLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopRaceBar/RaceInfo\"]\n"
				"layout_mode = 2\n"
				"theme_type_variation = &\"HUDTitle\"\n"
				"text = \"Lap 1/3\"\n\n"
				"[node name=\"TimeLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopRaceBar/RaceInfo\"]\n"
				"layout_mode = 2\n"
				"theme_type_variation = &\"HUDCaption\"\n"
				"text = \"00:00.000\"\n\n"
				"[node name=\"TopRightSpace\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/TopRaceBar\"]\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n\n"
				"[node name=\"TrackGap\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
				"layout_mode = 2\n"
				"size_flags_vertical = 3\n"
				"mouse_filter = 2\n\n"
				"[node name=\"BottomRaceBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
				"layout_mode = 2\n\n"
				"[node name=\"BrakeButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomRaceBar\"]\n"
				"custom_minimum_size = Vector2(0, 52)\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n"
				"text = \"Brake\"\n\n"
				"[node name=\"SpeedLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/BottomRaceBar\"]\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n"
				"theme_type_variation = &\"HUDTitle\"\n"
				"text = \"0 km/h\"\n"
				"horizontal_alignment = 1\n\n"
				"[node name=\"NitroButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomRaceBar\"]\n"
				"custom_minimum_size = Vector2(0, 52)\n"
				"layout_mode = 2\n"
				"size_flags_horizontal = 3\n"
				"theme_type_variation = &\"AccentButton\"\n"
				"text = \"Nitro\"\n");
	}
	// action_mobile platformer with real collision shapes
	return String(
			"[gd_scene load_steps=5 format=3]\n\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/player.gd\" id=\"1_player\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/hud_controller.gd\" id=\"2_hud\"]\n"
			"[ext_resource type=\"Theme\" path=\"res://ai_game_architect/design_system/base_game_theme.tres\" id=\"3_theme\"]\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_player\"]\n"
			"size = Vector2(28, 40)\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_floor\"]\n"
			"size = Vector2(1600, 40)\n\n"
			"[node name=\"Main\" type=\"Node2D\"]\n\n"
			"[node name=\"World\" type=\"Node2D\" parent=\".\"]\n\n"
			"[node name=\"Floor\" type=\"StaticBody2D\" parent=\"World\"]\n"
			"position = Vector2(640, 680)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Floor\"]\n"
			"shape = SubResource(\"RectangleShape2D_floor\")\n\n"
			"[node name=\"FloorVisual\" type=\"ColorRect\" parent=\"World/Floor\"]\n"
			"offset_left = -800.0\n"
			"offset_top = -20.0\n"
			"offset_right = 800.0\n"
			"offset_bottom = 20.0\n"
			"color = Color(0.12, 0.16, 0.22, 1)\n\n"
			"[node name=\"Player\" type=\"CharacterBody2D\" parent=\"World\"]\n"
			"position = Vector2(180, 520)\n"
			"script = ExtResource(\"1_player\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Player\"]\n"
			"shape = SubResource(\"RectangleShape2D_player\")\n\n"
			"[node name=\"Body\" type=\"ColorRect\" parent=\"World/Player\"]\n"
			"offset_left = -14.0\n"
			"offset_top = -20.0\n"
			"offset_right = 14.0\n"
			"offset_bottom = 20.0\n"
			"color = Color(0.2, 0.78, 0.72, 1)\n\n"
			"[node name=\"Camera2D\" type=\"Camera2D\" parent=\"World/Player\"]\n"
			"position_smoothing_enabled = true\n\n"
			"[node name=\"HUD\" type=\"CanvasLayer\" parent=\".\"]\n"
			"layer = 20\n"
			"script = ExtResource(\"2_hud\")\n\n"
			"[node name=\"SafeArea\" type=\"MarginContainer\" parent=\"HUD\"]\n"
			"anchors_preset = 15\n"
			"anchor_right = 1.0\n"
			"anchor_bottom = 1.0\n"
			"grow_horizontal = 2\n"
			"grow_vertical = 2\n"
			"theme = ExtResource(\"3_theme\")\n"
			"theme_override_constants/margin_left = 28\n"
			"theme_override_constants/margin_top = 28\n"
			"theme_override_constants/margin_right = 28\n"
			"theme_override_constants/margin_bottom = 28\n\n"
			"[node name=\"Content\" type=\"Control\" parent=\"HUD/SafeArea\"]\n"
			"layout_mode = 2\n"
			"size_flags_horizontal = 3\n"
			"size_flags_vertical = 3\n"
			"mouse_filter = 2\n\n"
			"[node name=\"RootLayout\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content\"]\n"
			"layout_mode = 1\n"
			"anchors_preset = 15\n"
			"anchor_right = 1.0\n"
			"anchor_bottom = 1.0\n"
			"grow_horizontal = 2\n"
			"grow_vertical = 2\n\n"
			"[node name=\"TopBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
			"layout_mode = 2\n\n"
			"[node name=\"HealthLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopBar\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDTitle\"\n"
			"text = \"HP 100\"\n\n"
			"[node name=\"HealthBar\" type=\"ProgressBar\" parent=\"HUD/SafeArea/Content/RootLayout/TopBar\"]\n"
			"custom_minimum_size = Vector2(160, 18)\n"
			"layout_mode = 2\n"
			"value = 100.0\n"
			"show_percentage = false\n\n"
			"[node name=\"TopSpacer\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/TopBar\"]\n"
			"layout_mode = 2\n"
			"size_flags_horizontal = 3\n\n"
			"[node name=\"ScoreLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopBar\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDCaption\"\n"
			"text = \"Score 0\"\n\n"
			"[node name=\"PlayfieldGap\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
			"layout_mode = 2\n"
			"size_flags_vertical = 3\n"
			"mouse_filter = 2\n\n"
			"[node name=\"BottomBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
			"layout_mode = 2\n\n"
			"[node name=\"LeftActions\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar\"]\n"
			"layout_mode = 2\n\n"
			"[node name=\"LeftButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/LeftActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"◀\"\n\n"
			"[node name=\"RightButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/LeftActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"▶\"\n\n"
			"[node name=\"JumpButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/LeftActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"Jump\"\n\n"
			"[node name=\"DashButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/LeftActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"Dash\"\n\n"
			"[node name=\"BottomSpacer\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar\"]\n"
			"layout_mode = 2\n"
			"size_flags_horizontal = 3\n\n"
			"[node name=\"RightActions\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar\"]\n"
			"layout_mode = 2\n\n"
			"[node name=\"FireButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/RightActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"Fire\"\n\n"
			"[node name=\"ReloadButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomBar/RightActions\"]\n"
			"custom_minimum_size = Vector2(0, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"AccentButton\"\n"
			"text = \"Reload\"\n");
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
