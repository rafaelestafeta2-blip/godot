/**************************************************************************/
/*  ai_game_github_import.h                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

// Fetch a GitHub repo (incl. Google AI Studio web games) and produce a native Godot rebuild brief.
class AIGameGitHubImport : public RefCounted {
	GDCLASS(AIGameGitHubImport, RefCounted);

protected:
	static void _bind_methods();

public:
	static constexpr const char *CACHE_DIR = "user://ai_game_architect/github_cache";
	static constexpr const char *IMPORT_ASSETS_DIR = "res://ai_game_architect/imports";

	static Dictionary parse_github_url(const String &p_url);
	static Dictionary fetch_github_repo(const String &p_url, const String &p_branch = String());
	static Dictionary analyze_project_dir(const String &p_dir);
	static Dictionary copy_usable_assets(const String &p_source_dir, const String &p_dest_dir = String());
	static Dictionary import_github_project(const String &p_url, const String &p_branch = String());
	static String build_native_rebuild_prompt(const Dictionary &p_import_result);
};
