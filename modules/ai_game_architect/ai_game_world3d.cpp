/**************************************************************************/
/*  ai_game_world3d.cpp                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "ai_game_world3d.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/class_db.h"

namespace {
bool _is_tex(const String &p) {
	const String e = p.get_extension().to_lower();
	return e == "png" || e == "jpg" || e == "jpeg" || e == "webp" || e == "tga" || e == "bmp";
}
bool _is_audio(const String &p) {
	const String e = p.get_extension().to_lower();
	return e == "ogg" || e == "wav" || e == "mp3";
}
bool _is_model(const String &p) {
	const String e = p.get_extension().to_lower();
	return e == "glb" || e == "gltf" || e == "fbx" || e == "obj";
}
String _pick_by_keywords(const Array &p_paths, const PackedStringArray &p_keys, bool (*p_filter)(const String &)) {
	for (int k = 0; k < p_keys.size(); k++) {
		const String key = p_keys[k].to_lower();
		for (int i = 0; i < p_paths.size(); i++) {
			const String path = p_paths[i];
			if (!p_filter(path)) {
				continue;
			}
			if (path.to_lower().contains(key)) {
				return path;
			}
		}
	}
	for (int i = 0; i < p_paths.size(); i++) {
		const String path = p_paths[i];
		if (p_filter(path)) {
			return path;
		}
	}
	return String();
}
Array _flatten_files(const Dictionary &p_project_files) {
	Array all;
	Array keys = p_project_files.keys();
	for (int i = 0; i < keys.size(); i++) {
		Variant v = p_project_files[keys[i]];
		if (v.get_type() == Variant::ARRAY) {
			Array a = v;
			for (int j = 0; j < a.size(); j++) {
				all.push_back(String(a[j]));
			}
		}
	}
	return all;
}
} // namespace

String AIGameWorld3D::aaaa_3d_agent_contract() {
	return String(
			"AAAA 3D CONTRACT (Google AI Studio style — do what the user asks):\n"
			"- Primary target: native Godot 4 3D games (open world, characters, lighting, systems).\n"
			"- Know the engine via LIVE ClassDB: find_api_for_intent → describe_engine_class before writing unfamiliar code.\n"
			"- If user asks for an open world / terrain: scaffold_3d_world (or expand existing World3D).\n"
			"- If user points at assets/textures/music/models: apply_user_assets with the intent (terrain, menu_music, character, props).\n"
			"- If user dislikes lighting: improve_world_lighting then tweak DirectionalLight3D + WorldEnvironment via ClassDB-backed edits.\n"
			"- If user asks for a new character system: scaffold_character_system + wire camera/input/combat as requested.\n"
			"- Prefer mutating the live project with tools over explaining. Iterate until Playable.\n");
}

String AIGameWorld3D::terrain_script() {
	return String(
			"extends Node3D\n"
			"class_name AGATerrainChunk\n"
			"\n"
			"@export var size: float = 128.0\n"
			"@export var resolution: int = 96\n"
			"@export var height_scale: float = 14.0\n"
			"@export var noise_seed: int = 7\n"
			"@export var albedo_texture: Texture2D\n"
			"@export var normal_texture: Texture2D\n"
			"\n"
			"func _ready() -> void:\n"
			"\t_rebuild()\n"
			"\n"
			"func _rebuild() -> void:\n"
			"\tfor c in get_children():\n"
			"\t\tc.queue_free()\n"
			"\tvar noise := FastNoiseLite.new()\n"
			"\tnoise.seed = noise_seed\n"
			"\tnoise.noise_type = FastNoiseLite.TYPE_SIMPLEX_SMOOTH\n"
			"\tnoise.frequency = 0.018\n"
			"\tnoise.fractal_octaves = 4\n"
			"\tvar st := SurfaceTool.new()\n"
			"\tst.begin(Mesh.PRIMITIVE_TRIANGLES)\n"
			"\tvar step := size / float(resolution)\n"
			"\tvar origin := -size * 0.5\n"
			"\tfor z in range(resolution):\n"
			"\t\tfor x in range(resolution):\n"
			"\t\t\tvar x0 := origin + x * step\n"
			"\t\t\tvar z0 := origin + z * step\n"
			"\t\t\tvar x1 := x0 + step\n"
			"\t\t\tvar z1 := z0 + step\n"
			"\t\t\tvar h00 := noise.get_noise_2d(x0, z0) * height_scale\n"
			"\t\t\tvar h10 := noise.get_noise_2d(x1, z0) * height_scale\n"
			"\t\t\tvar h01 := noise.get_noise_2d(x0, z1) * height_scale\n"
			"\t\t\tvar h11 := noise.get_noise_2d(x1, z1) * height_scale\n"
			"\t\t\tvar u0 := float(x) / float(resolution)\n"
			"\t\t\tvar v0 := float(z) / float(resolution)\n"
			"\t\t\tvar u1 := float(x + 1) / float(resolution)\n"
			"\t\t\tvar v1 := float(z + 1) / float(resolution)\n"
			"\t\t\t_quad(st, Vector3(x0, h00, z0), Vector3(x1, h10, z0), Vector3(x1, h11, z1), Vector3(x0, h01, z1), Vector2(u0, v0), Vector2(u1, v0), Vector2(u1, v1), Vector2(u0, v1))\n"
			"\tst.generate_normals()\n"
			"\tst.generate_tangents()\n"
			"\tvar mesh := st.commit()\n"
			"\tvar mi := MeshInstance3D.new()\n"
			"\tmi.name = \"TerrainMesh\"\n"
			"\tmi.mesh = mesh\n"
			"\tvar mat := StandardMaterial3D.new()\n"
			"\tmat.roughness = 0.92\n"
			"\tmat.metallic = 0.0\n"
			"\tif albedo_texture:\n"
			"\t\tmat.albedo_texture = albedo_texture\n"
			"\t\tmat.uv1_scale = Vector3(8, 8, 8)\n"
			"\telse:\n"
			"\t\tmat.albedo_color = Color(0.28, 0.42, 0.24)\n"
			"\tif normal_texture:\n"
			"\t\tmat.normal_enabled = true\n"
			"\t\tmat.normal_texture = normal_texture\n"
			"\tmi.material_override = mat\n"
			"\tadd_child(mi)\n"
			"\tvar body := StaticBody3D.new()\n"
			"\tbody.name = \"TerrainBody\"\n"
			"\tvar col := CollisionShape3D.new()\n"
			"\tvar shape := ConcavePolygonShape3D.new()\n"
			"\tshape.set_faces(mesh.get_faces())\n"
			"\tcol.shape = shape\n"
			"\tbody.add_child(col)\n"
			"\tadd_child(body)\n"
			"\n"
			"func apply_textures(albedo: Texture2D, normal: Texture2D = null) -> void:\n"
			"\talbedo_texture = albedo\n"
			"\tnormal_texture = normal\n"
			"\t_rebuild()\n"
			"\n"
			"func _quad(st: SurfaceTool, a: Vector3, b: Vector3, c: Vector3, d: Vector3, ua: Vector2, ub: Vector2, uc: Vector2, ud: Vector2) -> void:\n"
			"\tst.set_uv(ua); st.add_vertex(a)\n"
			"\tst.set_uv(ub); st.add_vertex(b)\n"
			"\tst.set_uv(uc); st.add_vertex(c)\n"
			"\tst.set_uv(ua); st.add_vertex(a)\n"
			"\tst.set_uv(uc); st.add_vertex(c)\n"
			"\tst.set_uv(ud); st.add_vertex(d)\n");
}

String AIGameWorld3D::player_controller_script() {
	return String(
			"extends CharacterBody3D\n"
			"class_name AGAPlayer3D\n"
			"\n"
			"signal health_changed(value: int)\n"
			"\n"
			"@export var speed: float = 7.5\n"
			"@export var sprint_mult: float = 1.6\n"
			"@export var jump_velocity: float = 5.2\n"
			"@export var mouse_sens: float = 0.0025\n"
			"@export var max_health: int = 100\n"
			"\n"
			"var health: int = 100\n"
			"var yaw: float = 0.0\n"
			"var pitch: float = 0.0\n"
			"@onready var pivot: Node3D = $CameraPivot\n"
			"@onready var cam: Camera3D = $CameraPivot/Camera3D\n"
			"\n"
			"func _ready() -> void:\n"
			"\thealth = max_health\n"
			"\thealth_changed.emit(health)\n"
			"\tInput.mouse_mode = Input.MOUSE_MODE_CAPTURED\n"
			"\n"
			"func _unhandled_input(event: InputEvent) -> void:\n"
			"\tif event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:\n"
			"\t\tyaw -= event.relative.x * mouse_sens\n"
			"\t\tpitch = clampf(pitch - event.relative.y * mouse_sens, deg_to_rad(-70.0), deg_to_rad(70.0))\n"
			"\t\trotation.y = yaw\n"
			"\t\tif pivot:\n"
			"\t\t\tpivot.rotation.x = pitch\n"
			"\tif event.is_action_pressed(\"ui_cancel\"):\n"
			"\t\tInput.mouse_mode = Input.MOUSE_MODE_VISIBLE if Input.mouse_mode == Input.MOUSE_MODE_CAPTURED else Input.MOUSE_MODE_CAPTURED\n"
			"\n"
			"func _physics_process(delta: float) -> void:\n"
			"\tvar input_dir := Input.get_vector(\"ui_left\", \"ui_right\", \"ui_up\", \"ui_down\")\n"
			"\tvar direction := (transform.basis * Vector3(input_dir.x, 0.0, input_dir.y)).normalized()\n"
			"\tvar sp := speed * (sprint_mult if Input.is_key_pressed(KEY_SHIFT) else 1.0)\n"
			"\tif direction != Vector3.ZERO:\n"
			"\t\tvelocity.x = direction.x * sp\n"
			"\t\tvelocity.z = direction.z * sp\n"
			"\telse:\n"
			"\t\tvelocity.x = move_toward(velocity.x, 0.0, sp)\n"
			"\t\tvelocity.z = move_toward(velocity.z, 0.0, sp)\n"
			"\tif not is_on_floor():\n"
			"\t\tvelocity.y -= 9.8 * delta\n"
			"\telif Input.is_action_just_pressed(\"ui_accept\"):\n"
			"\t\tvelocity.y = jump_velocity\n"
			"\tmove_and_slide()\n"
			"\n"
			"func apply_damage(amount: int) -> void:\n"
			"\thealth = maxi(0, health - amount)\n"
			"\thealth_changed.emit(health)\n");
}

String AIGameWorld3D::camera_follow_script() {
	return String(
			"extends Node3D\n"
			"# Optional boom arm helper; player script already owns CameraPivot.\n"
			"@export var target_path: NodePath\n"
			"@export var follow_speed: float = 10.0\n"
			"\n"
			"func _process(delta: float) -> void:\n"
			"\tvar t := get_node_or_null(target_path) as Node3D\n"
			"\tif t == null:\n"
			"\t\treturn\n"
			"\tglobal_position = global_position.lerp(t.global_position, clampf(follow_speed * delta, 0.0, 1.0))\n");
}

String AIGameWorld3D::game_director_script() {
	return String(
			"extends Node\n"
			"\n"
			"@export var terrain_path: NodePath = ^\"../World/Terrain\"\n"
			"@export var sun_path: NodePath = ^\"../World/Sun\"\n"
			"@export var env_path: NodePath = ^\"../World/WorldEnvironment\"\n"
			"\n"
			"func apply_terrain_textures(albedo_path: String, normal_path: String = \"\") -> void:\n"
			"\tvar terrain := get_node_or_null(terrain_path)\n"
			"\tif terrain == null or not terrain.has_method(\"apply_textures\"):\n"
			"\t\tpush_warning(\"terrain missing apply_textures\")\n"
			"\t\treturn\n"
			"\tvar albedo: Texture2D = load(albedo_path) as Texture2D\n"
			"\tvar normal: Texture2D = null\n"
			"\tif normal_path != \"\":\n"
			"\t\tnormal = load(normal_path) as Texture2D\n"
			"\tterrain.apply_textures(albedo, normal)\n"
			"\n"
			"func set_lighting_mood(mood: String) -> void:\n"
			"\tvar sun := get_node_or_null(sun_path) as DirectionalLight3D\n"
			"\tvar we := get_node_or_null(env_path) as WorldEnvironment\n"
			"\tif sun == null or we == null:\n"
			"\t\treturn\n"
			"\tvar env := we.environment\n"
			"\tif env == null:\n"
			"\t\tenv = Environment.new()\n"
			"\t\twe.environment = env\n"
			"\tmatch mood:\n"
			"\t\t\"cinematic\":\n"
			"\t\t\tsun.light_energy = 1.35\n"
			"\t\t\tsun.shadow_enabled = true\n"
			"\t\t\tsun.rotation_degrees = Vector3(-42, -35, 0)\n"
			"\t\t\tenv.background_mode = Environment.BG_COLOR\n"
			"\t\t\tenv.background_color = Color(0.45, 0.62, 0.85)\n"
			"\t\t\tenv.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR\n"
			"\t\t\tenv.ambient_light_color = Color(0.35, 0.4, 0.5)\n"
			"\t\t\tenv.ambient_light_energy = 0.55\n"
			"\t\t\tenv.tonemap_mode = Environment.TONE_MAPPER_ACES\n"
			"\t\t\tenv.tonemap_exposure = 1.05\n"
			"\t\t\tenv.ssao_enabled = true\n"
			"\t\t\tenv.glow_enabled = true\n"
			"\t\t\"sunset\":\n"
			"\t\t\tsun.light_energy = 1.1\n"
			"\t\t\tsun.light_color = Color(1.0, 0.72, 0.45)\n"
			"\t\t\tsun.rotation_degrees = Vector3(-18, -70, 0)\n"
			"\t\t\tenv.background_color = Color(0.75, 0.45, 0.35)\n"
			"\t\t\tenv.ambient_light_color = Color(0.55, 0.35, 0.3)\n"
			"\t\t\tenv.tonemap_exposure = 1.15\n"
			"\t\t\"overcast\":\n"
			"\t\t\tsun.light_energy = 0.55\n"
			"\t\t\tsun.light_color = Color(0.85, 0.9, 1.0)\n"
			"\t\t\tenv.background_color = Color(0.55, 0.6, 0.65)\n"
			"\t\t\tenv.ambient_light_energy = 0.85\n"
			"\t\t\tenv.tonemap_exposure = 0.95\n"
			"\t\t_:\n"
			"\t\t\tsun.light_energy = 1.0\n");
}

String AIGameWorld3D::menu_music_script() {
	return String(
			"extends Node\n"
			"\n"
			"@export var stream: AudioStream\n"
			"@export var autoplay: bool = true\n"
			"@onready var player: AudioStreamPlayer = $AudioStreamPlayer\n"
			"\n"
			"func _ready() -> void:\n"
			"\tif stream and player:\n"
			"\t\tplayer.stream = stream\n"
			"\t\tplayer.bus = \"Master\"\n"
			"\t\tif autoplay:\n"
			"\t\t\tplayer.play()\n"
			"\n"
			"func apply_track(path: String) -> void:\n"
			"\tvar s: AudioStream = load(path) as AudioStream\n"
			"\tif s == null or player == null:\n"
			"\t\treturn\n"
			"\tstream = s\n"
			"\tplayer.stream = s\n"
			"\tplayer.play()\n");
}

String AIGameWorld3D::world_main_scene_tscn(const String &p_title) {
	const String title = p_title.is_empty() ? String("AAAA Open World") : p_title;
	return String(
			"[gd_scene load_steps=6 format=3]\n\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/terrain.gd\" id=\"1_terrain\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/player_3d.gd\" id=\"2_player\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/game_director.gd\" id=\"3_dir\"]\n"
			"[ext_resource type=\"Script\" path=\"res://scripts/menu_music.gd\" id=\"4_music\"]\n"
			"[ext_resource type=\"Theme\" path=\"res://ai_game_architect/design_system/base_game_theme.tres\" id=\"5_theme\"]\n\n"
			"[sub_resource type=\"CapsuleShape3D\" id=\"CapsuleShape3D_player\"]\n"
			"radius = 0.4\n"
			"height = 1.6\n\n"
			"[node name=\"Main\" type=\"Node3D\"]\n\n"
			"[node name=\"GameDirector\" type=\"Node\" parent=\".\"]\n"
			"script = ExtResource(\"3_dir\")\n\n"
			"[node name=\"World\" type=\"Node3D\" parent=\".\"]\n\n"
			"[node name=\"Sun\" type=\"DirectionalLight3D\" parent=\"World\"]\n"
			"transform = Transform3D(0.866, -0.353, 0.353, 0, 0.707, 0.707, -0.5, -0.612, 0.612, 0, 18, 0)\n"
			"shadow_enabled = true\n"
			"light_energy = 1.35\n\n"
			"[node name=\"WorldEnvironment\" type=\"WorldEnvironment\" parent=\"World\"]\n\n"
			"[node name=\"Terrain\" type=\"Node3D\" parent=\"World\"]\n"
			"script = ExtResource(\"1_terrain\")\n\n"
			"[node name=\"Player\" type=\"CharacterBody3D\" parent=\"World\"]\n"
			"transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 12, 0)\n"
			"script = ExtResource(\"2_player\")\n\n"
			"[node name=\"CollisionShape3D\" type=\"CollisionShape3D\" parent=\"World/Player\"]\n"
			"transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0.9, 0)\n"
			"shape = SubResource(\"CapsuleShape3D_player\")\n\n"
			"[node name=\"Body\" type=\"MeshInstance3D\" parent=\"World/Player\"]\n"
			"transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0.9, 0)\n\n"
			"[node name=\"CameraPivot\" type=\"Node3D\" parent=\"World/Player\"]\n"
			"transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1.5, 0)\n\n"
			"[node name=\"Camera3D\" type=\"Camera3D\" parent=\"World/Player/CameraPivot\"]\n"
			"transform = Transform3D(1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 4)\n"
			"current = true\n"
			"fov = 70.0\n\n"
			"[node name=\"MenuMusic\" type=\"Node\" parent=\".\"]\n"
			"script = ExtResource(\"4_music\")\n\n"
			"[node name=\"AudioStreamPlayer\" type=\"AudioStreamPlayer\" parent=\"MenuMusic\"]\n\n"
			"[node name=\"HUD\" type=\"CanvasLayer\" parent=\".\"]\n"
			"layer = 20\n\n"
			"[node name=\"SafeArea\" type=\"MarginContainer\" parent=\"HUD\"]\n"
			"anchors_preset = 15\n"
			"anchor_right = 1.0\n"
			"anchor_bottom = 1.0\n"
			"grow_horizontal = 2\n"
			"grow_vertical = 2\n"
			"theme = ExtResource(\"5_theme\")\n"
			"theme_override_constants/margin_left = 28\n"
			"theme_override_constants/margin_top = 28\n"
			"theme_override_constants/margin_right = 28\n"
			"theme_override_constants/margin_bottom = 28\n\n"
			"[node name=\"TopChrome\" type=\"PanelContainer\" parent=\"HUD/SafeArea\"]\n"
			"layout_mode = 2\n"
			"size_flags_vertical = 0\n"
			"theme_type_variation = &\"HUDChrome\"\n\n"
			"[node name=\"Title\" type=\"Label\" parent=\"HUD/SafeArea/TopChrome\"]\n"
			"layout_mode = 2\n"
			"theme_type_variation = &\"HUDTitle\"\n"
			"text = \"") +
			title + String("\"\n");
}

Dictionary AIGameWorld3D::scaffold_open_world_3d(const String &p_title) {
	Dictionary out;
	out["ok"] = true;
	out["title"] = p_title.is_empty() ? String("AAAA Open World") : p_title;
	Dictionary scripts;
	scripts["res://scripts/terrain.gd"] = terrain_script();
	scripts["res://scripts/player_3d.gd"] = player_controller_script();
	scripts["res://scripts/camera_follow.gd"] = camera_follow_script();
	scripts["res://scripts/game_director.gd"] = game_director_script();
	scripts["res://scripts/menu_music.gd"] = menu_music_script();
	out["scripts"] = scripts;
	out["main_scene_path"] = "res://scenes/main_3d.tscn";
	out["main_scene_tscn"] = world_main_scene_tscn(out["title"]);
	out["genre"] = "open_world_3d";
	out["note"] = "Playable 3D starter: noise terrain, sun+env hooks, FPS/third-person hybrid controller, menu music node, studio HUD chrome.";
	return out;
}

Dictionary AIGameWorld3D::apply_assets_by_intent(const String &p_intent, const Dictionary &p_project_files, const String &p_folder_hint) {
	Dictionary out;
	const String intent = p_intent.strip_edges().to_lower();
	Array all = _flatten_files(p_project_files);
	// Also scan folder hint paths if provided as list of strings inside project files.
	if (!p_folder_hint.is_empty()) {
		for (int i = all.size() - 1; i >= 0; i--) {
			if (!String(all[i]).begins_with(p_folder_hint) && !String(all[i]).contains(p_folder_hint)) {
				// keep all; folder hint only prioritizes
			}
		}
	}

	PackedStringArray terrain_keys;
	terrain_keys.push_back("grass");
	terrain_keys.push_back("ground");
	terrain_keys.push_back("dirt");
	terrain_keys.push_back("rock");
	terrain_keys.push_back("terrain");
	terrain_keys.push_back("sand");
	terrain_keys.push_back("albedo");
	terrain_keys.push_back("diffuse");

	PackedStringArray normal_keys;
	normal_keys.push_back("normal");
	normal_keys.push_back("_n.");
	normal_keys.push_back("nrm");

	PackedStringArray music_keys;
	music_keys.push_back("menu");
	music_keys.push_back("music");
	music_keys.push_back("theme");
	music_keys.push_back("bgm");
	music_keys.push_back("title");

	PackedStringArray char_keys;
	char_keys.push_back("player");
	char_keys.push_back("character");
	char_keys.push_back("hero");
	char_keys.push_back("man");
	char_keys.push_back("woman");

	Dictionary plan;
	Array actions;

	if (intent.contains("terrain") || intent.contains("ground") || intent.contains("texture") || intent.contains("world") || intent.is_empty()) {
		String albedo = _pick_by_keywords(all, terrain_keys, _is_tex);
		if (!p_folder_hint.is_empty()) {
			for (int i = 0; i < all.size(); i++) {
				const String p = all[i];
				if (_is_tex(p) && p.contains(p_folder_hint)) {
					albedo = p;
					break;
				}
			}
		}
		String normal = _pick_by_keywords(all, normal_keys, _is_tex);
		Dictionary a;
		a["action"] = "apply_terrain_textures";
		a["method"] = "GameDirector.apply_terrain_textures";
		a["albedo"] = albedo;
		a["normal"] = normal;
		a["gdscript"] = vformat("get_node(\"/root/Main/GameDirector\").apply_terrain_textures(\"%s\", \"%s\")", albedo, normal);
		actions.push_back(a);
		plan["terrain_albedo"] = albedo;
		plan["terrain_normal"] = normal;
	}
	if (intent.contains("music") || intent.contains("menu") || intent.contains("audio") || intent.contains("sound")) {
		String track = _pick_by_keywords(all, music_keys, _is_audio);
		if (!p_folder_hint.is_empty()) {
			for (int i = 0; i < all.size(); i++) {
				const String p = all[i];
				if (_is_audio(p) && p.contains(p_folder_hint)) {
					track = p;
					break;
				}
			}
		}
		Dictionary a;
		a["action"] = "apply_menu_music";
		a["path"] = track;
		a["gdscript"] = vformat("get_node(\"/root/Main/MenuMusic\").apply_track(\"%s\")", track);
		actions.push_back(a);
		plan["menu_music"] = track;
	}
	if (intent.contains("character") || intent.contains("player") || intent.contains("model") || intent.contains("mesh")) {
		String model = _pick_by_keywords(all, char_keys, _is_model);
		Dictionary a;
		a["action"] = "attach_character_model";
		a["path"] = model;
		a["hint"] = "Instance the GLB under World/Player and hide the capsule Body mesh.";
		actions.push_back(a);
		plan["character_model"] = model;
	}
	if (intent.contains("light") || intent.contains("ilum") || intent.contains("mood")) {
		Dictionary a;
		a["action"] = "improve_lighting";
		a["mood"] = "cinematic";
		a["gdscript"] = "get_node(\"/root/Main/GameDirector\").set_lighting_mood(\"cinematic\")";
		actions.push_back(a);
	}

	out["ok"] = !actions.is_empty();
	out["intent"] = intent;
	out["folder_hint"] = p_folder_hint;
	out["plan"] = plan;
	out["actions"] = actions;
	out["apply_script_snippet"] = String(
			"extends SceneTree\n"
			"# Agent should prefer live node calls via write_gdscript / scene edits.\n");
	if (!out["ok"]) {
		out["error"] = "no_matching_assets_or_intent";
		out["hint"] = "Put files under res://assets or tell the intent: terrain textures, menu music, character model, lighting.";
	}
	return out;
}

Dictionary AIGameWorld3D::improve_lighting_preset(const String &p_mood) {
	Dictionary out;
	const String mood = p_mood.is_empty() ? String("cinematic") : p_mood.to_lower();
	out["ok"] = true;
	out["mood"] = mood;
	out["call"] = vformat("GameDirector.set_lighting_mood(\"%s\")", mood);
	out["also"] = "Optionally describe_engine_class('Environment') / 'DirectionalLight3D' then tune exposure, SSAO, shadows.";
	Dictionary presets;
	presets["cinematic"] = "ACES + SSAO + warm key light";
	presets["sunset"] = "Low sun, warm color, higher exposure";
	presets["overcast"] = "Soft cool light, higher ambient";
	out["presets"] = presets;
	return out;
}

void AIGameWorld3D::_bind_methods() {
	ClassDB::bind_static_method("AIGameWorld3D", D_METHOD("scaffold_open_world_3d", "title"), &AIGameWorld3D::scaffold_open_world_3d, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameWorld3D", D_METHOD("apply_assets_by_intent", "intent", "project_files", "folder_hint"), &AIGameWorld3D::apply_assets_by_intent, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameWorld3D", D_METHOD("improve_lighting_preset", "mood"), &AIGameWorld3D::improve_lighting_preset, DEFVAL("cinematic"));
	ClassDB::bind_static_method("AIGameWorld3D", D_METHOD("aaaa_3d_agent_contract"), &AIGameWorld3D::aaaa_3d_agent_contract);
}
