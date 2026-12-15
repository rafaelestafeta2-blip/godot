/**************************************************************************/
/*  ai_game_aaaa_pack.h                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include "core/string/ustring.h"
#include "core/variant/dictionary.h"

// Richer phone-native content packs used by scaffold_mobile_game (AAAA path).
class AIGameAAAAPack {
public:
	static String action_player_script();
	static String action_enemy_script();
	static String action_coin_script();
	static String action_game_manager_script();
	static String action_hud_script();
	static String action_joystick_script();
	static String action_main_scene_tscn(const String &p_title);

	static String rpg_player_script();
	static String rpg_hud_script();
	static String rpg_main_scene_tscn(const String &p_title);

	static String racing_player_script();
	static String racing_hud_script();
	static String racing_main_scene_tscn(const String &p_title);

	static Dictionary action_quality_checklist();
	static Dictionary quality_checklist_for_genre(const String &p_genre);
	static String android_export_presets_snippet();
	static Dictionary run_static_quality_gate(const String &p_genre = "action_mobile");
	static Dictionary validate_gdscript_source(const String &p_path, const String &p_code);
	static String studio_hud_rules_text();
};
