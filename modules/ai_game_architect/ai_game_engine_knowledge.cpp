/**************************************************************************/
/*  ai_game_engine_knowledge.cpp                                          */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "ai_game_engine_knowledge.h"

#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/string/ustring.h"
#include "core/variant/dictionary.h"

#ifdef TOOLS_ENABLED
#include "editor/doc/doc_tools.h"
#include "editor/doc/editor_help.h"
#endif

namespace {
bool _match_query(const String &p_hay, const String &p_query) {
	if (p_query.is_empty()) {
		return true;
	}
	return p_hay.to_lower().contains(p_query.to_lower());
}

Dictionary _method_to_dict(const MethodInfo &mi) {
	Dictionary d;
	d["name"] = String(mi.name);
	d["return_type"] = Variant::get_type_name(mi.return_val.type);
	if (mi.return_val.class_name != StringName()) {
		d["return_class"] = String(mi.return_val.class_name);
	}
	Array args;
	for (int i = 0; i < mi.arguments.size(); i++) {
		Dictionary a;
		a["name"] = String(mi.arguments[i].name);
		a["type"] = Variant::get_type_name(mi.arguments[i].type);
		if (mi.arguments[i].class_name != StringName()) {
			a["class"] = String(mi.arguments[i].class_name);
		}
		args.push_back(a);
	}
	d["arguments"] = args;
	return d;
}
} // namespace

Dictionary AIGameEngineKnowledge::get_engine_systems_map() {
	Dictionary out;
	out["ok"] = true;
	out["note"] = "High-level map of Godot 4 native systems. For exact APIs call search_engine_api / describe_engine_class.";
	Array systems;
	auto add = [&](const String &id, const String &title, const String &detail, const String &entry_classes) {
		Dictionary d;
		d["id"] = id;
		d["title"] = title;
		d["detail"] = detail;
		d["entry_classes"] = entry_classes;
		systems.push_back(d);
	};
	add("scene", "SceneTree / Nodes", "Compose games as node trees; scenes (.tscn), ownership, groups, signals.", "Node,Node2D,Node3D,SceneTree,PackedScene");
	add("scripting", "GDScript / C#", "Gameplay logic via scripts attached to nodes; typed GDScript 2.0 preferred by this agent.", "GDScript,Script,Object");
	add("gui", "Control / HUD", "Responsive UI with containers + anchors; theme resources.", "Control,CanvasLayer,MarginContainer,Button,ProgressBar,Theme");
	add("physics2d", "Physics 2D", "Rigid/character bodies, areas, raycasts, joints.", "CharacterBody2D,RigidBody2D,StaticBody2D,Area2D,PhysicsServer2D");
	add("physics3d", "Physics 3D", "3D bodies, areas, joints, PhysicsServer3D.", "CharacterBody3D,RigidBody3D,StaticBody3D,Area3D,PhysicsServer3D");
	add("rendering", "Rendering", "Vulkan/mobile renderers, materials, lights, environment, RenderingServer.", "MeshInstance3D,Sprite2D,CanvasItem,RenderingServer,Environment");
	add("animation", "Animation", "AnimationPlayer,Tween, AnimationTree.", "AnimationPlayer,AnimationTree,Tween");
	add("audio", "Audio", "Players, buses, effects via AudioServer.", "AudioStreamPlayer,AudioStreamPlayer2D,AudioServer");
	add("navigation", "Navigation", "Navmesh / agents 2D+3D.", "NavigationAgent2D,NavigationAgent3D,NavigationServer2D,NavigationServer3D");
	add("input", "Input", "Actions, touch, gestures, InputMap.", "Input,InputEvent,InputMap,TouchScreenButton");
	add("resources", "Resources", "Textures, meshes, materials, save/load.", "Resource,ResourceLoader,ResourceSaver,ImageTexture");
	add("shaders", "Shaders", "Shader / VisualShader materials.", "Shader,ShaderMaterial,VisualShader");
	add("tiles", "Tilemaps", "2D tile worlds.", "TileMap,TileMapLayer,TileSet");
	add("particles", "Particles", "GPUParticles2D/3D.", "GPUParticles2D,GPUParticles3D");
	add("networking", "Multiplayer", "High-level multiplayer API / ENet / WebRTC.", "MultiplayerAPI,MultiplayerSpawner,ENetMultiplayerPeer");
	add("xr", "XR", "OpenXR / XR nodes.", "XROrigin3D,XRController3D,OpenXRInterface");
	add("export", "Export / platforms", "Android/iOS/desktop export pipelines.", "EditorExportPlatform,EditorExportPlugin");
	add("editor", "Editor tooling", "EditorPlugin, docks, inspectors (editor builds only).", "EditorPlugin,EditorInterface,EditorFileSystem");
	add("world3d", "3D World / Environment", "WorldEnvironment, sky, fog, tonemap, cameras.", "WorldEnvironment,Environment,Camera3D,DirectionalLight3D,VoxelGI");
	add("mesh_materials", "Meshes / Materials", "MeshInstance3D, StandardMaterial3D, shaders, SurfaceTool.", "MeshInstance3D,StandardMaterial3D,SurfaceTool,ArrayMesh,ImmediateMesh");
	add("noise_proc", "Procedural / Noise", "FastNoiseLite for terrain heightfields and procedural content.", "FastNoiseLite,Curve,Gradient");
	out["systems"] = systems;
	Dictionary stats = get_engine_api_stats();
	out["live_class_count"] = stats.get("class_count", 0);
	out["class_count_hint"] = "ClassDB is the full public engine API. Use search_engine_api / describe_engine_class / find_api_for_intent — do not invent APIs.";
	out["training_note"] = "The agent is not weight-trained on engine C++. It learns each turn by querying the LIVE ClassDB + EditorHelp docs (complete public surface).";
	return out;
}

Dictionary AIGameEngineKnowledge::get_engine_api_stats() {
	Dictionary out;
	LocalVector<StringName> classes;
	ClassDB::get_class_list(classes);
	int nodes = 0;
	int instantiatable = 0;
	int with_docs = 0;
	for (const StringName &cn : classes) {
		if (ClassDB::is_parent_class(cn, "Node")) {
			nodes++;
		}
		if (ClassDB::can_instantiate(cn)) {
			instantiatable++;
		}
#ifdef TOOLS_ENABLED
		if (EditorHelp::get_doc_data() && EditorHelp::get_doc_data()->class_list.getptr(String(cn))) {
			with_docs++;
		}
#endif
	}
	out["ok"] = true;
	out["class_count"] = (int)classes.size();
	out["node_classes"] = nodes;
	out["instantiatable"] = instantiatable;
	out["classes_with_editor_docs"] = with_docs;
	out["truth"] = "ClassDB enumerates the entire public Godot API available to GDScript/C++ bindings. That is how the agent 'knows the engine end to end' without memorizing every .cpp file.";
	return out;
}

Dictionary AIGameEngineKnowledge::find_api_for_intent(const String &p_intent, int p_limit) {
	Dictionary out;
	const String intent = p_intent.to_lower();
	Array queries;
	auto add_q = [&](const String &q) { queries.push_back(q); };
	if (intent.contains("terrain") || intent.contains("height") || intent.contains("mundo") || intent.contains("world") || intent.contains("ground")) {
		add_q("FastNoiseLite");
		add_q("SurfaceTool");
		add_q("MeshInstance3D");
		add_q("StaticBody3D");
		add_q("ConcavePolygonShape3D");
		add_q("HeightMapShape3D");
		add_q("StandardMaterial3D");
	}
	if (intent.contains("light") || intent.contains("ilum") || intent.contains("shadow") || intent.contains("environment") || intent.contains("sky")) {
		add_q("DirectionalLight3D");
		add_q("WorldEnvironment");
		add_q("Environment");
		add_q("Sky");
		add_q("OmniLight3D");
	}
	if (intent.contains("character") || intent.contains("player") || intent.contains("personagem") || intent.contains("fps")) {
		add_q("CharacterBody3D");
		add_q("Camera3D");
		add_q("AnimationPlayer");
		add_q("Skeleton3D");
	}
	if (intent.contains("music") || intent.contains("audio") || intent.contains("menu")) {
		add_q("AudioStreamPlayer");
		add_q("AudioServer");
	}
	if (intent.contains("texture") || intent.contains("material") || intent.contains("albedo")) {
		add_q("StandardMaterial3D");
		add_q("Texture2D");
		add_q("ImageTexture");
		add_q("BaseMaterial3D");
	}
	if (queries.is_empty()) {
		return search_engine_api(p_intent, p_limit);
	}
	Array hits;
	for (int i = 0; i < queries.size() && hits.size() < p_limit; i++) {
		Dictionary one = describe_engine_class(queries[i], false, false, false, 5);
		if ((bool)one.get("ok", false) || ClassDB::class_exists(queries[i])) {
			Dictionary h;
			h["class"] = queries[i];
			h["exists"] = ClassDB::class_exists(queries[i]);
			h["brief"] = one.get("brief", String());
			h["inherits"] = String(ClassDB::get_parent_class(queries[i]));
			hits.push_back(h);
		}
	}
	out["ok"] = true;
	out["intent"] = p_intent;
	out["api"] = hits;
	out["next"] = "Call describe_engine_class on each chosen class (methods/properties) before writing GDScript.";
	out["also"] = suggest_nodes_for_gameplay(p_intent, p_limit);
	return out;
}

Dictionary AIGameEngineKnowledge::search_engine_api(const String &p_query, int p_limit) {
	Dictionary out;
	Array hits;
	const int limit = CLAMP(p_limit, 1, 100);
	const String q = p_query.strip_edges();

	LocalVector<StringName> classes;
	ClassDB::get_class_list(classes);
	for (const StringName &cn : classes) {
		const String name = String(cn);
		bool class_hit = _match_query(name, q);
		String brief;
#ifdef TOOLS_ENABLED
		if (EditorHelp::get_doc_data()) {
			const DocData::ClassDoc *cd = EditorHelp::get_doc_data()->class_list.getptr(name);
			if (cd) {
				brief = cd->brief_description;
				if (!class_hit && _match_query(brief, q)) {
					class_hit = true;
				}
			}
		}
#endif
		if (class_hit) {
			Dictionary h;
			h["kind"] = "class";
			h["name"] = name;
			h["inherits"] = String(ClassDB::get_parent_class(cn));
			h["can_instantiate"] = ClassDB::can_instantiate(cn);
			h["is_node"] = ClassDB::is_parent_class(cn, "Node");
			h["brief"] = brief;
			hits.push_back(h);
			if (hits.size() >= limit) {
				break;
			}
		}
	}

	// Also scan method names on popular bases if still room.
	if (hits.size() < limit && !q.is_empty()) {
		PackedStringArray scan;
		scan.push_back("Node");
		scan.push_back("Node2D");
		scan.push_back("Node3D");
		scan.push_back("Control");
		scan.push_back("CharacterBody2D");
		scan.push_back("CharacterBody3D");
		scan.push_back("MeshInstance3D");
		scan.push_back("SurfaceTool");
		scan.push_back("FastNoiseLite");
		scan.push_back("StandardMaterial3D");
		scan.push_back("Environment");
		scan.push_back("DirectionalLight3D");
		scan.push_back("WorldEnvironment");
		scan.push_back("Camera3D");
		scan.push_back("StaticBody3D");
		scan.push_back("AnimationPlayer");
		scan.push_back("RenderingServer");
		scan.push_back("PhysicsServer2D");
		scan.push_back("PhysicsServer3D");
		scan.push_back("AudioServer");
		scan.push_back("AudioStreamPlayer");
		for (int i = 0; i < scan.size() && hits.size() < limit; i++) {
			List<MethodInfo> methods;
			ClassDB::get_method_list(scan[i], &methods, true);
			for (const MethodInfo &mi : methods) {
				if (_match_query(String(mi.name), q)) {
					Dictionary h;
					h["kind"] = "method";
					h["class"] = scan[i];
					h["name"] = String(mi.name);
					hits.push_back(h);
					if (hits.size() >= limit) {
						break;
					}
				}
			}
		}
	}

	out["ok"] = true;
	out["query"] = q;
	out["count"] = hits.size();
	out["results"] = hits;
	out["tip"] = "Call describe_engine_class on a hit to get methods/properties/signals + docs.";
	return out;
}

Dictionary AIGameEngineKnowledge::describe_engine_class(const String &p_class_name, bool p_include_methods, bool p_include_properties, bool p_include_signals, int p_max_items) {
	Dictionary out;
	const StringName cn = p_class_name.strip_edges();
	if (!ClassDB::class_exists(cn)) {
		out["ok"] = false;
		out["error"] = "unknown_class";
		out["class"] = String(cn);
		out["hint"] = "Use search_engine_api to find the correct class name.";
		return out;
	}
	const int max_items = CLAMP(p_max_items, 5, 200);
	out["ok"] = true;
	out["class"] = String(cn);
	out["inherits"] = String(ClassDB::get_parent_class(cn));
	out["can_instantiate"] = ClassDB::can_instantiate(cn);
	out["is_node"] = ClassDB::is_parent_class(cn, "Node");
	out["is_resource"] = ClassDB::is_parent_class(cn, "Resource");
	out["is_control"] = ClassDB::is_parent_class(cn, "Control");

#ifdef TOOLS_ENABLED
	if (EditorHelp::get_doc_data()) {
		const DocData::ClassDoc *cd = EditorHelp::get_doc_data()->class_list.getptr(String(cn));
		if (cd) {
			out["brief"] = cd->brief_description;
			out["description"] = cd->description.left(4000);
			out["docs_source"] = "EditorHelp DocTools";
		}
	}
#endif

	if (p_include_methods) {
		List<MethodInfo> methods;
		ClassDB::get_method_list(cn, &methods, true);
		Array arr;
		int n = 0;
		for (const MethodInfo &mi : methods) {
			if (String(mi.name).begins_with("_") && !String(mi.name).begins_with("_process") && !String(mi.name).begins_with("_physics") && !String(mi.name).begins_with("_ready") && !String(mi.name).begins_with("_input") && !String(mi.name).begins_with("_unhandled")) {
				continue; // skip most virtual internals for brevity unless gameplay hooks
			}
			arr.push_back(_method_to_dict(mi));
			if (++n >= max_items) {
				break;
			}
		}
		out["methods"] = arr;
		out["methods_truncated"] = methods.size() > arr.size();
	}
	if (p_include_properties) {
		List<PropertyInfo> props;
		ClassDB::get_property_list(cn, &props, true);
		Array arr;
		int n = 0;
		for (const PropertyInfo &pi : props) {
			if (!(pi.usage & PROPERTY_USAGE_EDITOR) && !(pi.usage & PROPERTY_USAGE_STORAGE)) {
				continue;
			}
			Dictionary d;
			d["name"] = String(pi.name);
			d["type"] = Variant::get_type_name(pi.type);
			if (pi.class_name != StringName()) {
				d["class"] = String(pi.class_name);
			}
			arr.push_back(d);
			if (++n >= max_items) {
				break;
			}
		}
		out["properties"] = arr;
		out["properties_truncated"] = props.size() > arr.size();
	}
	if (p_include_signals) {
		List<MethodInfo> signals;
		ClassDB::get_signal_list(cn, &signals, true);
		Array arr;
		int n = 0;
		for (const MethodInfo &si : signals) {
			arr.push_back(_method_to_dict(si));
			if (++n >= max_items) {
				break;
			}
		}
		out["signals"] = arr;
	}

	LocalVector<StringName> kids;
	ClassDB::get_inheriters_from_class(cn, kids);
	Array inheriters;
	for (int i = 0; i < (int)kids.size() && i < 40; i++) {
		inheriters.push_back(String(kids[i]));
	}
	out["direct_inheriters_sample"] = inheriters;
	out["inheriter_count"] = (int)kids.size();
	return out;
}

Dictionary AIGameEngineKnowledge::list_classes_inheriting(const String &p_base_class, int p_limit) {
	Dictionary out;
	const StringName base = p_base_class.strip_edges();
	if (!ClassDB::class_exists(base)) {
		out["ok"] = false;
		out["error"] = "unknown_base";
		return out;
	}
	LocalVector<StringName> kids;
	ClassDB::get_inheriters_from_class(base, kids);
	Array list;
	const int limit = CLAMP(p_limit, 1, 300);
	for (int i = 0; i < (int)kids.size() && list.size() < limit; i++) {
		Dictionary d;
		d["name"] = String(kids[i]);
		d["can_instantiate"] = ClassDB::can_instantiate(kids[i]);
		list.push_back(d);
	}
	out["ok"] = true;
	out["base"] = String(base);
	out["count"] = list.size();
	out["total"] = (int)kids.size();
	out["classes"] = list;
	return out;
}

Dictionary AIGameEngineKnowledge::suggest_nodes_for_gameplay(const String &p_need, int p_limit) {
	Dictionary out;
	const String need = p_need.to_lower();
	Array picks;
	auto push = [&](const String &cls, const String &why) {
		if (!ClassDB::class_exists(cls)) {
			return;
		}
		Dictionary d;
		d["class"] = cls;
		d["why"] = why;
		d["can_instantiate"] = ClassDB::can_instantiate(cls);
		picks.push_back(d);
	};
	if (need.contains("player") || need.contains("platform") || need.contains("action") || need.contains("2d")) {
		push("CharacterBody2D", "Player/enemy kinematic movement 2D");
		push("Camera2D", "Follow camera");
		push("AnimatedSprite2D", "Frame animation");
		push("GPUParticles2D", "Juice / FX");
		push("Area2D", "Coins, triggers, hitboxes");
		push("TileMapLayer", "Level tiles");
	}
	if (need.contains("3d") || need.contains("fps") || need.contains("third") || need.contains("open") || need.contains("world") || need.contains("terrain") || need.contains("mundo")) {
		push("CharacterBody3D", "Player movement 3D");
		push("Camera3D", "View");
		push("MeshInstance3D", "Meshes / terrain mesh");
		push("FastNoiseLite", "Procedural terrain height");
		push("SurfaceTool", "Build ArrayMesh terrain");
		push("StaticBody3D", "Terrain collision");
		push("DirectionalLight3D", "Sun / key light");
		push("WorldEnvironment", "Tonemap, ambient, SSAO, sky");
		push("AnimationPlayer", "Clips");
		push("OmniLight3D", "Point lighting");
	}
	if (need.contains("light") || need.contains("ilum") || need.contains("shadow")) {
		push("DirectionalLight3D", "Sun");
		push("WorldEnvironment", "Global look");
		push("Environment", "Exposure / glow / SSAO");
	}
	if (need.contains("ui") || need.contains("hud") || need.contains("menu") || need.contains("touch")) {
		push("CanvasLayer", "HUD layer");
		push("MarginContainer", "Safe-area");
		push("Button", "Touch actions");
		push("ProgressBar", "HP/meters");
		push("TextureProgressBar", "Radial meters");
		push("TouchScreenButton", "On-screen buttons with textures");
	}
	if (need.contains("race") || need.contains("car")) {
		push("VehicleBody3D", "3D vehicle physics");
		push("CharacterBody2D", "Simple 2D racer alternative");
	}
	if (need.contains("rpg") || need.contains("dialog") || need.contains("inventory")) {
		push("RichTextLabel", "Dialogue");
		push("ItemList", "Inventory lists");
		push("GridContainer", "Inventory grid");
	}
	if (need.contains("audio") || need.contains("music") || need.contains("sfx")) {
		push("AudioStreamPlayer", "BGM/SFX");
		push("AudioStreamPlayer2D", "Positional SFX");
	}
	if (picks.is_empty()) {
		// Generic fallback via search
		return search_engine_api(p_need, p_limit);
	}
	while (picks.size() > p_limit) {
		picks.remove_at(picks.size() - 1);
	}
	out["ok"] = true;
	out["need"] = p_need;
	out["suggestions"] = picks;
	out["follow_up"] = "Call describe_engine_class on chosen classes before writing scripts.";
	return out;
}

void AIGameEngineKnowledge::_bind_methods() {
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("get_engine_systems_map"), &AIGameEngineKnowledge::get_engine_systems_map);
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("get_engine_api_stats"), &AIGameEngineKnowledge::get_engine_api_stats);
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("find_api_for_intent", "intent", "limit"), &AIGameEngineKnowledge::find_api_for_intent, DEFVAL(20));
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("search_engine_api", "query", "limit"), &AIGameEngineKnowledge::search_engine_api, DEFVAL(25));
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("describe_engine_class", "class_name", "include_methods", "include_properties", "include_signals", "max_items"), &AIGameEngineKnowledge::describe_engine_class, DEFVAL(true), DEFVAL(true), DEFVAL(true), DEFVAL(80));
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("list_classes_inheriting", "base_class", "limit"), &AIGameEngineKnowledge::list_classes_inheriting, DEFVAL(80));
	ClassDB::bind_static_method("AIGameEngineKnowledge", D_METHOD("suggest_nodes_for_gameplay", "need", "limit"), &AIGameEngineKnowledge::suggest_nodes_for_gameplay, DEFVAL(20));
}
