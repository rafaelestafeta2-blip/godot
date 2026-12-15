/**************************************************************************/
/*  ai_game_theme_factory.cpp                                             */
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

#include "ai_game_theme_factory.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "scene/gui/margin_container.h"
#include "scene/resources/style_box_flat.h"
#include "servers/display/display_server.h"

namespace {
Ref<StyleBoxFlat> _make_glass_panel(const Color &p_bg, float p_radius, float p_border_alpha = 0.18f) {
	Ref<StyleBoxFlat> style;
	style.instantiate();
	style->set_bg_color(p_bg);
	style->set_corner_radius_all((int)p_radius);
	style->set_border_width_all(1);
	style->set_border_color(Color(1, 1, 1, p_border_alpha));
	style->set_shadow_color(Color(0, 0, 0, 0.45f));
	style->set_shadow_size(10);
	style->set_shadow_offset(Vector2(0, 4));
	style->set_content_margin_all(16);
	style->set_anti_aliased(true);
	return style;
}

Ref<StyleBoxFlat> _make_button_style(const Color &p_bg, float p_radius, bool p_pressed = false) {
	Ref<StyleBoxFlat> style;
	style.instantiate();
	style->set_bg_color(p_bg);
	style->set_corner_radius_all((int)p_radius);
	style->set_border_width_all(1);
	style->set_border_color(Color(1, 1, 1, p_pressed ? 0.28f : 0.14f));
	style->set_shadow_color(Color(0, 0, 0, p_pressed ? 0.15f : 0.35f));
	style->set_shadow_size(p_pressed ? 2 : 8);
	style->set_shadow_offset(Vector2(0, p_pressed ? 1 : 3));
	style->set_content_margin_individual(18, 12, 18, 12);
	style->set_anti_aliased(true);
	return style;
}
} // namespace

bool AIGameThemeFactory::is_touch_primary_platform() {
#ifdef ANDROID_ENABLED
	return true;
#else
	// Editor on tablets / phones may still be touch-primary.
	if (DisplayServer::get_singleton() && DisplayServer::get_singleton()->is_touchscreen_available()) {
		return true;
	}
	return false;
#endif
}

int AIGameThemeFactory::compute_safe_margin(int p_base_margin) {
	int margin = MAX(p_base_margin, 16);
	if (!DisplayServer::get_singleton()) {
		return is_touch_primary_platform() ? MAX(margin, 28) : margin;
	}
	const Rect2i usable = DisplayServer::get_singleton()->screen_get_usable_rect();
	const Rect2i safe = DisplayServer::get_singleton()->get_display_safe_area();
	// Approximate inset from screen edges into the safe rectangle.
	const int inset_l = MAX(0, safe.position.x - usable.position.x);
	const int inset_t = MAX(0, safe.position.y - usable.position.y);
	const int inset_r = MAX(0, (usable.position.x + usable.size.x) - (safe.position.x + safe.size.x));
	const int inset_b = MAX(0, (usable.position.y + usable.size.y) - (safe.position.y + safe.size.y));
	const int inset = MAX(MAX(inset_l, inset_r), MAX(inset_t, inset_b));
	margin = MAX(margin, inset > 0 ? inset : margin);
	if (is_touch_primary_platform()) {
		margin = MAX(margin, 28);
	}
	return margin;
}

void AIGameThemeFactory::apply_safe_margins_to_container(MarginContainer *p_container, int p_base_margin) {
	ERR_FAIL_NULL(p_container);
	const int margin = compute_safe_margin(p_base_margin);
	p_container->add_theme_constant_override("margin_left", margin);
	p_container->add_theme_constant_override("margin_top", margin);
	p_container->add_theme_constant_override("margin_right", margin);
	p_container->add_theme_constant_override("margin_bottom", margin);
}

Dictionary AIGameThemeFactory::get_design_tokens() {
	Dictionary tokens;
	tokens["bg_deep"] = Color(0.05f, 0.07f, 0.10f, 1.0f);
	tokens["panel_glass"] = Color(0.08f, 0.10f, 0.14f, 0.78f);
	tokens["panel_glass_strong"] = Color(0.10f, 0.12f, 0.18f, 0.88f);
	tokens["accent"] = Color(0.20f, 0.78f, 0.72f, 1.0f); // teal, avoids purple/default AI look
	tokens["accent_soft"] = Color(0.20f, 0.78f, 0.72f, 0.22f);
	tokens["danger"] = Color(0.92f, 0.32f, 0.38f, 1.0f);
	tokens["warning"] = Color(0.95f, 0.72f, 0.28f, 1.0f);
	tokens["success"] = Color(0.35f, 0.82f, 0.48f, 1.0f);
	tokens["text_primary"] = Color(0.94f, 0.96f, 0.98f, 1.0f);
	tokens["text_muted"] = Color(0.70f, 0.76f, 0.82f, 1.0f);
	tokens["radius_sm"] = 10;
	tokens["radius_md"] = 16;
	tokens["radius_lg"] = 22;
	tokens["safe_margin"] = compute_safe_margin(24);
	tokens["touch_min_height"] = is_touch_primary_platform() ? 52 : 48;
	tokens["touch_primary"] = is_touch_primary_platform();
	return tokens;
}

String AIGameThemeFactory::get_hud_ui_rules_text() {
	return String(
			"# AI Game Architect — Studio-grade HUD Rules (mandatory)\n\n"
			"1. NEVER place Control nodes with absolute `position = Vector2(...)` for layout.\n"
			"2. NEVER ship default Godot gray StyleBoxes; always apply `base_game_theme.tres`.\n"
			"3. Root HUD must be: `CanvasLayer` → `MarginContainer` (safe-area) → layout containers.\n"
			"4. Prefer containers + size flags; wrap status rows in `GlassPanel` / `HUDChrome` PanelContainers.\n"
			"5. Design tokens: deep glass, teal accent, large HUDTitle, pill ProgressBars, AccentButton >= 52px.\n"
			"6. Touch targets >= 52px on phones; virtual joystick or clear left/right pads.\n"
			"7. One job per section (top status / playfield gap / bottom actions). No floating badge clutter.\n"
			"8. Before inventing UI node types, call describe_engine_class / search_engine_api.\n"
			"9. Match Google AI Studio polish: hierarchy, breathing space, glass chrome, strong contrast.\n");
}

Ref<Theme> AIGameThemeFactory::create_base_game_theme() {
	return create_theme_from_tokens(Dictionary());
}

Ref<Theme> AIGameThemeFactory::create_theme_from_tokens(const Dictionary &p_token_overrides) {
	Dictionary t = get_design_tokens();
	Array keys = p_token_overrides.keys();
	for (int i = 0; i < keys.size(); i++) {
		t[keys[i]] = p_token_overrides[keys[i]];
	}
	const Color panel_glass = t["panel_glass"];
	const Color panel_glass_strong = t["panel_glass_strong"];
	const Color accent = t["accent"];
	const Color text_primary = t["text_primary"];
	const Color text_muted = t["text_muted"];
	const int radius_md = t["radius_md"];
	const int radius_sm = t["radius_sm"];
	const int radius_lg = t["radius_lg"];
	const int touch_min = t["touch_min_height"];
	const Color chrome_bg = t.get("chrome_bg", Color(0.07f, 0.09f, 0.13f, 0.82f));
	const int title_size = (int)t.get("title_font_size", 30);
	const int caption_size = (int)t.get("caption_font_size", 14);
	const int button_font = (int)t.get("button_font_size", 17);
	const int h_sep = (int)t.get("h_separation", 12);
	const int v_sep = (int)t.get("v_separation", 12);

	Ref<Theme> theme;
	theme.instantiate();

	Ref<StyleBoxFlat> panel = _make_glass_panel(panel_glass, radius_md);
	Ref<StyleBoxFlat> panel_strong = _make_glass_panel(panel_glass_strong, radius_md, 0.22f);

	theme->set_stylebox("panel", "Panel", panel);
	theme->set_stylebox("panel", "PanelContainer", panel_strong);

	Ref<StyleBoxFlat> btn_normal = _make_button_style(Color(accent.r, accent.g, accent.b, 0.18f), radius_sm);
	Ref<StyleBoxFlat> btn_hover = _make_button_style(Color(accent.r, accent.g, accent.b, 0.28f), radius_sm);
	Ref<StyleBoxFlat> btn_pressed = _make_button_style(Color(accent.r, accent.g, accent.b, 0.40f), radius_sm, true);
	Ref<StyleBoxFlat> btn_disabled = _make_button_style(Color(0.2f, 0.22f, 0.26f, 0.55f), radius_sm);

	theme->set_stylebox("normal", "Button", btn_normal);
	theme->set_stylebox("hover", "Button", btn_hover);
	theme->set_stylebox("pressed", "Button", btn_pressed);
	theme->set_stylebox("disabled", "Button", btn_disabled);
	theme->set_stylebox("focus", "Button", btn_hover);
	theme->set_color("font_color", "Button", text_primary);
	theme->set_color("font_hover_color", "Button", text_primary);
	theme->set_color("font_pressed_color", "Button", text_primary);
	theme->set_color("font_disabled_color", "Button", text_muted);
	theme->set_constant("h_separation", "Button", 8);
	theme->set_font_size("font_size", "Button", 16);

	theme->set_color("font_color", "Label", text_primary);
	theme->set_color("font_shadow_color", "Label", Color(0, 0, 0, 0.55f));
	theme->set_constant("shadow_offset_x", "Label", 0);
	theme->set_constant("shadow_offset_y", "Label", 1);
	theme->set_font_size("font_size", "Label", 16);

	theme->set_type_variation("HUDTitle", "Label");
	theme->set_font_size("font_size", "HUDTitle", title_size);
	theme->set_color("font_color", "HUDTitle", text_primary);
	theme->set_constant("shadow_offset_y", "HUDTitle", 2);

	theme->set_type_variation("HUDCaption", "Label");
	theme->set_font_size("font_size", "HUDCaption", caption_size);
	theme->set_color("font_color", "HUDCaption", text_muted);

	theme->set_type_variation("HUDChip", "Label");
	theme->set_font_size("font_size", "HUDChip", 12);
	theme->set_color("font_color", "HUDChip", accent);

	theme->set_type_variation("GlassPanel", "PanelContainer");
	theme->set_stylebox("panel", "GlassPanel", panel);

	// Studio chrome bar (top status / bottom tray) — skin can override chrome_bg.
	Ref<StyleBoxFlat> chrome = _make_glass_panel(chrome_bg, radius_lg, 0.28f);
	chrome->set_content_margin_individual(16, 12, 16, 12);
	chrome->set_shadow_size(18);
	chrome->set_shadow_color(Color(0, 0, 0, 0.35f));
	theme->set_type_variation("HUDChrome", "PanelContainer");
	theme->set_stylebox("panel", "HUDChrome", chrome);

	theme->set_type_variation("AccentButton", "Button");
	Ref<StyleBoxFlat> accent_btn = _make_button_style(accent, radius_md);
	accent_btn->set_content_margin_individual(18, 14, 18, 14);
	Ref<StyleBoxFlat> accent_btn_hover = _make_button_style(accent.lightened(0.1f), radius_md);
	accent_btn_hover->set_content_margin_individual(18, 14, 18, 14);
	Ref<StyleBoxFlat> accent_btn_pressed = _make_button_style(accent.darkened(0.08f), radius_md, true);
	accent_btn_pressed->set_content_margin_individual(18, 14, 18, 14);
	theme->set_stylebox("normal", "AccentButton", accent_btn);
	theme->set_stylebox("hover", "AccentButton", accent_btn_hover);
	theme->set_stylebox("pressed", "AccentButton", accent_btn_pressed);
	const Color accent_font = accent.get_luminance() > 0.55f ? Color(0.04f, 0.07f, 0.09f, 1.0f) : text_primary;
	theme->set_color("font_color", "AccentButton", accent_font);
	theme->set_font_size("font_size", "AccentButton", button_font);
	theme->set_constant("minimum_height", "AccentButton", touch_min);

	theme->set_type_variation("GhostButton", "Button");
	Ref<StyleBoxFlat> ghost = _make_button_style(Color(1, 1, 1, 0.06f), radius_md);
	ghost->set_border_width_all(1);
	ghost->set_border_color(Color(1, 1, 1, 0.14f));
	ghost->set_content_margin_individual(16, 12, 16, 12);
	theme->set_stylebox("normal", "GhostButton", ghost);
	theme->set_stylebox("hover", "GhostButton", btn_hover);
	theme->set_stylebox("pressed", "GhostButton", btn_pressed);
	theme->set_color("font_color", "GhostButton", text_primary);

	Ref<StyleBoxFlat> progress_bg = _make_glass_panel(Color(0.10f, 0.12f, 0.16f, 0.95f), 999);
	progress_bg->set_content_margin_all(3);
	progress_bg->set_shadow_size(0);
	progress_bg->set_border_width_all(1);
	progress_bg->set_border_color(Color(1, 1, 1, 0.08f));
	Ref<StyleBoxFlat> progress_fill;
	progress_fill.instantiate();
	progress_fill->set_bg_color(accent);
	progress_fill->set_corner_radius_all(999);
	progress_fill->set_shadow_size(6);
	progress_fill->set_shadow_color(Color(accent.r, accent.g, accent.b, 0.35f));
	theme->set_stylebox("background", "ProgressBar", progress_bg);
	theme->set_stylebox("fill", "ProgressBar", progress_fill);
	theme->set_color("font_color", "ProgressBar", text_primary);
	theme->set_font_size("font_size", "ProgressBar", 12);

	Ref<StyleBoxFlat> line_edit = _make_glass_panel(Color(0.07f, 0.09f, 0.12f, 0.92f), radius_sm, 0.12f);
	line_edit->set_content_margin_individual(14, 10, 14, 10);
	theme->set_stylebox("normal", "LineEdit", line_edit);
	theme->set_stylebox("focus", "LineEdit", line_edit);
	theme->set_color("font_color", "LineEdit", text_primary);
	theme->set_color("font_placeholder_color", "LineEdit", text_muted);

	theme->set_constant("separation", "HBoxContainer", h_sep);
	theme->set_constant("separation", "VBoxContainer", v_sep);
	const int safe_margin = (int)t["safe_margin"];
	theme->set_constant("margin_left", "MarginContainer", safe_margin);
	theme->set_constant("margin_top", "MarginContainer", safe_margin);
	theme->set_constant("margin_right", "MarginContainer", safe_margin);
	theme->set_constant("margin_bottom", "MarginContainer", safe_margin);

	// Expose tokens as custom theme constants/colors for tooling.
	theme->set_color("accent", "AIGameDesign", accent);
	theme->set_color("text_primary", "AIGameDesign", text_primary);
	theme->set_color("text_muted", "AIGameDesign", text_muted);
	theme->set_constant("touch_min_height", "AIGameDesign", touch_min);
	theme->set_constant("safe_margin", "AIGameDesign", safe_margin);

	return theme;
}

Error AIGameThemeFactory::ensure_design_system_on_disk(const String &p_project_dir) {
	const String base = p_project_dir.is_empty() ? String("res://ai_game_architect/design_system") : p_project_dir.path_join("ai_game_architect/design_system");

	Error err = DirAccess::make_dir_recursive_absolute(base);
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		return err;
	}

	Ref<Theme> theme = create_base_game_theme();
	const String theme_path = base.path_join("base_game_theme.tres");
	err = ResourceSaver::save(theme, theme_path, ResourceSaver::FLAG_CHANGE_PATH);
	if (err != OK) {
		return err;
	}

	Ref<FileAccess> rules = FileAccess::open(base.path_join("HUD_UI_RULES.md"), FileAccess::WRITE);
	if (rules.is_null()) {
		return ERR_CANT_CREATE;
	}
	rules->store_string(get_hud_ui_rules_text());

	return OK;
}

void AIGameThemeFactory::_bind_methods() {
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("create_base_game_theme"), &AIGameThemeFactory::create_base_game_theme);
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("create_theme_from_tokens", "token_overrides"), &AIGameThemeFactory::create_theme_from_tokens);
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("ensure_design_system_on_disk", "project_dir"), &AIGameThemeFactory::ensure_design_system_on_disk, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("get_design_tokens"), &AIGameThemeFactory::get_design_tokens);
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("get_hud_ui_rules_text"), &AIGameThemeFactory::get_hud_ui_rules_text);
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("compute_safe_margin", "base_margin"), &AIGameThemeFactory::compute_safe_margin, DEFVAL(24));
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("apply_safe_margins_to_container", "container", "base_margin"), &AIGameThemeFactory::apply_safe_margins_to_container, DEFVAL(24));
	ClassDB::bind_static_method("AIGameThemeFactory", D_METHOD("is_touch_primary_platform"), &AIGameThemeFactory::is_touch_primary_platform);
}
