/**************************************************************************/
/*  ai_game_asset_library.h                                               */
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

#pragma once

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

class AIGameAssetLibrary : public RefCounted {
	GDCLASS(AIGameAssetLibrary, RefCounted);

public:
	static constexpr const char *LIBRARY_DIR = "res://ai_game_architect/asset_library";
	static constexpr const char *CATALOG_PATH = "res://ai_game_architect/asset_library/catalog.json";

protected:
	static void _bind_methods();

public:
	// Enrich inspect_project_files buckets with materials/meshes/textures/shaders.
	static void enrich_project_file_buckets(Dictionary &r_files);
	static Dictionary build_catalog(const Dictionary &p_project_files);
	static Error save_catalog(const Dictionary &p_catalog);
	static Dictionary load_catalog();
	static Dictionary list_reusable_assets(const String &p_kind = String(), int p_limit = 50);
	static Dictionary suggest_assets_for_task(const String &p_query, int p_limit = 12);
	static PackedStringArray kind_names();
};
