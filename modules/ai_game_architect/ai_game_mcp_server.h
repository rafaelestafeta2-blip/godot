/**************************************************************************/
/*  ai_game_mcp_server.h                                                  */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#pragma once

#ifdef TOOLS_ENABLED

#include "core/io/stream_peer_tcp.h"
#include "core/io/tcp_server.h"
#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"
#include "scene/main/node.h"

class AIGameArchitectTools;

// Localhost HTTP JSON bridge so Cursor (MCP stdio bridge) can drive live Godot tools.
class AIGameMCPServer : public Node {
	GDCLASS(AIGameMCPServer, Node);

	struct Peer {
		Ref<StreamPeerTCP> tcp;
		String request_buf;
		bool closed = false;
	};

	Ref<TCPServer> server;
	Ref<AIGameArchitectTools> tools;
	Vector<Peer> peers;
	bool listening = false;
	int listen_port = 8765;
	String auth_token;
	uint64_t request_count = 0;

	void _poll_peers();
	void _accept_connections();
	bool _try_handle_http(Peer &p_peer);
	Dictionary _handle_json_rpc(const Dictionary &p_req) const;
	Dictionary _tools_list_mcp() const;
	Dictionary _tools_call_mcp(const String &p_name, const Dictionary &p_args) const;
	PackedByteArray _http_response(int p_code, const String &p_body, const String &p_content_type = "application/json") const;
	bool _authorized(const Dictionary &p_headers) const;

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	static constexpr int DEFAULT_PORT = 8765;

	void set_tools(const Ref<AIGameArchitectTools> &p_tools);
	Ref<AIGameArchitectTools> get_tools() const { return tools; }

	Error start(int p_port = DEFAULT_PORT, const String &p_token = String());
	void stop();
	bool is_listening() const { return listening; }
	int get_port() const { return listen_port; }
	String get_auth_token() const { return auth_token; }
	Dictionary get_status() const;

	AIGameMCPServer();
};

#endif // TOOLS_ENABLED
