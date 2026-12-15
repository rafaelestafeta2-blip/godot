/**************************************************************************/
/*  ai_game_engine_knowledge.h                                            */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

// Live access to the whole engine surface the agent can use:
// ClassDB (ground truth) + EditorHelp DocTools (official class docs).
class AIGameEngineKnowledge : public RefCounted {
	GDCLASS(AIGameEngineKnowledge, RefCounted);

protected:
	static void _bind_methods();

public:
	static Dictionary get_engine_systems_map();
	static Dictionary get_engine_api_stats();
	static Dictionary find_api_for_intent(const String &p_intent, int p_limit = 20);
	static Dictionary search_engine_api(const String &p_query, int p_limit = 25);
	static Dictionary describe_engine_class(const String &p_class_name, bool p_include_methods = true, bool p_include_properties = true, bool p_include_signals = true, int p_max_items = 80);
	static Dictionary list_classes_inheriting(const String &p_base_class, int p_limit = 80);
	static Dictionary suggest_nodes_for_gameplay(const String &p_need, int p_limit = 20);
};
