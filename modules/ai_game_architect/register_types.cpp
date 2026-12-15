/**************************************************************************/
/*  register_types.cpp                                                    */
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

#include "register_types.h"

#include "ai_game_architect_tools.h"
#include "ai_game_asset_library.h"
#include "ai_game_autocorrector.h"
#include "ai_game_engine_knowledge.h"
#include "ai_game_game_scaffolder.h"
#include "ai_game_gemini_client.h"
#include "ai_game_github_import.h"
#include "ai_game_hud_builder.h"
#include "ai_game_hud_clone.h"
#include "ai_game_orchestrator.h"
#include "ai_game_theme_factory.h"
#include "ai_game_world3d.h"

#include "core/object/class_db.h"

#ifdef TOOLS_ENABLED
#include "ai_game_mcp_server.h"

#include "editor/ai_game_architect_plugin.h"
#include "editor/plugins/editor_plugin.h"
#endif

void initialize_ai_game_architect_module(ModuleInitializationLevel p_level) {
	// Register as internal (not exposed to GDScript ClassDB listing). These helpers are
	// editor/MCP-facing C++ APIs; exposing them lets the regression FunctionExecutor fuzz
	// EditorInterface paths without an EditorNode and crash under UBSAN/ASAN.
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		GDREGISTER_INTERNAL_CLASS(AIGameThemeFactory);
		GDREGISTER_INTERNAL_CLASS(AIGameHUDBuilder);
		GDREGISTER_INTERNAL_CLASS(AIGameHUDClone);
		GDREGISTER_INTERNAL_CLASS(AIGameGitHubImport);
		GDREGISTER_INTERNAL_CLASS(AIGameGameScaffolder);
		GDREGISTER_INTERNAL_CLASS(AIGameEngineKnowledge);
		GDREGISTER_INTERNAL_CLASS(AIGameWorld3D);
		GDREGISTER_INTERNAL_CLASS(AIGameAssetLibrary);
		GDREGISTER_INTERNAL_CLASS(AIGameAutocorrector);
		GDREGISTER_INTERNAL_CLASS(AIGameArchitectTools);
		GDREGISTER_INTERNAL_CLASS(AIGameOrchestrator);
		GDREGISTER_INTERNAL_CLASS(AIGameGeminiClient);
	}
#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		GDREGISTER_INTERNAL_CLASS(AIGameMCPServer);
		EditorPlugins::add_by_type<AIGameArchitectPlugin>();
	}
#endif
}

void uninitialize_ai_game_architect_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
		AIGameArchitectTools::finalize_error_capture();
	}
}
