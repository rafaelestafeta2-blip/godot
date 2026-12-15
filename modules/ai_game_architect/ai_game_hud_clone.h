/**************************************************************************/
/*  ai_game_hud_clone.h                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

class Image;

// Pixel-close HUD cloning helpers: skin extraction, image diff, measured layout support.
class AIGameHUDClone : public RefCounted {
	GDCLASS(AIGameHUDClone, RefCounted);

protected:
	static void _bind_methods();

public:
	static constexpr const char *REFERENCE_THEME_PATH = "res://ai_game_architect/design_system/reference_hud_theme.tres";
	static constexpr const char *DIFF_PATH = "res://ai_game_architect/previews/hud_diff.png";
	static constexpr const char *LAST_PREVIEW_PATH = "res://ai_game_architect/previews/hud_clone_preview.png";

	static Dictionary extract_skin_from_image(const String &p_image_path);
	static Dictionary save_reference_theme(const Dictionary &p_skin);
	static Dictionary compare_images(const String &p_reference_path, const String &p_preview_path, float p_pass_threshold = 0.82f);
	static Dictionary crop_icons_from_reference(const String &p_image_path, const Array &p_icon_rects);
	static Dictionary encode_image_for_gemini(const String &p_image_path, int p_max_edge = 1024);
	static String clone_workflow_instructions();
};
