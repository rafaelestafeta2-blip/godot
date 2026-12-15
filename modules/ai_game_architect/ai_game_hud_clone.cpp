/**************************************************************************/
/*  ai_game_hud_clone.cpp                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "ai_game_hud_clone.h"

#include "ai_game_theme_factory.h"

#include "core/crypto/crypto_core.h"
#include "core/io/dir_access.h"
#include "core/io/image.h"
#include "core/io/resource_saver.h"
#include "core/math/math_funcs.h"
#include "core/object/class_db.h"
#include "scene/resources/theme.h"

namespace {
Color _avg_region(const Ref<Image> &p_img, int p_x0, int p_y0, int p_x1, int p_y1, int p_step = 4) {
	double r = 0, g = 0, b = 0, a = 0;
	int n = 0;
	const int x0 = CLAMP(p_x0, 0, p_img->get_width() - 1);
	const int y0 = CLAMP(p_y0, 0, p_img->get_height() - 1);
	const int x1 = CLAMP(p_x1, 0, p_img->get_width() - 1);
	const int y1 = CLAMP(p_y1, 0, p_img->get_height() - 1);
	for (int y = y0; y <= y1; y += p_step) {
		for (int x = x0; x <= x1; x += p_step) {
			const Color c = p_img->get_pixel(x, y);
			r += c.r;
			g += c.g;
			b += c.b;
			a += c.a;
			n++;
		}
	}
	if (n == 0) {
		return Color(0.1f, 0.1f, 0.12f, 1);
	}
	return Color(r / n, g / n, b / n, a / n);
}

float _sat(const Color &c) {
	const float mx = MAX(c.r, MAX(c.g, c.b));
	const float mn = MIN(c.r, MIN(c.g, c.b));
	return mx <= 0.001f ? 0.0f : (mx - mn) / mx;
}
} // namespace

Dictionary AIGameHUDClone::extract_skin_from_image(const String &p_image_path) {
	Dictionary out;
	Ref<Image> img = Image::load_from_file(p_image_path);
	if (img.is_null() || img->is_empty()) {
		out["ok"] = false;
		out["error"] = "load_failed";
		return out;
	}
	if (img->get_format() != Image::FORMAT_RGBA8 && img->get_format() != Image::FORMAT_RGB8) {
		img->convert(Image::FORMAT_RGBA8);
	}

	const int w = img->get_width();
	const int h = img->get_height();
	const Color bg = _avg_region(img, 0, 0, w / 8, h / 8);
	const Color bg2 = _avg_region(img, w * 7 / 8, h * 7 / 8, w - 1, h - 1);
	const Color bg_deep = Color((bg.r + bg2.r) * 0.5f, (bg.g + bg2.g) * 0.5f, (bg.b + bg2.b) * 0.5f, 1.0f);

	// Top bar band → chrome
	const Color chrome = _avg_region(img, w / 10, h / 40, w * 9 / 10, h / 8);
	Color chrome_bg = chrome;
	chrome_bg.a = 0.82f;

	// Bottom band → panel glass
	const Color bottom = _avg_region(img, w / 10, h * 7 / 8, w * 9 / 10, h - 1);
	Color panel_glass = bottom;
	panel_glass.a = 0.78f;
	Color panel_strong = bottom.lightened(0.05f);
	panel_strong.a = 0.88f;

	// Find a saturated accent candidate by scanning a grid.
	Color accent = Color(0.20f, 0.78f, 0.72f, 1.0f);
	float best_sat = 0.15f;
	for (int y = h / 10; y < h * 9 / 10; y += MAX(4, h / 32)) {
		for (int x = w / 10; x < w * 9 / 10; x += MAX(4, w / 32)) {
			const Color c = img->get_pixel(x, y);
			const float s = _sat(c);
			if (s > best_sat && c.get_luminance() > 0.18f && c.get_luminance() < 0.92f) {
				best_sat = s;
				accent = c;
				accent.a = 1.0f;
			}
		}
	}

	const Color text_primary = bg_deep.get_luminance() < 0.45f ? Color(0.94f, 0.96f, 0.98f, 1.0f) : Color(0.08f, 0.09f, 0.11f, 1.0f);
	const Color text_muted = text_primary.lerp(bg_deep, 0.35f);

	// Heuristic radius from image size (phone HUDs tend toward ~16–22).
	const int radius_md = CLAMP((int)(MIN(w, h) * 0.018f), 12, 24);
	const int radius_sm = MAX(8, radius_md - 6);
	const int radius_lg = radius_md + 6;
	const int safe_margin = CLAMP((int)(MIN(w, h) * 0.035f), 20, 40);
	const int title_size = CLAMP((int)(h * 0.035f), 22, 36);
	const int caption_size = CLAMP((int)(h * 0.018f), 12, 18);
	const int button_font = CLAMP((int)(h * 0.022f), 14, 20);
	const int h_sep = CLAMP((int)(w * 0.012f), 8, 18);

	Dictionary skin;
	skin["bg_deep"] = bg_deep;
	skin["panel_glass"] = panel_glass;
	skin["panel_glass_strong"] = panel_strong;
	skin["chrome_bg"] = chrome_bg;
	skin["accent"] = accent;
	skin["accent_soft"] = Color(accent.r, accent.g, accent.b, 0.22f);
	skin["text_primary"] = text_primary;
	skin["text_muted"] = text_muted;
	skin["radius_sm"] = radius_sm;
	skin["radius_md"] = radius_md;
	skin["radius_lg"] = radius_lg;
	skin["safe_margin"] = safe_margin;
	skin["title_font_size"] = title_size;
	skin["caption_font_size"] = caption_size;
	skin["button_font_size"] = button_font;
	skin["h_separation"] = h_sep;
	skin["v_separation"] = h_sep;
	skin["touch_min_height"] = 52;
	skin["source_width"] = w;
	skin["source_height"] = h;

	out["ok"] = true;
	out["path"] = p_image_path;
	out["skin"] = skin;
	out["note"] = "Sampled palette/spacing from reference. Apply via extract_hud_skin_from_reference / reference theme.";
	return out;
}

Dictionary AIGameHUDClone::save_reference_theme(const Dictionary &p_skin) {
	Dictionary out;
	Ref<Theme> theme = AIGameThemeFactory::create_theme_from_tokens(p_skin);
	Error err = DirAccess::make_dir_recursive_absolute("res://ai_game_architect/design_system");
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		out["ok"] = false;
		out["error"] = "mkdir_failed";
		return out;
	}
	err = ResourceSaver::save(theme, REFERENCE_THEME_PATH, ResourceSaver::FLAG_CHANGE_PATH);
	out["ok"] = err == OK;
	out["path"] = REFERENCE_THEME_PATH;
	out["code"] = err;
	out["skin"] = p_skin;
	return out;
}

Dictionary AIGameHUDClone::compare_images(const String &p_reference_path, const String &p_preview_path, float p_pass_threshold) {
	Dictionary out;
	Ref<Image> a = Image::load_from_file(p_reference_path);
	Ref<Image> b = Image::load_from_file(p_preview_path);
	if (a.is_null() || a->is_empty() || b.is_null() || b->is_empty()) {
		out["ok"] = false;
		out["error"] = "load_failed";
		out["reference"] = p_reference_path;
		out["preview"] = p_preview_path;
		return out;
	}
	a->convert(Image::FORMAT_RGBA8);
	b->convert(Image::FORMAT_RGBA8);

	const int tw = 320;
	const int th = MAX(1, (int)((float)tw * (float)a->get_height() / (float)MAX(1, a->get_width())));
	a->resize(tw, th, Image::INTERPOLATE_LANCZOS);
	b->resize(tw, th, Image::INTERPOLATE_LANCZOS);

	Ref<Image> diff;
	diff.instantiate();
	diff->initialize_data(tw, th, false, Image::FORMAT_RGBA8);

	double mae = 0.0;
	double mae_struct = 0.0;
	const int block = 8;
	int blocks = 0;
	for (int by = 0; by < th; by += block) {
		for (int bx = 0; bx < tw; bx += block) {
			double br = 0, bg = 0, bb = 0;
			double cr = 0, cg = 0, cb = 0;
			int bn = 0;
			for (int y = by; y < MIN(th, by + block); y++) {
				for (int x = bx; x < MIN(tw, bx + block); x++) {
					const Color ca = a->get_pixel(x, y);
					const Color cbcol = b->get_pixel(x, y);
					const float dr = Math::abs(ca.r - cbcol.r);
					const float dg = Math::abs(ca.g - cbcol.g);
					const float db = Math::abs(ca.b - cbcol.b);
					const float d = (dr + dg + db) / 3.0f;
					mae += d;
					br += ca.r;
					bg += ca.g;
					bb += ca.b;
					cr += cbcol.r;
					cg += cbcol.g;
					cb += cbcol.b;
					bn++;
					const float heat = CLAMP(d * 2.2f, 0.0f, 1.0f);
					diff->set_pixel(x, y, Color(heat, 1.0f - heat, 0.15f, 1.0f));
				}
			}
			if (bn > 0) {
				br /= bn;
				bg /= bn;
				bb /= bn;
				cr /= bn;
				cg /= bn;
				cb /= bn;
				mae_struct += (Math::abs(br - cr) + Math::abs(bg - cg) + Math::abs(bb - cb)) / 3.0;
				blocks++;
			}
		}
	}
	const double pixels = (double)tw * (double)th;
	mae /= MAX(1.0, pixels);
	mae_struct /= MAX(1, blocks);
	const float similarity = CLAMP(1.0f - (float)(mae * 0.65 + mae_struct * 0.35), 0.0f, 1.0f);
	const float threshold = CLAMP(p_pass_threshold, 0.5f, 0.98f);

	DirAccess::make_dir_recursive_absolute("res://ai_game_architect/previews");
	diff->save_png(DIFF_PATH);

	out["ok"] = true;
	out["similarity"] = similarity;
	out["mae"] = mae;
	out["structural_mae"] = mae_struct;
	out["pass_threshold"] = threshold;
	out["passed"] = similarity >= threshold;
	out["grade"] = similarity >= 0.92f ? "NEAR_CLONE" : (similarity >= threshold ? "CLOSE_MATCH" : "NEEDS_REFINE");
	out["diff_path"] = DIFF_PATH;
	out["reference"] = p_reference_path;
	out["preview"] = p_preview_path;
	out["hint"] = out["passed"].booleanize()
			? String("Similarity passed. Ship or micro-tweak typography only.")
			: String("Below threshold. Adjust measured rects / colors / texts and re-run compare_hud_to_reference. Diff heatmap at diff_path.");
	return out;
}

Dictionary AIGameHUDClone::crop_icons_from_reference(const String &p_image_path, const Array &p_icon_rects) {
	Dictionary out;
	Ref<Image> img = Image::load_from_file(p_image_path);
	if (img.is_null() || img->is_empty()) {
		out["ok"] = false;
		out["error"] = "load_failed";
		return out;
	}
	img->convert(Image::FORMAT_RGBA8);
	const int w = img->get_width();
	const int h = img->get_height();
	DirAccess::make_dir_recursive_absolute("res://ai_game_architect/references/icons");

	Array saved;
	for (int i = 0; i < p_icon_rects.size(); i++) {
		Dictionary r = p_icon_rects[i];
		const String name = String(r.get("name", vformat("icon_%d", i))).validate_filename();
		const float nx = CLAMP((float)r.get("x", 0.0), 0.0f, 1.0f);
		const float ny = CLAMP((float)r.get("y", 0.0), 0.0f, 1.0f);
		const float nw = CLAMP((float)r.get("w", 0.05), 0.01f, 1.0f);
		const float nh = CLAMP((float)r.get("h", 0.05), 0.01f, 1.0f);
		const int x = (int)(nx * w);
		const int y = (int)(ny * h);
		const int cw = MAX(1, (int)(nw * w));
		const int ch = MAX(1, (int)(nh * h));
		Ref<Image> crop = img->get_region(Rect2i(x, y, MIN(cw, w - x), MIN(ch, h - y)));
		const String path = String("res://ai_game_architect/references/icons/") + name + ".png";
		Error err = crop->save_png(path);
		Dictionary item;
		item["name"] = name;
		item["path"] = path;
		item["ok"] = err == OK;
		saved.push_back(item);
	}
	out["ok"] = true;
	out["icons"] = saved;
	out["count"] = saved.size();
	return out;
}

Dictionary AIGameHUDClone::encode_image_for_gemini(const String &p_image_path, int p_max_edge) {
	Dictionary out;
	Ref<Image> img = Image::load_from_file(p_image_path);
	if (img.is_null() || img->is_empty()) {
		out["ok"] = false;
		out["error"] = "load_failed";
		return out;
	}
	const int longest = MAX(img->get_width(), img->get_height());
	if (longest > p_max_edge) {
		const float scale = (float)p_max_edge / (float)longest;
		img->resize(MAX(1, (int)(img->get_width() * scale)), MAX(1, (int)(img->get_height() * scale)), Image::INTERPOLATE_LANCZOS);
	}
	Vector<uint8_t> buf = img->save_jpg_to_buffer(0.85f);
	out["ok"] = true;
	out["mime"] = "image/jpeg";
	out["base64"] = CryptoCore::b64_encode_str(buf.ptr(), buf.size());
	out["width"] = img->get_width();
	out["height"] = img->get_height();
	out["path"] = p_image_path;
	out["bytes"] = buf.size();
	return out;
}

String AIGameHUDClone::clone_workflow_instructions() {
	return String(
			"HUD CLONE WORKFLOW (closest possible match to a reference screenshot):\n"
			"1) extract_hud_skin_from_reference — sample palette/radii/spacing → reference theme.\n"
			"2) get_hud_layout_spec_help — use mode=\"measured\" with normalized rect {x,y,w,h} in 0..1 for EVERY visible control.\n"
			"3) Optional crop_hud_icons_from_reference for icon/sprite chips.\n"
			"4) apply_hud_from_layout_spec with measured rects + theme_path of the reference theme.\n"
			"5) Open/play the HUD scene, capture_viewport_preview to the clone preview path.\n"
			"6) compare_hud_to_reference — if passed=false, read diff heatmap + adjust rects/colors and repeat.\n"
			"7) Target similarity >= 0.82 (CLOSE_MATCH) or >= 0.92 (NEAR_CLONE).\n"
			"Controls cannot become a photographic bitmap; measured anchors + skin + icon crops + diff loop is the clone path.\n");
}

void AIGameHUDClone::_bind_methods() {
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("extract_skin_from_image", "image_path"), &AIGameHUDClone::extract_skin_from_image);
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("save_reference_theme", "skin"), &AIGameHUDClone::save_reference_theme);
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("compare_images", "reference_path", "preview_path", "pass_threshold"), &AIGameHUDClone::compare_images, DEFVAL(0.82f));
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("crop_icons_from_reference", "image_path", "icon_rects"), &AIGameHUDClone::crop_icons_from_reference);
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("encode_image_for_gemini", "image_path", "max_edge"), &AIGameHUDClone::encode_image_for_gemini, DEFVAL(1024));
	ClassDB::bind_static_method("AIGameHUDClone", D_METHOD("clone_workflow_instructions"), &AIGameHUDClone::clone_workflow_instructions);
}
