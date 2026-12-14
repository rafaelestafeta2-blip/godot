/**************************************************************************/
/*  ai_game_asset_library.cpp                                             */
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

#include "ai_game_asset_library.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#include "core/os/os.h"

namespace {
void _push_unique(Array &r_list, const String &p_path) {
	if (p_path.is_empty()) {
		return;
	}
	for (int i = 0; i < r_list.size(); i++) {
		if (String(r_list[i]) == p_path) {
			return;
		}
	}
	r_list.push_back(p_path);
}

PackedStringArray _tags_from_path(const String &p_path) {
	PackedStringArray tags;
	const String lower = p_path.to_lower();
	auto maybe = [&](const char *key) {
		if (lower.contains(key)) {
			tags.push_back(key);
		}
	};
	maybe("player");
	maybe("enemy");
	maybe("weapon");
	maybe("vehicle");
	maybe("car");
	maybe("ui");
	maybe("hud");
	maybe("icon");
	maybe("terrain");
	maybe("prop");
	maybe("fx");
	maybe("music");
	maybe("sfx");
	maybe("ambient");
	maybe("character");
	maybe("item");
	return tags;
}

int _score_query(const String &p_path, const PackedStringArray &p_tags, const String &p_query) {
	const String q = p_query.to_lower().strip_edges();
	if (q.is_empty()) {
		return 1;
	}
	int score = 0;
	const String lower = p_path.to_lower();
	PackedStringArray words = q.split(" ", false);
	for (int i = 0; i < words.size(); i++) {
		const String w = words[i];
		if (w.length() < 2) {
			continue;
		}
		if (lower.contains(w)) {
			score += 3;
		}
		for (int t = 0; t < p_tags.size(); t++) {
			if (String(p_tags[t]).contains(w) || w.contains(p_tags[t])) {
				score += 2;
			}
		}
	}
	return score;
}
} // namespace

PackedStringArray AIGameAssetLibrary::kind_names() {
	PackedStringArray kinds;
	kinds.push_back("models_3d");
	kinds.push_back("materials");
	kinds.push_back("textures");
	kinds.push_back("audio");
	kinds.push_back("scenes");
	kinds.push_back("shaders");
	kinds.push_back("themes");
	return kinds;
}

void AIGameAssetLibrary::enrich_project_file_buckets(Dictionary &r_files) {
	if (!r_files.has("materials")) {
		r_files["materials"] = Array();
	}
	if (!r_files.has("textures")) {
		r_files["textures"] = Array();
	}
	if (!r_files.has("shaders")) {
		r_files["shaders"] = Array();
	}
	if (!r_files.has("models_3d")) {
		r_files["models_3d"] = Array();
	}

	Array resources = r_files.get("resources", Array());
	Array materials = r_files.get("materials", Array());
	Array textures = r_files.get("textures", Array());
	Array shaders = r_files.get("shaders", Array());
	Array models = r_files.get("models_3d", Array());
	Array assets_3d = r_files.get("assets_3d", Array());
	Array assets_2d = r_files.get("assets_2d", Array());

	for (int i = 0; i < assets_3d.size(); i++) {
		_push_unique(models, assets_3d[i]);
	}
	for (int i = 0; i < assets_2d.size(); i++) {
		_push_unique(textures, assets_2d[i]);
	}

	for (int i = 0; i < resources.size(); i++) {
		const String path = resources[i];
		const String lower = path.to_lower();
		if (lower.contains("material") || lower.ends_with(".material") || lower.contains("/mat_") || lower.contains("_mat.")) {
			_push_unique(materials, path);
			continue;
		}
		if (lower.contains("shader") || lower.ends_with(".gdshader") || lower.ends_with(".glsl")) {
			_push_unique(shaders, path);
			continue;
		}
		if (lower.contains("texture") || lower.contains("/tex_") || lower.contains("_tex.")) {
			_push_unique(textures, path);
			continue;
		}
		// Best-effort type probe for .tres/.res without fully loading heavy scenes.
		if ((path.ends_with(".tres") || path.ends_with(".res")) && ResourceLoader::exists(path)) {
			const String type = ResourceLoader::get_resource_type(path);
			if (type.contains("Material")) {
				_push_unique(materials, path);
			} else if (type.contains("Texture") || type.contains("Image")) {
				_push_unique(textures, path);
			} else if (type.contains("Shader")) {
				_push_unique(shaders, path);
			} else if (type.contains("Mesh") || type.contains("PackedScene")) {
				_push_unique(models, path);
			}
		}
	}

	r_files["materials"] = materials;
	r_files["textures"] = textures;
	r_files["shaders"] = shaders;
	r_files["models_3d"] = models;
}

Dictionary AIGameAssetLibrary::build_catalog(const Dictionary &p_project_files) {
	Dictionary files = p_project_files;
	enrich_project_file_buckets(files);

	Dictionary catalog;
	catalog["generated_at_msec"] = OS::get_singleton()->get_ticks_msec();
	catalog["policy"] = "Prefer reusing catalog assets before creating new placeholders.";

	Array entries;
	auto add_kind = [&](const String &kind, const String &bucket) {
		Array list = files.get(bucket, Array());
		for (int i = 0; i < list.size(); i++) {
			const String path = list[i];
			Dictionary e;
			e["path"] = path;
			e["kind"] = kind;
			e["name"] = path.get_file();
			e["tags"] = _tags_from_path(path);
			entries.push_back(e);
		}
	};
	add_kind("models_3d", "models_3d");
	add_kind("materials", "materials");
	add_kind("textures", "textures");
	add_kind("audio", "audio");
	add_kind("scenes", "scenes");
	add_kind("shaders", "shaders");
	add_kind("themes", "themes");

	catalog["count"] = entries.size();
	catalog["entries"] = entries;
	catalog["kinds"] = kind_names();
	return catalog;
}

Error AIGameAssetLibrary::save_catalog(const Dictionary &p_catalog) {
	Error err = DirAccess::make_dir_recursive_absolute(LIBRARY_DIR);
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		return err;
	}
	Ref<FileAccess> f = FileAccess::open(CATALOG_PATH, FileAccess::WRITE);
	if (f.is_null()) {
		return ERR_CANT_CREATE;
	}
	f->store_string(JSON::stringify(p_catalog, "\t"));
	return OK;
}

Dictionary AIGameAssetLibrary::load_catalog() {
	Dictionary out;
	if (!FileAccess::exists(CATALOG_PATH)) {
		out["ok"] = false;
		out["error"] = "catalog_missing";
		return out;
	}
	Ref<FileAccess> f = FileAccess::open(CATALOG_PATH, FileAccess::READ);
	if (f.is_null()) {
		out["ok"] = false;
		out["error"] = "cant_read";
		return out;
	}
	Ref<JSON> parser;
	parser.instantiate();
	if (parser->parse(f->get_as_text()) != OK) {
		out["ok"] = false;
		out["error"] = "invalid_json";
		return out;
	}
	Variant data = parser->get_data();
	if (data.get_type() != Variant::DICTIONARY) {
		out["ok"] = false;
		out["error"] = "invalid_root";
		return out;
	}
	out = data;
	out["ok"] = true;
	out["path"] = CATALOG_PATH;
	return out;
}

Dictionary AIGameAssetLibrary::list_reusable_assets(const String &p_kind, int p_limit) {
	Dictionary catalog = load_catalog();
	Dictionary out;
	out["ok"] = catalog.get("ok", false);
	out["path"] = CATALOG_PATH;
	if (!(bool)out["ok"]) {
		out["error"] = catalog.get("error", "catalog_unavailable");
		out["assets"] = Array();
		return out;
	}

	Array entries = catalog.get("entries", Array());
	Array filtered;
	const String kind = p_kind.strip_edges().to_lower();
	for (int i = 0; i < entries.size(); i++) {
		Dictionary e = entries[i];
		if (!kind.is_empty() && String(e.get("kind", "")).to_lower() != kind) {
			continue;
		}
		filtered.push_back(e);
		if (filtered.size() >= p_limit) {
			break;
		}
	}
	out["assets"] = filtered;
	out["count"] = filtered.size();
	out["kind"] = kind;
	return out;
}

Dictionary AIGameAssetLibrary::suggest_assets_for_task(const String &p_query, int p_limit) {
	Dictionary catalog = load_catalog();
	Dictionary out;
	out["ok"] = catalog.get("ok", false);
	out["query"] = p_query;
	if (!(bool)out["ok"]) {
		out["error"] = catalog.get("error", "catalog_unavailable");
		out["suggestions"] = Array();
		return out;
	}

	struct Scored {
		int score = 0;
		Dictionary entry;
	};
	Vector<Scored> scored;
	Array entries = catalog.get("entries", Array());
	for (int i = 0; i < entries.size(); i++) {
		Dictionary e = entries[i];
		PackedStringArray tags = e.get("tags", PackedStringArray());
		const int score = _score_query(e.get("path", String()), tags, p_query);
		if (score <= 0) {
			continue;
		}
		Scored s;
		s.score = score;
		s.entry = e;
		scored.push_back(s);
	}
	// Stable enough insertion sort (small N).
	for (int i = 1; i < scored.size(); i++) {
		Scored key = scored[i];
		int j = i - 1;
		while (j >= 0 && scored[j].score < key.score) {
			scored.write[j + 1] = scored[j];
			j--;
		}
		scored.write[j + 1] = key;
	}

	Array suggestions;
	for (int i = 0; i < scored.size() && suggestions.size() < p_limit; i++) {
		Dictionary e = scored[i].entry;
		e["score"] = scored[i].score;
		suggestions.push_back(e);
	}
	out["suggestions"] = suggestions;
	out["count"] = suggestions.size();
	return out;
}

void AIGameAssetLibrary::_bind_methods() {
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("build_catalog", "project_files"), &AIGameAssetLibrary::build_catalog);
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("save_catalog", "catalog"), &AIGameAssetLibrary::save_catalog);
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("load_catalog"), &AIGameAssetLibrary::load_catalog);
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("list_reusable_assets", "kind", "limit"), &AIGameAssetLibrary::list_reusable_assets, DEFVAL(String()), DEFVAL(50));
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("suggest_assets_for_task", "query", "limit"), &AIGameAssetLibrary::suggest_assets_for_task, DEFVAL(12));
	ClassDB::bind_static_method("AIGameAssetLibrary", D_METHOD("kind_names"), &AIGameAssetLibrary::kind_names);
}
