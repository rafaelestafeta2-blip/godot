/**************************************************************************/
/*  ai_game_autocorrector.cpp                                             */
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

#include "ai_game_autocorrector.h"

#include "ai_game_aaaa_pack.h"
#include "ai_game_architect_tools.h"
#include "ai_game_hud_builder.h"
#include "ai_game_theme_factory.h"

#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "scene/gui/control.h"
#include "scene/gui/margin_container.h"
#include "scene/main/canvas_layer.h"
#include "scene/main/node.h"
#include "scene/resources/packed_scene.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_interface.h"
#endif

namespace {
Dictionary _issue(const String &p_code, const String &p_node, const String &p_detail, const String &p_severity = "warning") {
	Dictionary d;
	d["code"] = p_code;
	d["node"] = p_node;
	d["detail"] = p_detail;
	d["severity"] = p_severity;
	return d;
}

Dictionary _fix(const String &p_code, const String &p_node, const String &p_detail) {
	Dictionary d;
	d["code"] = p_code;
	d["node"] = p_node;
	d["detail"] = p_detail;
	return d;
}
} // namespace

void AIGameAutocorrector::_analyze_control(Control *p_control, Array &r_issues, Array &r_fixes_applied, bool p_apply_fixes) {
	ERR_FAIL_NULL(p_control);
	const String path = String(p_control->get_path());
	const String class_name = p_control->get_class();
	const bool is_container = AIGameHUDBuilder::is_layout_container_class(class_name) || p_control->is_class("Container");

	const real_t left = p_control->get_anchor(SIDE_LEFT);
	const real_t right = p_control->get_anchor(SIDE_RIGHT);
	const real_t top = p_control->get_anchor(SIDE_TOP);
	const real_t bottom = p_control->get_anchor(SIDE_BOTTOM);
	const bool uses_anchors = !(Math::is_zero_approx(left) && Math::is_zero_approx(top) && Math::is_zero_approx(right) && Math::is_zero_approx(bottom));
	const Vector2 pos = p_control->get_position();

	if (!is_container && !uses_anchors && (Math::abs(pos.x) > 0.01 || Math::abs(pos.y) > 0.01)) {
		r_issues.push_back(_issue("absolute_position", path, "Control uses absolute position without anchors.", "error"));
		if (p_apply_fixes) {
			Control *parent_ctrl = Object::cast_to<Control>(p_control->get_parent());
			const Size2 parent_size = parent_ctrl ? parent_ctrl->get_size() : Size2();
			// Never pile every broken widget at top-left — that destroys menus.
			// Convert absolute position into normalized anchors when parent size is known.
			if (parent_ctrl && parent_size.x > 1.0f && parent_size.y > 1.0f) {
				const Size2 sz = p_control->get_size();
				const float x = CLAMP(pos.x / parent_size.x, 0.0f, 0.98f);
				const float y = CLAMP(pos.y / parent_size.y, 0.0f, 0.98f);
				const float w = CLAMP((sz.x > 1.0f ? sz.x : 48.0f) / parent_size.x, 0.02f, 1.0f - x);
				const float h = CLAMP((sz.y > 1.0f ? sz.y : 48.0f) / parent_size.y, 0.02f, 1.0f - y);
				p_control->set_anchor(SIDE_LEFT, x);
				p_control->set_anchor(SIDE_TOP, y);
				p_control->set_anchor(SIDE_RIGHT, x + w);
				p_control->set_anchor(SIDE_BOTTOM, y + h);
				p_control->set_offset(SIDE_LEFT, 0);
				p_control->set_offset(SIDE_TOP, 0);
				p_control->set_offset(SIDE_RIGHT, 0);
				p_control->set_offset(SIDE_BOTTOM, 0);
				r_fixes_applied.push_back(_fix("absolute_to_anchors", path, "Converted absolute position into normalized anchors (no top-left pile)."));
			} else if (parent_ctrl && AIGameHUDBuilder::is_layout_container_class(parent_ctrl->get_class())) {
				p_control->set_position(Vector2());
				p_control->set_h_size_flags(Control::SIZE_EXPAND_FILL);
				r_fixes_applied.push_back(_fix("reset_absolute_in_container", path, "Cleared absolute position inside container; expand-fill."));
			} else {
				r_fixes_applied.push_back(_fix("absolute_position_flagged", path, "Flagged absolute position; skipped destructive top-left reset."));
			}
		}
	}

	// Offsets that look wildly off-canvas.
	const real_t offset_left = p_control->get_offset(SIDE_LEFT);
	const real_t offset_top = p_control->get_offset(SIDE_TOP);
	if (Math::abs(offset_left) > 4000.0 || Math::abs(offset_top) > 4000.0) {
		r_issues.push_back(_issue("offscreen_offsets", path, "Control offsets appear far off-screen.", "warning"));
		if (p_apply_fixes) {
			p_control->set_offset(SIDE_LEFT, 0);
			p_control->set_offset(SIDE_TOP, 0);
			r_fixes_applied.push_back(_fix("clamp_offsets", path, "Reset extreme left/top offsets to 0."));
		}
	}

	bool ancestor_has_theme = p_control->get_theme().is_valid();
	if (!ancestor_has_theme) {
		Node *n = p_control->get_parent();
		while (n) {
			Control *c = Object::cast_to<Control>(n);
			if (c && c->get_theme().is_valid()) {
				ancestor_has_theme = true;
				break;
			}
			n = n->get_parent();
		}
	}
	if (!ancestor_has_theme) {
		r_issues.push_back(_issue("missing_theme", path, "No base_game_theme on control or ancestors.", "warning"));
		if (p_apply_fixes) {
			AIGameHUDBuilder::apply_base_theme_to_control(p_control);
			r_fixes_applied.push_back(_fix("apply_theme", path, "Applied base_game_theme.tres."));
		}
	}

	// Sibling overlap heuristic: two full-rect Controls under same parent (not containers) fight for space.
	Node *parent = p_control->get_parent();
	if (parent && uses_anchors && Math::is_equal_approx(left, 0) && Math::is_equal_approx(top, 0) && Math::is_equal_approx(right, 1) && Math::is_equal_approx(bottom, 1)) {
		int full_rect_siblings = 0;
		for (int i = 0; i < parent->get_child_count(); i++) {
			Control *sib = Object::cast_to<Control>(parent->get_child(i));
			if (!sib || AIGameHUDBuilder::is_layout_container_class(sib->get_class())) {
				continue;
			}
			if (Math::is_equal_approx(sib->get_anchor(SIDE_LEFT), 0) && Math::is_equal_approx(sib->get_anchor(SIDE_TOP), 0) &&
					Math::is_equal_approx(sib->get_anchor(SIDE_RIGHT), 1) && Math::is_equal_approx(sib->get_anchor(SIDE_BOTTOM), 1)) {
				full_rect_siblings++;
			}
		}
		if (full_rect_siblings >= 2 && !is_container) {
			r_issues.push_back(_issue("overlapping_full_rect", path, "Multiple full-rect Controls under the same parent may overlap. Prefer VBox/HBox.", "warning"));
		}
	}
}

void AIGameAutocorrector::_ensure_hud_safe_area(Node *p_root, Array &r_issues, Array &r_fixes_applied, bool p_apply_fixes) {
	ERR_FAIL_NULL(p_root);
	TypedArray<Node> layers = p_root->find_children("*", "CanvasLayer", true, false);
	for (int i = 0; i < layers.size(); i++) {
		CanvasLayer *layer = Object::cast_to<CanvasLayer>(layers[i]);
		if (!layer) {
			continue;
		}
		const String lname = String(layer->get_name()).to_lower();
		if (!(lname.contains("hud") || lname.contains("ui") || layer->get_child_count() > 0)) {
			continue;
		}
		bool has_safe = false;
		for (int c = 0; c < layer->get_child_count(); c++) {
			if (Object::cast_to<MarginContainer>(layer->get_child(c))) {
				has_safe = true;
				MarginContainer *safe = Object::cast_to<MarginContainer>(layer->get_child(c));
				// Pixel-match / measured HUD clones intentionally use margin 0. Inflating
				// margins shifts every button off the reference layout ("menu fora de layout").
				bool pixel_match = false;
				for (int sc = 0; sc < safe->get_child_count(); sc++) {
					Control *content = Object::cast_to<Control>(safe->get_child(sc));
					if (!content || String(content->get_name()) != "Content") {
						continue;
					}
					for (int gc = 0; gc < content->get_child_count(); gc++) {
						Control *kid = Object::cast_to<Control>(content->get_child(gc));
						if (!kid) {
							continue;
						}
						const real_t al = kid->get_anchor(SIDE_LEFT);
						const real_t at = kid->get_anchor(SIDE_TOP);
						const real_t ar = kid->get_anchor(SIDE_RIGHT);
						const real_t ab = kid->get_anchor(SIDE_BOTTOM);
						const bool full = Math::is_equal_approx(al, 0) && Math::is_equal_approx(at, 0) && Math::is_equal_approx(ar, 1) && Math::is_equal_approx(ab, 1);
						if (!full && (ar - al) > 0.001 && (ab - at) > 0.001) {
							pixel_match = true;
							break;
						}
					}
				}
				const int margin = AIGameThemeFactory::compute_safe_margin(24);
				if (!pixel_match && safe->get_theme_constant("margin_left") < margin / 2) {
					r_issues.push_back(_issue("safe_area_margins", String(safe->get_path()), "Safe-area margins look too small for mobile.", "warning"));
					if (p_apply_fixes) {
						AIGameThemeFactory::apply_safe_margins_to_container(safe, 24);
						r_fixes_applied.push_back(_fix("safe_area_margins", String(safe->get_path()), "Applied mobile safe-area margins."));
					}
				} else if (pixel_match) {
					r_fixes_applied.push_back(_fix("skip_margin_inflate", String(safe->get_path()), "Measured/pixel-match HUD detected — kept zero margins."));
				}
				AIGameHUDBuilder::apply_base_theme_to_control(safe);
				// Ensure Content expands under MarginContainer (otherwise buttons collapse).
				for (int sc = 0; sc < safe->get_child_count(); sc++) {
					Control *content = Object::cast_to<Control>(safe->get_child(sc));
					if (!content) {
						continue;
					}
					if (content->get_h_size_flags() == 0 || content->get_v_size_flags() == 0) {
						if (p_apply_fixes) {
							content->set_h_size_flags(Control::SIZE_EXPAND_FILL);
							content->set_v_size_flags(Control::SIZE_EXPAND_FILL);
							r_fixes_applied.push_back(_fix("content_expand_fill", String(content->get_path()), "Set Content SIZE_EXPAND_FILL under SafeArea."));
						}
					}
				}
			}
		}
		if (!has_safe) {
			r_issues.push_back(_issue("missing_safe_area", String(layer->get_path()), "HUD CanvasLayer lacks MarginContainer safe-area child.", "error"));
			if (p_apply_fixes) {
				// Move existing children under a new SafeArea.
				MarginContainer *safe = memnew(MarginContainer);
				safe->set_name("SafeArea");
				safe->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
				AIGameThemeFactory::apply_safe_margins_to_container(safe, 24);
				AIGameHUDBuilder::apply_base_theme_to_control(safe);

				Vector<Node *> kids;
				for (int c = 0; c < layer->get_child_count(); c++) {
					kids.push_back(layer->get_child(c));
				}
				layer->add_child(safe);
				safe->set_owner(layer->get_owner() ? layer->get_owner() : layer);
				for (Node *kid : kids) {
					layer->remove_child(kid);
					safe->add_child(kid);
					if (kid->get_owner() == nullptr) {
						kid->set_owner(safe->get_owner());
					}
				}
				r_fixes_applied.push_back(_fix("inject_safe_area", String(layer->get_path()), "Injected MarginContainer SafeArea under HUD layer."));
			}
		}
	}
}

void AIGameAutocorrector::_collect_issues(Node *p_node, Array &r_issues, Array &r_fixes_applied, bool p_apply_fixes) {
	ERR_FAIL_NULL(p_node);

	// Broken script attachment.
	Variant script_var = p_node->get_script();
	if (script_var.get_type() != Variant::NIL) {
		Ref<Script> script = script_var;
		if (script.is_null()) {
			r_issues.push_back(_issue("broken_script", String(p_node->get_path()), "Script reference is null.", "error"));
			if (p_apply_fixes) {
				p_node->set_script(Variant());
				r_fixes_applied.push_back(_fix("clear_broken_script", String(p_node->get_path()), "Cleared null script reference."));
			}
		} else {
			const String spath = script->get_path();
			if (!spath.is_empty() && !ResourceLoader::exists(spath)) {
				r_issues.push_back(_issue("missing_script_file", String(p_node->get_path()), "Script path missing on disk: " + spath, "error"));
			}
		}
	}

	// Broken NodePath properties.
	List<PropertyInfo> props;
	p_node->get_property_list(&props);
	for (const PropertyInfo &pi : props) {
		if (pi.type != Variant::NODE_PATH || !(pi.usage & PROPERTY_USAGE_EDITOR)) {
			continue;
		}
		NodePath np = p_node->get(pi.name);
		if (np.is_empty()) {
			continue;
		}
		if (p_node->get_node_or_null(np) == nullptr) {
			r_issues.push_back(_issue("broken_nodepath", String(p_node->get_path()), "Property '" + String(pi.name) + "' points to missing node: " + String(np), "error"));
		}
	}

	Control *control = Object::cast_to<Control>(p_node);
	if (control) {
		_analyze_control(control, r_issues, r_fixes_applied, p_apply_fixes);
	}

	for (int i = 0; i < p_node->get_child_count(); i++) {
		_collect_issues(p_node->get_child(i), r_issues, r_fixes_applied, p_apply_fixes);
	}
}

Dictionary AIGameAutocorrector::analyze_and_fix(const Ref<AIGameArchitectTools> &p_tools, bool p_apply_fixes, bool p_capture_preview) {
	Dictionary out;
	Array issues;
	Array fixes;

	Dictionary errors;
	if (p_tools.is_valid()) {
		errors = p_tools->read_runtime_errors(80, false);
	} else {
		errors["ok"] = false;
		errors["errors"] = Array();
	}
	Array runtime_errors = errors.get("errors", Array());
	for (int i = 0; i < runtime_errors.size(); i++) {
		Dictionary e = runtime_errors[i];
		issues.push_back(_issue("runtime_" + String(e.get("type", "error")), String(e.get("file", "")), String(e.get("error", "")) + " " + String(e.get("explanation", "")), String(e.get("type", "error")) == "warning" ? "warning" : "error"));
	}

	Node *root = nullptr;
	bool owns_root = false;
#ifdef TOOLS_ENABLED
	root = EditorInterface::get_singleton() ? EditorInterface::get_singleton()->get_edited_scene_root() : nullptr;
#endif
	if (!root && ResourceLoader::exists("res://scenes/main.tscn")) {
		Ref<PackedScene> packed = ResourceLoader::load("res://scenes/main.tscn");
		if (packed.is_valid()) {
			root = packed->instantiate();
			owns_root = root != nullptr;
		}
	}
	if (!root) {
		// Still run static AAAA quality gate when no live scene tree is available.
		Dictionary gate = AIGameAAAAPack::run_static_quality_gate();
		out["ok"] = true;
		out["clean"] = runtime_errors.is_empty() && (bool)gate.get("clean", false);
		out["issues"] = issues;
		out["fixes_applied"] = fixes;
		out["quality_gate"] = gate;
		out["note"] = "no_scene_tree_used_quality_gate";
		return out;
	}

	_ensure_hud_safe_area(root, issues, fixes, p_apply_fixes);
	_collect_issues(root, issues, fixes, p_apply_fixes);

	Dictionary hud_validation;
	TypedArray<Node> controls = root->find_children("*", "Control", true, false);
	if (!controls.is_empty()) {
		Control *c = Object::cast_to<Control>(controls[0]);
		if (c) {
			hud_validation = AIGameHUDBuilder::validate_control_layout(c, true);
			Array violations = hud_validation.get("violations", Array());
			for (int i = 0; i < violations.size(); i++) {
				issues.push_back(violations[i]);
			}
		}
	}

	Dictionary preview;
#ifdef TOOLS_ENABLED
	if (p_capture_preview && p_tools.is_valid() && EditorInterface::get_singleton()) {
		preview = p_tools->capture_viewport_preview();
	}
	if (p_apply_fixes && EditorInterface::get_singleton() && !owns_root) {
		EditorInterface::get_singleton()->mark_scene_as_unsaved();
	}
#endif
	if (p_apply_fixes && owns_root) {
		Ref<PackedScene> save_packed;
		save_packed.instantiate();
		if (save_packed->pack(root) == OK) {
			ResourceSaver::save(save_packed, "res://scenes/main.tscn");
			fixes.push_back(_fix("saved_main_scene", "res://scenes/main.tscn", "Persisted autocorrect fixes to main.tscn."));
		}
	}

	int error_count = 0;
	for (int i = 0; i < issues.size(); i++) {
		Dictionary iss = issues[i];
		if (String(iss.get("severity", "warning")) == "error" || String(iss.get("rule", "")) == "no_absolute_position") {
			error_count++;
		}
	}

	Dictionary gate = AIGameAAAAPack::run_static_quality_gate();
	out["ok"] = true;
	out["clean"] = error_count == 0 && Array(hud_validation.get("violations", Array())).is_empty();
	out["issue_count"] = issues.size();
	out["error_count"] = error_count;
	out["issues"] = issues;
	out["fixes_applied"] = fixes;
	out["runtime_errors"] = errors;
	out["hud_validation"] = hud_validation;
	out["preview"] = preview;
	out["quality_gate"] = gate;
	out["scene_source"] = owns_root ? "loaded_main_tscn" : "edited_scene";
#ifdef TOOLS_ENABLED
	out["scene_tree"] = (!owns_root && p_tools.is_valid()) ? p_tools->inspect_scene_tree() : Dictionary();
#endif
	if (owns_root) {
		memdelete(root);
	}
	return out;
}

Dictionary AIGameAutocorrector::run_cycle(const Ref<AIGameArchitectTools> &p_tools, int p_max_passes) {
	Dictionary out;
	Array passes;
	bool clean = false;
	const int max_passes = CLAMP(p_max_passes, 1, 4);
	for (int i = 0; i < max_passes; i++) {
		Dictionary pass = analyze_and_fix(p_tools, true, i == max_passes - 1 || i == 0);
		pass["pass_index"] = i;
		passes.push_back(pass);
		clean = pass.get("clean", false);
		if (clean) {
			break;
		}
	}
	out["ok"] = true;
	out["clean"] = clean;
	out["passes"] = passes;
	out["pass_count"] = passes.size();
	if (!passes.is_empty()) {
		Dictionary last = passes[passes.size() - 1];
		out["issues"] = last.get("issues", Array());
		out["fixes_applied"] = last.get("fixes_applied", Array());
		out["preview"] = last.get("preview", Dictionary());
		out["error_count"] = last.get("error_count", 0);
	}
	return out;
}

void AIGameAutocorrector::_bind_methods() {
	ClassDB::bind_static_method("AIGameAutocorrector", D_METHOD("analyze_and_fix", "tools", "apply_fixes", "capture_preview"), &AIGameAutocorrector::analyze_and_fix, DEFVAL(true), DEFVAL(true));
	ClassDB::bind_static_method("AIGameAutocorrector", D_METHOD("run_cycle", "tools", "max_passes"), &AIGameAutocorrector::run_cycle, DEFVAL(2));
}
