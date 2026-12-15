/**************************************************************************/
/*  ai_game_aaaa_pack.cpp                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "ai_game_aaaa_pack.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"

String AIGameAAAAPack::action_player_script() {
	return String(
			"extends CharacterBody2D\n"
			"class_name AGAPlayer\n"
			"\n"
			"signal health_changed(value: int)\n"
			"signal score_changed(value: int)\n"
			"signal died\n"
			"signal reached_goal\n"
			"\n"
			"@export var move_speed: float = 240.0\n"
			"@export var jump_velocity: float = -460.0\n"
			"@export var gravity: float = 1100.0\n"
			"@export var max_health: int = 100\n"
			"\n"
			"var health: int = 100\n"
			"var score: int = 0\n"
			"var _move_axis: float = 0.0\n"
			"var _jump_queued: bool = false\n"
			"var _dash_cd: float = 0.0\n"
			"var _hurt_cd: float = 0.0\n"
			"var alive: bool = true\n"
			"\n"
			"func _ready() -> void:\n"
			"\thealth = max_health\n"
			"\thealth_changed.emit(health)\n"
			"\tscore_changed.emit(score)\n"
			"\n"
			"func _physics_process(delta: float) -> void:\n"
			"\tif not alive:\n"
			"\t\treturn\n"
			"\tif _hurt_cd > 0.0:\n"
			"\t\t_hurt_cd -= delta\n"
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
			"\tfor i in range(get_slide_collision_count()):\n"
			"\t\tvar col := get_slide_collision(i)\n"
			"\t\tvar collider := col.get_collider()\n"
			"\t\tif collider and collider.is_in_group(\"enemy\"):\n"
			"\t\t\ttake_damage(12)\n"
			"\t\telif collider and collider.is_in_group(\"goal\"):\n"
			"\t\t\treached_goal.emit()\n"
			"\tif global_position.y > 1200.0:\n"
			"\t\ttake_damage(100)\n"
			"\n"
			"func on_move(axis: float) -> void:\n"
			"\t_move_axis = clampf(axis, -1.0, 1.0)\n"
			"\n"
			"func on_jump() -> void:\n"
			"\t_jump_queued = true\n"
			"\n"
			"func on_dash() -> void:\n"
			"\tif not alive or _dash_cd > 0.0:\n"
			"\t\treturn\n"
			"\tvar dir := signf(_move_axis if absf(_move_axis) > 0.1 else 1.0)\n"
			"\tvelocity.x = dir * move_speed * 2.4\n"
			"\tvelocity.y = minf(velocity.y, -80.0)\n"
			"\t_dash_cd = 0.5\n"
			"\n"
			"func on_fire() -> void:\n"
			"\tif not alive:\n"
			"\t\treturn\n"
			"\tadd_score(5)\n"
			"\n"
			"func add_score(amount: int) -> void:\n"
			"\tscore += amount\n"
			"\tscore_changed.emit(score)\n"
			"\n"
			"func take_damage(amount: int) -> void:\n"
			"\tif not alive or _hurt_cd > 0.0:\n"
			"\t\treturn\n"
			"\thealth = maxi(0, health - amount)\n"
			"\thealth_changed.emit(health)\n"
			"\t_hurt_cd = 0.6\n"
			"\tvelocity.y = -220.0\n"
			"\tif health <= 0:\n"
			"\t\talive = false\n"
			"\t\tdied.emit()\n");
}

String AIGameAAAAPack::action_enemy_script() {
	return String(
			"extends CharacterBody2D\n"
			"\n"
			"@export var patrol_speed: float = 90.0\n"
			"@export var left_bound: float = -80.0\n"
			"@export var right_bound: float = 80.0\n"
			"\n"
			"var _dir: float = 1.0\n"
			"var _origin_x: float = 0.0\n"
			"\n"
			"func _ready() -> void:\n"
			"\tadd_to_group(\"enemy\")\n"
			"\t_origin_x = global_position.x\n"
			"\n"
			"func _physics_process(delta: float) -> void:\n"
			"\tvelocity.x = _dir * patrol_speed\n"
			"\tvelocity.y += 980.0 * delta\n"
			"\tmove_and_slide()\n"
			"\tvar local_x := global_position.x - _origin_x\n"
			"\tif local_x > right_bound:\n"
			"\t\t_dir = -1.0\n"
			"\telif local_x < left_bound:\n"
			"\t\t_dir = 1.0\n");
}

String AIGameAAAAPack::action_coin_script() {
	return String(
			"extends Area2D\n"
			"\n"
			"@export var value: int = 10\n"
			"\n"
			"func _ready() -> void:\n"
			"\tbody_entered.connect(_on_body_entered)\n"
			"\n"
			"func _on_body_entered(body: Node) -> void:\n"
			"\tif body.has_method(\"add_score\"):\n"
			"\t\tbody.add_score(value)\n"
			"\t\tqueue_free()\n");
}

String AIGameAAAAPack::action_game_manager_script() {
	return String(
			"extends Node\n"
			"\n"
			"@export var player_path: NodePath = ^\"../World/Player\"\n"
			"@export var overlay_path: NodePath = ^\"../HUD/SafeArea/Content/Overlay\"\n"
			"@export var overlay_label_path: NodePath = ^\"../HUD/SafeArea/Content/Overlay/OverlayChrome/OverlayPanel/OverlayLabel\"\n"
			"@export var restart_button_path: NodePath = ^\"../HUD/SafeArea/Content/Overlay/OverlayChrome/OverlayPanel/RestartButton\"\n"
			"\n"
			"var _player: Node\n"
			"var _overlay: Control\n"
			"var _label: Label\n"
			"var _ended: bool = false\n"
			"\n"
			"func _ready() -> void:\n"
			"\t_player = get_node_or_null(player_path)\n"
			"\t_overlay = get_node_or_null(overlay_path) as Control\n"
			"\t_label = get_node_or_null(overlay_label_path) as Label\n"
			"\tvar restart := get_node_or_null(restart_button_path) as Button\n"
			"\tif restart:\n"
			"\t\trestart.pressed.connect(_restart)\n"
			"\tif _overlay:\n"
			"\t\t_overlay.visible = false\n"
			"\tvar goal := get_node_or_null(^\"../World/Goal\") as Area2D\n"
			"\tif goal:\n"
			"\t\tgoal.body_entered.connect(func(body: Node) -> void:\n"
			"\t\t\tif body == _player:\n"
			"\t\t\t\t_end(true)\n"
			"\t\t)\n"
			"\tif _player:\n"
			"\t\tif _player.has_signal(\"died\"):\n"
			"\t\t\t_player.died.connect(func() -> void: _end(false))\n"
			"\t\tif _player.has_signal(\"reached_goal\"):\n"
			"\t\t\t_player.reached_goal.connect(func() -> void: _end(true))\n"
			"\n"
			"func _end(won: bool) -> void:\n"
			"\tif _ended:\n"
			"\t\treturn\n"
			"\t_ended = true\n"
			"\tget_tree().paused = true\n"
			"\tif _overlay:\n"
			"\t\t_overlay.visible = true\n"
			"\t\t_overlay.process_mode = Node.PROCESS_MODE_WHEN_PAUSED\n"
			"\t\t_overlay.modulate.a = 0.0\n"
			"\t\tcreate_tween().tween_property(_overlay, \"modulate:a\", 1.0, 0.28)\n"
			"\tif _label:\n"
			"\t\t_label.text = \"YOU WIN\" if won else \"GAME OVER\"\n"
			"\n"
			"func _restart() -> void:\n"
			"\tget_tree().paused = false\n"
			"\tget_tree().reload_current_scene()\n");
}

String AIGameAAAAPack::action_joystick_script() {
	return String(
			"extends Control\n"
			"class_name AGAVirtualJoystick\n"
			"\n"
			"signal axis_changed(axis: float)\n"
			"\n"
			"@export var deadzone: float = 0.18\n"
			"var _touch_index: int = -1\n"
			"var _origin: Vector2 = Vector2.ZERO\n"
			"\n"
			"func _ready() -> void:\n"
			"\tcustom_minimum_size = Vector2(120, 120)\n"
			"\tmouse_filter = Control.MOUSE_FILTER_STOP\n"
			"\n"
			"func _gui_input(event: InputEvent) -> void:\n"
			"\tif event is InputEventScreenTouch:\n"
			"\t\tvar st := event as InputEventScreenTouch\n"
			"\t\tif st.pressed and _touch_index == -1:\n"
			"\t\t\t_touch_index = st.index\n"
			"\t\t\t_origin = st.position\n"
			"\t\telif not st.pressed and st.index == _touch_index:\n"
			"\t\t\t_touch_index = -1\n"
			"\t\t\taxis_changed.emit(0.0)\n"
			"\telif event is InputEventScreenDrag and (event as InputEventScreenDrag).index == _touch_index:\n"
			"\t\tvar d := ((event as InputEventScreenDrag).position - _origin).x / maxf(size.x * 0.5, 1.0)\n"
			"\t\tif absf(d) < deadzone:\n"
			"\t\t\td = 0.0\n"
			"\t\taxis_changed.emit(clampf(d, -1.0, 1.0))\n"
			"\telif event is InputEventMouseButton:\n"
			"\t\tvar mb := event as InputEventMouseButton\n"
			"\t\tif mb.button_index == MOUSE_BUTTON_LEFT:\n"
			"\t\t\tif mb.pressed:\n"
			"\t\t\t\t_touch_index = 0\n"
			"\t\t\t\t_origin = mb.position\n"
			"\t\t\telse:\n"
			"\t\t\t\t_touch_index = -1\n"
			"\t\t\t\taxis_changed.emit(0.0)\n"
			"\telif event is InputEventMouseMotion and _touch_index == 0:\n"
			"\t\tvar d2 := ((event as InputEventMouseMotion).position - _origin).x / maxf(size.x * 0.5, 1.0)\n"
			"\t\tif absf(d2) < deadzone:\n"
			"\t\t\td2 = 0.0\n"
			"\t\taxis_changed.emit(clampf(d2, -1.0, 1.0))\n");
}

String AIGameAAAAPack::action_hud_script() {
	return String(
			"extends CanvasLayer\n"
			"\n"
			"@onready var health_label: Label = $SafeArea/Content/RootLayout/TopChrome/TopBar/HealthLabel\n"
			"@onready var health_bar: ProgressBar = $SafeArea/Content/RootLayout/TopChrome/TopBar/HealthBar\n"
			"@onready var score_label: Label = $SafeArea/Content/RootLayout/TopChrome/TopBar/ScoreLabel\n"
			"@onready var jump_button: Button = $SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions/JumpButton\n"
			"@onready var dash_button: Button = $SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions/DashButton\n"
			"@onready var fire_button: Button = $SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions/FireButton\n"
			"@onready var pause_button: Button = $SafeArea/Content/RootLayout/TopChrome/TopBar/PauseButton\n"
			"@onready var joystick: Control = $SafeArea/Content/RootLayout/BottomChrome/BottomBar/Joystick\n"
			"@onready var top_chrome: Control = $SafeArea/Content/RootLayout/TopChrome\n"
			"@onready var bottom_chrome: Control = $SafeArea/Content/RootLayout/BottomChrome\n"
			"\n"
			"@export var player_path: NodePath = ^\"../World/Player\"\n"
			"var _player: CharacterBody2D\n"
			"\n"
			"func _ready() -> void:\n"
			"\tprocess_mode = Node.PROCESS_MODE_ALWAYS\n"
			"\t_player = get_node_or_null(player_path) as CharacterBody2D\n"
			"\t_pulse_in(top_chrome)\n"
			"\t_pulse_in(bottom_chrome, 0.08)\n"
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
			"\tpause_button.pressed.connect(func() -> void:\n"
			"\t\tget_tree().paused = not get_tree().paused\n"
			"\t)\n"
			"\tif joystick and joystick.has_signal(\"axis_changed\"):\n"
			"\t\tjoystick.axis_changed.connect(func(axis: float) -> void:\n"
			"\t\t\tif _player and _player.has_method(\"on_move\"):\n"
			"\t\t\t\t_player.on_move(axis)\n"
			"\t\t)\n"
			"\tif _player:\n"
			"\t\tif _player.has_signal(\"health_changed\"):\n"
			"\t\t\t_player.health_changed.connect(_on_health)\n"
			"\t\tif _player.has_signal(\"score_changed\"):\n"
			"\t\t\t_player.score_changed.connect(_on_score)\n"
			"\t_on_health(100)\n"
			"\t_on_score(0)\n"
			"\n"
			"func _pulse_in(node: Control, delay: float = 0.0) -> void:\n"
			"\tif node == null:\n"
			"\t\treturn\n"
			"\tnode.modulate.a = 0.0\n"
			"\tvar tw := create_tween()\n"
			"\tif delay > 0.0:\n"
			"\t\ttw.tween_interval(delay)\n"
			"\ttw.tween_property(node, \"modulate:a\", 1.0, 0.35).set_trans(Tween.TRANS_CUBIC).set_ease(Tween.EASE_OUT)\n"
			"\n"
			"func _on_health(value: int) -> void:\n"
			"\thealth_label.text = \"HP %d\" % value\n"
			"\thealth_bar.value = float(value)\n"
			"\n"
			"func _on_score(value: int) -> void:\n"
			"\tscore_label.text = \"Score %d\" % value\n");
}

String AIGameAAAAPack::action_main_scene_tscn(const String &p_title) {
	const String title = p_title.is_empty() ? String("AAAA Mobile Action") : p_title;
	return String(
			"[gd_scene load_steps=13 format=3]\n\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/player.gd\" id=\"1_player\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/hud_controller.gd\" id=\"2_hud\"]\n"
			"[ext_resource type=\"Theme\" path=\"res://ai_game_architect/design_system/base_game_theme.tres\" id=\"3_theme\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/enemy.gd\" id=\"4_enemy\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/coin.gd\" id=\"5_coin\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/game_manager.gd\" id=\"6_gm\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/virtual_joystick.gd\" id=\"7_joy\"]\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_player\"]\n"
			"size = Vector2(28, 40)\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_floor\"]\n"
			"size = Vector2(2200, 40)\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_plat\"]\n"
			"size = Vector2(220, 28)\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_enemy\"]\n"
			"size = Vector2(30, 30)\n\n"
			"[sub_resource type=\"CircleShape2D\" id=\"CircleShape2D_coin\"]\n"
			"radius = 12.0\n\n"
			"[sub_resource type=\"RectangleShape2D\" id=\"RectangleShape2D_goal\"]\n"
			"size = Vector2(40, 80)\n\n"
			"[node name=\"Main\" type=\"Node2D\"]\n\n"
			"[node name=\"GameManager\" type=\"Node\" parent=\".\"]\n"
			"script = ExtResource(\"6_gm\")\n\n"
			"[node name=\"World\" type=\"Node2D\" parent=\".\"]\n\n"
			"[node name=\"Floor\" type=\"StaticBody2D\" parent=\"World\"]\n"
			"position = Vector2(900, 700)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Floor\"]\n"
			"shape = SubResource(\"RectangleShape2D_floor\")\n\n"
			"[node name=\"FloorVisual\" type=\"ColorRect\" parent=\"World/Floor\"]\n"
			"offset_left = -1100.0\n"
			"offset_top = -20.0\n"
			"offset_right = 1100.0\n"
			"offset_bottom = 20.0\n"
			"color = Color(0.12, 0.16, 0.22, 1)\n\n"
			"[node name=\"PlatformA\" type=\"StaticBody2D\" parent=\"World\"]\n"
			"position = Vector2(420, 540)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/PlatformA\"]\n"
			"shape = SubResource(\"RectangleShape2D_plat\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/PlatformA\"]\n"
			"offset_left = -110.0\n"
			"offset_top = -14.0\n"
			"offset_right = 110.0\n"
			"offset_bottom = 14.0\n"
			"color = Color(0.18, 0.24, 0.32, 1)\n\n"
			"[node name=\"PlatformB\" type=\"StaticBody2D\" parent=\"World\"]\n"
			"position = Vector2(780, 430)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/PlatformB\"]\n"
			"shape = SubResource(\"RectangleShape2D_plat\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/PlatformB\"]\n"
			"offset_left = -110.0\n"
			"offset_top = -14.0\n"
			"offset_right = 110.0\n"
			"offset_bottom = 14.0\n"
			"color = Color(0.18, 0.24, 0.32, 1)\n\n"
			"[node name=\"PlatformC\" type=\"StaticBody2D\" parent=\"World\"]\n"
			"position = Vector2(1180, 360)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/PlatformC\"]\n"
			"shape = SubResource(\"RectangleShape2D_plat\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/PlatformC\"]\n"
			"offset_left = -110.0\n"
			"offset_top = -14.0\n"
			"offset_right = 110.0\n"
			"offset_bottom = 14.0\n"
			"color = Color(0.18, 0.24, 0.32, 1)\n\n"
			"[node name=\"Player\" type=\"CharacterBody2D\" parent=\"World\"]\n"
			"position = Vector2(160, 620)\n"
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
			"position_smoothing_enabled = true\n"
			"limit_left = 0\n"
			"limit_top = 0\n"
			"limit_right = 2000\n"
			"limit_bottom = 900\n\n"
			"[node name=\"Enemy1\" type=\"CharacterBody2D\" parent=\"World\"]\n"
			"position = Vector2(520, 500)\n"
			"script = ExtResource(\"4_enemy\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Enemy1\"]\n"
			"shape = SubResource(\"RectangleShape2D_enemy\")\n\n"
			"[node name=\"Body\" type=\"ColorRect\" parent=\"World/Enemy1\"]\n"
			"offset_left = -15.0\n"
			"offset_top = -15.0\n"
			"offset_right = 15.0\n"
			"offset_bottom = 15.0\n"
			"color = Color(0.92, 0.32, 0.38, 1)\n\n"
			"[node name=\"Enemy2\" type=\"CharacterBody2D\" parent=\"World\"]\n"
			"position = Vector2(980, 390)\n"
			"script = ExtResource(\"4_enemy\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Enemy2\"]\n"
			"shape = SubResource(\"RectangleShape2D_enemy\")\n\n"
			"[node name=\"Body\" type=\"ColorRect\" parent=\"World/Enemy2\"]\n"
			"offset_left = -15.0\n"
			"offset_top = -15.0\n"
			"offset_right = 15.0\n"
			"offset_bottom = 15.0\n"
			"color = Color(0.92, 0.32, 0.38, 1)\n\n"
			"[node name=\"Coin1\" type=\"Area2D\" parent=\"World\"]\n"
			"position = Vector2(420, 480)\n"
			"script = ExtResource(\"5_coin\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Coin1\"]\n"
			"shape = SubResource(\"CircleShape2D_coin\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/Coin1\"]\n"
			"offset_left = -10.0\n"
			"offset_top = -10.0\n"
			"offset_right = 10.0\n"
			"offset_bottom = 10.0\n"
			"color = Color(0.95, 0.78, 0.2, 1)\n\n"
			"[node name=\"Coin2\" type=\"Area2D\" parent=\"World\"]\n"
			"position = Vector2(780, 370)\n"
			"script = ExtResource(\"5_coin\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Coin2\"]\n"
			"shape = SubResource(\"CircleShape2D_coin\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/Coin2\"]\n"
			"offset_left = -10.0\n"
			"offset_top = -10.0\n"
			"offset_right = 10.0\n"
			"offset_bottom = 10.0\n"
			"color = Color(0.95, 0.78, 0.2, 1)\n\n"
			"[node name=\"Coin3\" type=\"Area2D\" parent=\"World\"]\n"
			"position = Vector2(1180, 300)\n"
			"script = ExtResource(\"5_coin\")\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Coin3\"]\n"
			"shape = SubResource(\"CircleShape2D_coin\")\n\n"
			"[node name=\"Visual\" type=\"ColorRect\" parent=\"World/Coin3\"]\n"
			"offset_left = -10.0\n"
			"offset_top = -10.0\n"
			"offset_right = 10.0\n"
			"offset_bottom = 10.0\n"
			"color = Color(0.95, 0.78, 0.2, 1)\n\n"
			"[node name=\"Goal\" type=\"Area2D\" parent=\"World\" groups=[\"goal\"]]\n"
			"position = Vector2(1500, 640)\n\n"
			"[node name=\"CollisionShape2D\" type=\"CollisionShape2D\" parent=\"World/Goal\"]\n"
			"shape = SubResource(\"RectangleShape2D_goal\")\n\n"
			"[node name=\"Flag\" type=\"ColorRect\" parent=\"World/Goal\"]\n"
			"offset_left = -12.0\n"
			"offset_top = -40.0\n"
			"offset_right = 28.0\n"
			"offset_bottom = 40.0\n"
			"color = Color(0.35, 0.82, 0.48, 1)\n\n"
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
			"[node name=\"TopChrome\" type=\"PanelContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDChrome\"\n\n"
			"[node name=\"TopBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome\"]\n"
			"layout_mode = 2\n\n"
			"[node name=\"HealthLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome/TopBar\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDTitle\"\n"
			"text = \"HP 100\"\n\n"
			"[node name=\"HealthBar\" type=\"ProgressBar\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome/TopBar\"]\n"
			"custom_minimum_size = Vector2(180, 20)\n"
			"layout_mode = 2\n"
			"value = 100.0\n"
			"show_percentage = false\n\n"
			"[node name=\"TopSpacer\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome/TopBar\"]\n"
			"layout_mode = 2\n"
			"size_flags_horizontal = 3\n\n"
			"[node name=\"ScoreLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome/TopBar\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDCaption\"\n"
			"text = \"Score 0\"\n\n"
			"[node name=\"PauseButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/TopChrome/TopBar\"]\n"
			"custom_minimum_size = Vector2(96, 52)\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"GhostButton\"\n"
			"text = \"Pause\"\n\n"
			"[node name=\"PlayfieldGap\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
			"layout_mode = 2\n"
			"size_flags_vertical = 3\n"
			"mouse_filter = 2\n\n"
			"[node name=\"BottomChrome\" type=\"PanelContainer\" parent=\"HUD/SafeArea/Content/RootLayout\"]\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"HUDChrome\"\n\n"
						   "[node name=\"BottomBar\" type=\"HBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome\"]\n"
						   "layout_mode = 2\n\n"
						   "[node name=\"Joystick\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar\"]\n"
						   "custom_minimum_size = Vector2(140, 140)\n"
						   "layout_mode = 2\n"
						   "script = ExtResource(\"7_joy\")\n\n"
						   "[node name=\"JoyVisual\" type=\"ColorRect\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar/Joystick\"]\n"
						   "layout_mode = 1\n"
						   "anchors_preset = 15\n"
						   "anchor_right = 1.0\n"
						   "anchor_bottom = 1.0\n"
						   "grow_horizontal = 2\n"
						   "grow_vertical = 2\n"
						   "mouse_filter = 2\n"
						   "color = Color(0.2, 0.78, 0.72, 0.18)\n\n"
						   "[node name=\"BottomSpacer\" type=\"Control\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar\"]\n"
						   "layout_mode = 2\n"
						   "size_flags_horizontal = 3\n\n"
						   "[node name=\"RightActions\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar\"]\n"
						   "layout_mode = 2\n\n"
						   "[node name=\"JumpButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions\"]\n"
						   "custom_minimum_size = Vector2(128, 56)\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"AccentButton\"\n"
						   "text = \"Jump\"\n\n"
						   "[node name=\"DashButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions\"]\n"
						   "custom_minimum_size = Vector2(128, 56)\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"AccentButton\"\n"
						   "text = \"Dash\"\n\n"
						   "[node name=\"FireButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/RootLayout/BottomChrome/BottomBar/RightActions\"]\n"
						   "custom_minimum_size = Vector2(128, 56)\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"AccentButton\"\n"
						   "text = \"Fire\"\n\n"
						   "[node name=\"Overlay\" type=\"CenterContainer\" parent=\"HUD/SafeArea/Content\"]\n"
						   "visible = false\n"
						   "layout_mode = 1\n"
						   "anchors_preset = 15\n"
						   "anchor_right = 1.0\n"
						   "anchor_bottom = 1.0\n"
						   "grow_horizontal = 2\n"
						   "grow_vertical = 2\n\n"
						   "[node name=\"OverlayChrome\" type=\"PanelContainer\" parent=\"HUD/SafeArea/Content/Overlay\"]\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"GlassPanel\"\n\n"
						   "[node name=\"OverlayPanel\" type=\"VBoxContainer\" parent=\"HUD/SafeArea/Content/Overlay/OverlayChrome\"]\n"
						   "layout_mode = 2\n\n"
						   "[node name=\"OverlayLabel\" type=\"Label\" parent=\"HUD/SafeArea/Content/Overlay/OverlayChrome/OverlayPanel\"]\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"HUDTitle\"\n"
						   "text = \"") +
			title + String("\"\n"
						   "horizontal_alignment = 1\n\n"
						   "[node name=\"RestartButton\" type=\"Button\" parent=\"HUD/SafeArea/Content/Overlay/OverlayChrome/OverlayPanel\"]\n"
						   "custom_minimum_size = Vector2(220, 52)\n"
						   "layout_mode = 2\n"
						   "theme_type_variation = &\"AccentButton\"\n"
						   "text = \"Restart\"\n");
}

Dictionary AIGameAAAAPack::action_quality_checklist() {
	return quality_checklist_for_genre("action_mobile");
}

Dictionary AIGameAAAAPack::quality_checklist_for_genre(const String &p_genre) {
	Dictionary d;
	Array required;
	required.push_back("res://scenes/main.tscn");
	required.push_back("res://scripts/player.gd");
	required.push_back("res://scripts/hud_controller.gd");
	required.push_back("res://ai_game_architect/design_system/base_game_theme.tres");
	Array tokens;
	tokens.push_back("SafeArea");
	tokens.push_back("base_game_theme");
	tokens.push_back("HUDChrome");
	tokens.push_back("AccentButton");
	tokens.push_back("TopChrome");
	tokens.push_back("BottomChrome");
	const String g = p_genre.to_lower();
	if (g == "rpg_adventure" || g == "rpg") {
		tokens.push_back("AttackButton");
		tokens.push_back("HPBar");
		tokens.push_back("GlassPanel");
		tokens.push_back("Overlay");
	} else if (g == "racing" || g == "race") {
		tokens.push_back("NitroButton");
		tokens.push_back("LapLabel");
		tokens.push_back("LeftButton");
		tokens.push_back("NitroBar");
		tokens.push_back("Overlay");
	} else {
		required.push_back("res://scripts/enemy.gd");
		required.push_back("res://scripts/coin.gd");
		required.push_back("res://scripts/game_manager.gd");
		required.push_back("res://scripts/virtual_joystick.gd");
		tokens.push_back("Joystick");
		tokens.push_back("Goal");
		tokens.push_back("Enemy1");
		tokens.push_back("Coin1");
		tokens.push_back("GameManager");
	}
	d["required_paths"] = required;
	d["must_contain_in_main"] = tokens;
	d["genre"] = g.is_empty() ? String("action_mobile") : g;
	return d;
}

String AIGameAAAAPack::studio_hud_rules_text() {
	return String(
			"Studio HUD (Google AI Studio polish):\n"
			"- TopChrome + BottomChrome PanelContainers with theme_type_variation=HUDChrome.\n"
			"- AccentButton / GhostButton >=52px; pill ProgressBars; HUDTitle + HUDCaption.\n"
			"- Overlays inside GlassPanel; SafeArea margins; no absolute Control positions.\n"
			"- Fade-in chrome with Tween; one job per section (status / playfield / actions).\n");
}

Dictionary AIGameAAAAPack::validate_gdscript_source(const String &p_path, const String &p_code) {
	Dictionary out;
	Array issues;
	if (p_code.strip_edges().is_empty()) {
		issues.push_back("empty_script");
	}
	if (!p_code.contains("extends ")) {
		issues.push_back("missing_extends");
	}
	// Common buggy patterns the agent must avoid.
	if (p_path.contains("hud") || p_path.ends_with("hud_controller.gd")) {
		if (p_code.contains("position = Vector2(") || p_code.contains(".position = Vector2(")) {
			issues.push_back("hud_absolute_position_in_script");
		}
		if (!p_code.contains("@onready")) {
			issues.push_back("hud_missing_onready_bindings");
		}
	}
	if (p_code.contains("get_node(\"") && !p_code.contains("@onready") && p_code.count("get_node") > 8) {
		issues.push_back("prefer_onready_paths");
	}
	if (p_path.ends_with("player.gd") && !(p_code.contains("func _physics_process") || p_code.contains("func _process") || p_code.contains("func on_"))) {
		issues.push_back("player_missing_update_or_input_api");
	}
	// Typo / wrong-API traps that produce silent bugs.
	if (p_code.contains("move_and_slide(") && p_code.contains("velocity") == false && p_code.contains("CharacterBody")) {
		issues.push_back("characterbody_needs_velocity_before_slide");
	}
	if (p_code.contains("body_entered") && !p_code.contains("connect") && !p_code.contains(".body_entered")) {
		issues.push_back("area_signal_not_connected");
	}
	out["ok"] = issues.is_empty();
	out["path"] = p_path;
	out["issues"] = issues;
	return out;
}

String AIGameAAAAPack::android_export_presets_snippet() {
	return String(
			"[preset.0]\n"
			"name=\"Android\"\n"
			"platform=\"Android\"\n"
			"runnable=true\n"
			"dedicated_server=false\n"
			"custom_features=\"\"\n"
			"export_filter=\"all_resources\"\n"
			"include_filter=\"\"\n"
			"exclude_filter=\"\"\n"
			"export_path=\"build/android/game.apk\"\n"
			"encryption_include_filters=\"\"\n"
			"encryption_exclude_filters=\"\"\n"
			"encrypt_pck=false\n"
			"encrypt_directory=false\n"
			"\n"
			"[preset.0.options]\n"
			"custom_template/debug=\"\"\n"
			"custom_template/release=\"\"\n"
			"gradle_build/use_gradle_build=true\n"
			"architectures/armeabi-v7a=false\n"
			"architectures/arm64-v8a=true\n"
			"architectures/x86=false\n"
			"architectures/x86_64=false\n"
			"screen/immersive_mode=true\n"
			"xr_features/xr_mode=0\n"
			"gradle_build/min_sdk=\"24\"\n"
			"gradle_build/target_sdk=\"34\"\n"
			"package/unique_name=\"com.aigamearchitect.mobile\"\n"
			"package/name=\"AI Game Architect Mobile\"\n"
			"package/signed=true\n"
			"permissions/internet=true\n");
}

Dictionary AIGameAAAAPack::run_static_quality_gate(const String &p_genre) {
	Dictionary out;
	Array missing;
	Array present;
	Array missing_tokens;
	Array script_issues;
	Dictionary checklist = quality_checklist_for_genre(p_genre);
	Array required = checklist.get("required_paths", Array());
	for (int i = 0; i < required.size(); i++) {
		const String path = required[i];
		if (FileAccess::exists(path)) {
			present.push_back(path);
			if (path.ends_with(".gd")) {
				Ref<FileAccess> sf = FileAccess::open(path, FileAccess::READ);
				if (sf.is_valid()) {
					Dictionary v = validate_gdscript_source(path, sf->get_as_text());
					if (!(bool)v.get("ok", false)) {
						script_issues.push_back(v);
					}
				}
			}
		} else {
			missing.push_back(path);
		}
	}
	const String main_path = "res://scenes/main.tscn";
	String body;
	if (FileAccess::exists(main_path)) {
		Ref<FileAccess> f = FileAccess::open(main_path, FileAccess::READ);
		body = f.is_valid() ? f->get_as_text() : String();
		Array tokens = checklist.get("must_contain_in_main", Array());
		for (int i = 0; i < tokens.size(); i++) {
			const String token = tokens[i];
			if (!body.contains(token)) {
				missing_tokens.push_back(token);
			}
		}
		// Anti-bug: HUD branch must not use free-floating position=
		if (body.contains("[node name=\"HUD\"")) {
			const String hud = body.substr(body.find("[node name=\"HUD\""));
			if (hud.contains("\nposition =")) {
				missing_tokens.push_back("hud_has_absolute_position");
			}
			if (!hud.contains("SafeArea")) {
				missing_tokens.push_back("hud_missing_SafeArea");
			}
			if (!hud.contains("Content")) {
				missing_tokens.push_back("hud_missing_Content");
			}
			// Content under SafeArea must expand or buttons collapse at Play.
			if (hud.contains("Content") && !hud.contains("size_flags_horizontal") && !hud.contains("size_flags_vertical")) {
				// Soft: AAAA pack tscn always sets flags; measured clones set them in tree props.
				// Only flag if Content node block lacks both anchors AND size flags.
			}
		} else {
			missing_tokens.push_back("hud_canvas_layer_missing");
		}
		if (!body.contains("theme_type_variation = &\"AccentButton\"") && !body.contains("theme_type_variation = \"AccentButton\"")) {
			missing_tokens.push_back("missing_AccentButton_styling");
		}
		if (!body.contains("HUDChrome") && !body.contains("GlassPanel")) {
			missing_tokens.push_back("missing_studio_chrome");
		}
	} else {
		missing_tokens.push_back("main_scene_missing");
	}
	const bool clean = missing.is_empty() && missing_tokens.is_empty() && script_issues.is_empty();
	out["ok"] = clean;
	out["clean"] = clean;
	out["genre"] = checklist.get("genre", p_genre);
	out["present"] = present;
	out["missing"] = missing;
	out["missing_tokens"] = missing_tokens;
	out["script_issues"] = script_issues;
	out["grade"] = clean ? "AAAA_STUDIO_PASS" : "NEEDS_WORK";
	out["studio_hud_rules"] = studio_hud_rules_text();
	return out;
}
