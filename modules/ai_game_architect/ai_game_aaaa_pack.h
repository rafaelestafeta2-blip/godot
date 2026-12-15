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
	static Dictionary action_quality_checklist();
	static String android_export_presets_snippet();
	static Dictionary run_static_quality_gate();
};
