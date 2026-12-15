/**************************************************************************/
/*  ai_game_github_import.cpp                                             */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#include "ai_game_github_import.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/object/class_db.h"
#include "core/os/os.h"

namespace {
bool _is_asset_ext(const String &p_ext) {
	const String e = p_ext.to_lower();
	return e == "png" || e == "jpg" || e == "jpeg" || e == "webp" || e == "gif" || e == "svg" ||
			e == "wav" || e == "ogg" || e == "mp3" || e == "glb" || e == "gltf" || e == "obj" || e == "tres" || e == "res";
}

bool _should_skip_dir(const String &p_name) {
	return p_name == ".git" || p_name == "node_modules" || p_name == ".next" || p_name == "dist" ||
			p_name == "build" || p_name == ".cache" || p_name == "__pycache__" || p_name == ".godot" ||
			p_name == "vendor" || p_name == ".svn";
}

void _collect_files(const String &p_dir, Array &r_files, int &r_count, int p_limit) {
	if (r_count >= p_limit) {
		return;
	}
	Ref<DirAccess> da = DirAccess::open(p_dir);
	if (da.is_null()) {
		return;
	}
	da->list_dir_begin();
	String name = da->get_next();
	while (!name.is_empty()) {
		if (name == "." || name == "..") {
			name = da->get_next();
			continue;
		}
		const String path = p_dir.path_join(name);
		if (da->current_is_dir()) {
			if (!_should_skip_dir(name)) {
				_collect_files(path, r_files, r_count, p_limit);
			}
		} else {
			Dictionary f;
			f["path"] = path;
			f["name"] = name;
			f["ext"] = name.get_extension().to_lower();
			f["size"] = FileAccess::get_size(path);
			r_files.push_back(f);
			r_count++;
			if (r_count >= p_limit) {
				break;
			}
		}
		name = da->get_next();
	}
}

String _read_text_capped(const String &p_path, int p_max_chars) {
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::READ);
	if (f.is_null()) {
		return String();
	}
	String s = f->get_as_text();
	if (s.length() > p_max_chars) {
		return s.substr(0, p_max_chars) + "\n/* …truncated… */\n";
	}
	return s;
}

String _rel_to(const String &p_root, const String &p_path) {
	if (p_path.begins_with(p_root)) {
		String rel = p_path.substr(p_root.length());
		while (rel.begins_with("/") || rel.begins_with("\\")) {
			rel = rel.substr(1);
		}
		return rel;
	}
	return p_path.get_file();
}

Error _run_cmd(const List<String> &p_args, String &r_out) {
	if (p_args.is_empty()) {
		return ERR_INVALID_PARAMETER;
	}
	const List<String>::Element *e = p_args.front();
	const String exe = e->get();
	List<String> args;
	for (e = e->next(); e; e = e->next()) {
		args.push_back(e->get());
	}
	int exit_code = 0;
	Error err = OS::get_singleton()->execute(exe, args, &r_out, &exit_code, true);
	if (err != OK) {
		return err;
	}
	if (exit_code != 0) {
		r_out += vformat("\n[exit=%d]", exit_code);
		return FAILED;
	}
	return OK;
}
} // namespace

Dictionary AIGameGitHubImport::parse_github_url(const String &p_url) {
	Dictionary out;
	String url = p_url.strip_edges();
	if (url.is_empty()) {
		out["ok"] = false;
		out["error"] = "empty_url";
		return out;
	}

	// Accept owner/repo shorthand.
	if (!url.contains("://") && url.count("/") == 1) {
		out["ok"] = true;
		out["owner"] = url.get_slice("/", 0);
		out["repo"] = url.get_slice("/", 1).trim_suffix(".git");
		out["branch"] = "";
		out["https"] = vformat("https://github.com/%s/%s", String(out["owner"]), String(out["repo"]));
		return out;
	}

	url = url.replace("git@", "https://");
	url = url.replace("github.com:", "github.com/");
	url = url.trim_suffix(".git");

	const int gh = url.find("github.com/");
	if (gh < 0) {
		out["ok"] = false;
		out["error"] = "not_github_url";
		out["hint"] = "Use https://github.com/owner/repo (public). Google AI Studio exports pushed to GitHub work.";
		return out;
	}
	String rest = url.substr(gh + String("github.com/").length());
	while (rest.begins_with("/")) {
		rest = rest.substr(1);
	}
	PackedStringArray parts = rest.split("/");
	if (parts.size() < 2) {
		out["ok"] = false;
		out["error"] = "missing_owner_repo";
		return out;
	}
	const String owner = parts[0];
	const String repo = parts[1];
	String branch;
	if (parts.size() >= 4 && (parts[2] == "tree" || parts[2] == "blob")) {
		branch = parts[3];
	}

	out["ok"] = true;
	out["owner"] = owner;
	out["repo"] = repo;
	out["branch"] = branch;
	out["https"] = vformat("https://github.com/%s/%s", owner, repo);
	return out;
}

Dictionary AIGameGitHubImport::fetch_github_repo(const String &p_url, const String &p_branch) {
	Dictionary out;
	Dictionary parsed = parse_github_url(p_url);
	if (!(bool)parsed.get("ok", false)) {
		return parsed;
	}
	const String owner = parsed.get("owner", String());
	const String repo = parsed.get("repo", String());
	String branch = p_branch.strip_edges();
	if (branch.is_empty()) {
		branch = parsed.get("branch", String());
	}
	if (branch.is_empty()) {
		branch = "HEAD";
	}

	const String cache_root = OS::get_singleton()->get_user_data_dir().path_join("ai_game_architect/github_cache");
	DirAccess::make_dir_recursive_absolute(cache_root);
	const String stamp = itos(OS::get_singleton()->get_ticks_msec());
	const String work = cache_root.path_join(owner + "_" + repo + "_" + stamp);
	DirAccess::make_dir_recursive_absolute(work);
	const String zip_path = work.path_join("repo.zip");
	const String extract_dir = work.path_join("src");
	DirAccess::make_dir_recursive_absolute(extract_dir);

	const String zip_url = vformat("https://api.github.com/repos/%s/%s/zipball/%s", owner, repo, branch);

	List<String> curl_args;
	curl_args.push_back("curl");
	curl_args.push_back("-fsSL");
	curl_args.push_back("-A");
	curl_args.push_back("AIGameArchitect/1.0");
	curl_args.push_back("-H");
	curl_args.push_back("Accept: application/vnd.github+json");
	curl_args.push_back("-o");
	curl_args.push_back(zip_path);
	curl_args.push_back(zip_url);

	String cout;
	Error err = _run_cmd(curl_args, cout);
	if (err != OK || !FileAccess::exists(zip_path) || FileAccess::get_size(zip_path) < 64) {
		// Fallback: shallow git clone
		List<String> git_args;
		git_args.push_back("git");
		git_args.push_back("clone");
		git_args.push_back("--depth");
		git_args.push_back("1");
		if (branch != "HEAD") {
			git_args.push_back("--branch");
			git_args.push_back(branch);
		}
		git_args.push_back(vformat("https://github.com/%s/%s.git", owner, repo));
		git_args.push_back(extract_dir.path_join("repo"));
		String gout;
		Error gerrc = _run_cmd(git_args, gout);
		if (gerrc != OK) {
			out["ok"] = false;
			out["error"] = "fetch_failed";
			out["curl_log"] = cout;
			out["git_log"] = gout;
			out["url"] = zip_url;
			out["hint"] = "Repo must be public. Private repos need git credentials on this machine.";
			return out;
		}
		out["ok"] = true;
		out["method"] = "git_clone";
		out["local_dir"] = extract_dir.path_join("repo");
		out["owner"] = owner;
		out["repo"] = repo;
		out["branch"] = branch;
		out["https"] = parsed.get("https", String());
		return out;
	}

	List<String> unzip_args;
	unzip_args.push_back("unzip");
	unzip_args.push_back("-q");
	unzip_args.push_back(zip_path);
	unzip_args.push_back("-d");
	unzip_args.push_back(extract_dir);
	String uout;
	err = _run_cmd(unzip_args, uout);
	if (err != OK) {
		out["ok"] = false;
		out["error"] = "unzip_failed";
		out["detail"] = uout;
		return out;
	}

	// Zipball extracts to a single top-level folder owner-repo-sha/
	String local_dir = extract_dir;
	Ref<DirAccess> da = DirAccess::open(extract_dir);
	if (da.is_valid()) {
		da->list_dir_begin();
		String n = da->get_next();
		PackedStringArray dirs;
		while (!n.is_empty()) {
			if (n != "." && n != ".." && da->current_is_dir()) {
				dirs.push_back(extract_dir.path_join(n));
			}
			n = da->get_next();
		}
		if (dirs.size() == 1) {
			local_dir = dirs[0];
		}
	}

	out["ok"] = true;
	out["method"] = "zipball";
	out["local_dir"] = local_dir;
	out["zip_path"] = zip_path;
	out["owner"] = owner;
	out["repo"] = repo;
	out["branch"] = branch;
	out["https"] = parsed.get("https", String());
	return out;
}

Dictionary AIGameGitHubImport::analyze_project_dir(const String &p_dir) {
	Dictionary out;
	if (p_dir.is_empty() || !DirAccess::dir_exists_absolute(p_dir)) {
		out["ok"] = false;
		out["error"] = "dir_missing";
		return out;
	}

	Array files;
	int count = 0;
	_collect_files(p_dir, files, count, 800);

	bool has_project_godot = false;
	bool has_package_json = false;
	bool has_index_html = false;
	bool has_vite = false;
	bool has_three = false;
	bool has_phaser = false;
	bool has_react = false;
	bool has_canvas = false;
	bool mentions_aistudio = false;

	Array source_samples;
	Array asset_files;
	String readme_text;
	String package_json_text;
	String main_hint;

	for (int i = 0; i < files.size(); i++) {
		Dictionary f = files[i];
		const String path = f.get("path", String());
		const String name = String(f.get("name", String())).to_lower();
		const String ext = String(f.get("ext", String()));
		const String rel = _rel_to(p_dir, path);

		if (name == "project.godot") {
			has_project_godot = true;
		}
		if (name == "package.json") {
			has_package_json = true;
			package_json_text = _read_text_capped(path, 8000);
			if (package_json_text.to_lower().contains("three")) {
				has_three = true;
			}
			if (package_json_text.to_lower().contains("phaser")) {
				has_phaser = true;
			}
			if (package_json_text.to_lower().contains("react")) {
				has_react = true;
			}
			if (package_json_text.to_lower().contains("vite")) {
				has_vite = true;
			}
			if (package_json_text.to_lower().contains("ai studio") || package_json_text.to_lower().contains("aistudio") || package_json_text.to_lower().contains("@google/genai")) {
				mentions_aistudio = true;
			}
		}
		if (name == "index.html" || name == "main.html") {
			has_index_html = true;
			const String html = _read_text_capped(path, 6000);
			if (html.to_lower().contains("canvas")) {
				has_canvas = true;
			}
			if (html.to_lower().contains("ai studio") || html.to_lower().contains("aistudio")) {
				mentions_aistudio = true;
			}
		}
		if (name == "readme.md" || name == "readme.txt") {
			readme_text = _read_text_capped(path, 6000);
			if (readme_text.to_lower().contains("ai studio") || readme_text.to_lower().contains("google ai")) {
				mentions_aistudio = true;
			}
		}
		if (_is_asset_ext(ext)) {
			asset_files.push_back(rel);
		}

		// Collect important source snippets for the rebuild brief.
		const bool interesting_source =
				(ext == "js" || ext == "jsx" || ext == "ts" || ext == "tsx" || ext == "gd" || ext == "py" || name == "main.js" || name == "app.tsx" || name == "game.js" || name == "main.gd") &&
				!rel.contains("node_modules") && !rel.begins_with(".");
		if (interesting_source && source_samples.size() < 12 && (int)f.get("size", 0) < 200000) {
			Dictionary sample;
			sample["path"] = rel;
			sample["text"] = _read_text_capped(path, 4500);
			source_samples.push_back(sample);
			if (main_hint.is_empty() && (name.contains("main") || name.contains("game") || name.contains("app"))) {
				main_hint = rel;
			}
		}
	}

	String kind = "unknown";
	String rebuild_strategy = "analyze_and_scaffold";
	if (has_project_godot) {
		kind = "godot";
		rebuild_strategy = "open_and_adapt";
	} else if (has_package_json || has_index_html || has_react || has_vite || has_three || has_phaser || has_canvas) {
		kind = mentions_aistudio ? "google_ai_studio_web" : "web_game";
		rebuild_strategy = "rebuild_native_godot";
	}

	String genre_guess = "action_mobile";
	const String blob = (readme_text + "\n" + package_json_text).to_lower();
	if (blob.contains("rpg") || blob.contains("inventory") || blob.contains("quest")) {
		genre_guess = "rpg_adventure";
	} else if (blob.contains("race") || blob.contains("racing") || blob.contains("car") || blob.contains("drive")) {
		genre_guess = "racing";
	} else if (blob.contains("platform") || blob.contains("jump") || blob.contains("runner")) {
		genre_guess = "action_mobile";
	}

	out["ok"] = true;
	out["root"] = p_dir;
	out["kind"] = kind;
	out["rebuild_strategy"] = rebuild_strategy;
	out["genre_guess"] = genre_guess;
	out["file_count"] = files.size();
	out["has_project_godot"] = has_project_godot;
	out["has_package_json"] = has_package_json;
	out["has_index_html"] = has_index_html;
	Dictionary signals;
	signals["react"] = has_react;
	signals["vite"] = has_vite;
	signals["three"] = has_three;
	signals["phaser"] = has_phaser;
	signals["canvas"] = has_canvas;
	signals["ai_studio"] = mentions_aistudio;
	out["signals"] = signals;
	out["main_hint"] = main_hint;
	out["readme"] = readme_text;
	out["package_json"] = package_json_text;
	out["source_samples"] = source_samples;
	out["asset_rels"] = asset_files;
	out["asset_count"] = asset_files.size();
	return out;
}

Dictionary AIGameGitHubImport::copy_usable_assets(const String &p_source_dir, const String &p_dest_dir) {
	Dictionary out;
	String dest = p_dest_dir;
	if (dest.is_empty()) {
		dest = String(IMPORT_ASSETS_DIR);
	}
	Error err = DirAccess::make_dir_recursive_absolute(dest);
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		out["ok"] = false;
		out["error"] = "mkdir_failed";
		return out;
	}

	Array files;
	int count = 0;
	_collect_files(p_source_dir, files, count, 2000);
	Array copied;
	int bytes = 0;
	const int max_bytes = 40 * 1024 * 1024; // keep imports bounded
	for (int i = 0; i < files.size(); i++) {
		Dictionary f = files[i];
		const String ext = f.get("ext", String());
		if (!_is_asset_ext(ext)) {
			continue;
		}
		const int sz = (int)f.get("size", 0);
		if (sz <= 0 || sz > 8 * 1024 * 1024) {
			continue;
		}
		if (bytes + sz > max_bytes) {
			break;
		}
		const String src = f.get("path", String());
		const String rel = _rel_to(p_source_dir, src).replace("\\", "/").replace("..", "_");
		const String dst = dest.path_join(rel.get_file()); // flatten names to avoid deep trees colliding badly
		String unique = dst;
		int n = 1;
		while (FileAccess::exists(unique)) {
			unique = dest.path_join(vformat("%s_%d.%s", dst.get_basename().get_file(), n, ext));
			n++;
		}
		DirAccess::make_dir_recursive_absolute(unique.get_base_dir());
		err = DirAccess::copy_absolute(src, unique);
		if (err == OK) {
			Dictionary c;
			c["from"] = rel;
			c["to"] = unique;
			copied.push_back(c);
			bytes += sz;
		}
	}
	out["ok"] = true;
	out["dest"] = dest;
	out["copied"] = copied;
	out["count"] = copied.size();
	out["bytes"] = bytes;
	return out;
}

Dictionary AIGameGitHubImport::import_github_project(const String &p_url, const String &p_branch) {
	Dictionary fetched = fetch_github_repo(p_url, p_branch);
	if (!(bool)fetched.get("ok", false)) {
		return fetched;
	}
	const String local_dir = fetched.get("local_dir", String());
	Dictionary analysis = analyze_project_dir(local_dir);
	if (!(bool)analysis.get("ok", false)) {
		fetched["ok"] = false;
		fetched["error"] = "analyze_failed";
		fetched["analyze"] = analysis;
		return fetched;
	}
	Dictionary assets = copy_usable_assets(local_dir, String(IMPORT_ASSETS_DIR).path_join(String(fetched.get("repo", "repo"))));

	Dictionary out = fetched;
	out["ok"] = true;
	out["analysis"] = analysis;
	out["assets"] = assets;
	out["rebuild_prompt"] = build_native_rebuild_prompt(out);
	out["note"] = analysis.get("kind", String()) == String("godot")
			? "Source is already Godot — adapt/improve in-place with Godot patterns."
			: "Source looks like a web/AI Studio game — rebuild as native Godot (scenes + GDScript), do not embed a WebView.";
	return out;
}

String AIGameGitHubImport::build_native_rebuild_prompt(const Dictionary &p_import_result) {
	Dictionary analysis = p_import_result.get("analysis", Dictionary());
	Dictionary assets = p_import_result.get("assets", Dictionary());
	const String kind = analysis.get("kind", "unknown");
	const String genre = analysis.get("genre_guess", "action_mobile");
	const String repo = p_import_result.get("repo", String());
	const String https = p_import_result.get("https", String());

	String prompt;
	prompt += "NATIVE GODOT REBUILD FROM GITHUB / GOOGLE AI STUDIO EXPORT\n";
	prompt += vformat("Repo: %s (%s)\n", repo, https);
	prompt += vformat("Detected kind: %s | strategy: %s | genre_guess: %s\n", kind, String(analysis.get("rebuild_strategy", "")), genre);
	prompt += "Goal: recreate this game as a NATIVE Godot 4 phone game (not HTML/WebView). Follow Godot patterns: nodes, scenes, typed GDScript 2.0, ClassDB lookups, SafeArea HUD, base_game_theme / reference theme.\n";
	prompt += "CRITICAL — avoid the classic failure mode (Play shows broken menus/buttons that look nothing like the original):\n";
	prompt += "- The HUD that the player sees MUST live in application/run/main_scene (usually res://scenes/main.tscn), NOT only in a side file.\n";
	prompt += "- apply_hud_from_layout_spec already merges into the Play scene — still verify with inspect_scene_tree after apply.\n";
	prompt += "- Copy EVERY visible menu label/button text from screenshots/source; measure rects; touch targets >=52px; NO Control position=.\n";
	prompt += "- After HUD work: run_quality_gate must pass AND Press-Play HUD must match (SafeArea + Content expand-fill + AccentButton).\n";
	prompt += "Workflow:\n";
	prompt += "1) get_engine_systems_map + suggest_nodes_for_gameplay / find_api_for_intent for the mechanics below\n";
	prompt += vformat("2) scaffold_mobile_game(\"%s\", title) as a playable base if kind is web/AI Studio\n", genre);
	prompt += "3) Port mechanics from the source samples into GDScript; reuse imported assets under res://ai_game_architect/imports/\n";
	prompt += "4) If UI screenshots exist among imports: ingest_hud_reference → extract_hud_skin_from_reference → measured layout → apply_hud_from_layout_spec → compare_hud_to_reference loop\n";
	prompt += "5) Else rebuild menus with apply_hud_template / studio chrome into main.tscn (same labels as the original game)\n";
	prompt += "6) run_quality_gate + run_autocorrect_cycle + configure_android_export\n";
	prompt += "Never claim the web JS/TS is running inside Godot — rewrite natively.\n\n";

	const String readme = analysis.get("readme", String());
	if (!readme.is_empty()) {
		prompt += "README excerpt:\n";
		prompt += readme.left(3500);
		prompt += "\n\n";
	}
	const String pkg = analysis.get("package_json", String());
	if (!pkg.is_empty()) {
		prompt += "package.json excerpt:\n";
		prompt += pkg.left(2500);
		prompt += "\n\n";
	}

	Array samples = analysis.get("source_samples", Array());
	prompt += vformat("Source samples (%d):\n", samples.size());
	for (int i = 0; i < samples.size() && i < 8; i++) {
		Dictionary s = samples[i];
		prompt += vformat("--- %s ---\n%s\n", String(s.get("path", "")), String(s.get("text", "")).left(3500));
	}

	Array copied = assets.get("copied", Array());
	Array ui_shots;
	if (!copied.is_empty()) {
		prompt += "\nImported assets (reuse these paths):\n";
		for (int i = 0; i < copied.size() && i < 40; i++) {
			Dictionary c = copied[i];
			const String to = c.get("to", String());
			prompt += vformat("- %s\n", to);
			const String ext = to.get_extension().to_lower();
			const String low = to.to_lower();
			if ((ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp") &&
					(low.contains("ui") || low.contains("hud") || low.contains("menu") || low.contains("screen") || low.contains("shot") || low.contains("mock"))) {
				ui_shots.push_back(to);
			}
		}
	}
	// Fallback: any reasonably large images as possible HUD references.
	if (ui_shots.is_empty() && !copied.is_empty()) {
		for (int i = 0; i < copied.size() && ui_shots.size() < 5; i++) {
			Dictionary c = copied[i];
			const String to = c.get("to", String());
			const String ext = to.get_extension().to_lower();
			if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "webp") {
				ui_shots.push_back(to);
			}
		}
	}
	if (!ui_shots.is_empty()) {
		prompt += "\nLikely UI/HUD reference images — CALL ingest_hud_reference on the best menu/gameplay screenshot FIRST:\n";
		for (int i = 0; i < ui_shots.size() && i < 8; i++) {
			prompt += vformat("- %s\n", String(ui_shots[i]));
		}
	}
	return prompt;
}

void AIGameGitHubImport::_bind_methods() {
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("parse_github_url", "url"), &AIGameGitHubImport::parse_github_url);
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("fetch_github_repo", "url", "branch"), &AIGameGitHubImport::fetch_github_repo, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("analyze_project_dir", "dir"), &AIGameGitHubImport::analyze_project_dir);
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("copy_usable_assets", "source_dir", "dest_dir"), &AIGameGitHubImport::copy_usable_assets, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("import_github_project", "url", "branch"), &AIGameGitHubImport::import_github_project, DEFVAL(String()));
	ClassDB::bind_static_method("AIGameGitHubImport", D_METHOD("build_native_rebuild_prompt", "import_result"), &AIGameGitHubImport::build_native_rebuild_prompt);
}
