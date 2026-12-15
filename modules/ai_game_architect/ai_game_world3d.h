/**************************************************************************/
/*  ai_game_world3d.h                                                     */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

// AAAA 3D world scaffolds + intent-based asset application (AI-Studio style).
class AIGameWorld3D : public RefCounted {
	GDCLASS(AIGameWorld3D, RefCounted);

protected:
	static void _bind_methods();

public:
	static String terrain_script();
	static String player_controller_script();
	static String camera_follow_script();
	static String game_director_script();
	static String menu_music_script();
	static String world_main_scene_tscn(const String &p_title);
	static Dictionary scaffold_open_world_3d(const String &p_title = String());
	static Dictionary apply_assets_by_intent(const String &p_intent, const Dictionary &p_project_files, const String &p_folder_hint = String());
	static Dictionary improve_lighting_preset(const String &p_mood = "cinematic");
	static String aaaa_3d_agent_contract();
};
