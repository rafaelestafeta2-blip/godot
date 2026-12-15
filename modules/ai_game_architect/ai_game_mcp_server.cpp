/**************************************************************************/
/*  ai_game_mcp_server.cpp                                                */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/

#ifdef TOOLS_ENABLED

#include "ai_game_mcp_server.h"

#include "ai_game_architect_tools.h"

#include "core/io/json.h"
#include "core/object/class_db.h"
#include "core/os/os.h"
#include "core/os/time.h"
#include "core/string/print_string.h"

AIGameMCPServer::AIGameMCPServer() {
	set_process(false);
}

void AIGameMCPServer::set_tools(const Ref<AIGameArchitectTools> &p_tools) {
	tools = p_tools;
}

Error AIGameMCPServer::start(int p_port, const String &p_token) {
	stop();
	listen_port = CLAMP(p_port, 1024, 65535);
	auth_token = p_token;
	if (auth_token.is_empty()) {
		auth_token = String::num_uint64(OS::get_singleton()->get_unix_time()) + "-" + String::num_uint64(OS::get_singleton()->get_ticks_usec() & 0xffffff);
	}
	server.instantiate();
	Error err = server->listen(listen_port, IPAddress("127.0.0.1"));
	if (err != OK) {
		server.unref();
		listening = false;
		set_process(false);
		return err;
	}
	listening = true;
	set_process(true);
	return OK;
}

void AIGameMCPServer::stop() {
	peers.clear();
	if (server.is_valid()) {
		server->stop();
		server.unref();
	}
	listening = false;
	set_process(false);
}

Dictionary AIGameMCPServer::get_status() const {
	Dictionary d;
	d["ok"] = listening;
	d["listening"] = listening;
	d["port"] = listen_port;
	d["bind"] = "127.0.0.1";
	d["peers"] = peers.size();
	d["requests"] = request_count;
	d["has_tools"] = tools.is_valid();
	d["token_set"] = !auth_token.is_empty();
	d["health_url"] = vformat("http://127.0.0.1:%d/health", listen_port);
	d["mcp_url"] = vformat("http://127.0.0.1:%d/mcp", listen_port);
	d["note"] = "Cursor connects via modules/ai_game_architect/scripts/mcp_godot_bridge.py (stdio MCP → this HTTP).";
	return d;
}

void AIGameMCPServer::_notification(int p_what) {
	if (p_what == NOTIFICATION_PROCESS && listening) {
		_accept_connections();
		_poll_peers();
	} else if (p_what == NOTIFICATION_EXIT_TREE) {
		stop();
	}
}

void AIGameMCPServer::_accept_connections() {
	if (server.is_null() || !server->is_listening()) {
		return;
	}
	while (server->is_connection_available()) {
		Ref<StreamPeerTCP> tcp = server->take_connection();
		if (tcp.is_null()) {
			break;
		}
		tcp->set_no_delay(true);
		Peer peer;
		peer.tcp = tcp;
		peers.push_back(peer);
		if (peers.size() > 16) {
			peers.remove_at(0);
		}
	}
}

PackedByteArray AIGameMCPServer::_http_response(int p_code, const String &p_body, const String &p_content_type) const {
	const CharString body_utf8 = p_body.utf8();
	String header;
	header += vformat("HTTP/1.1 %d %s\r\n", p_code, p_code == 200 ? "OK" : (p_code == 401 ? "Unauthorized" : "Bad Request"));
	header += "Connection: close\r\n";
	header += "Access-Control-Allow-Origin: *\r\n";
	header += "Access-Control-Allow-Headers: Content-Type, Authorization, X-AGA-Token\r\n";
	header += vformat("Content-Type: %s; charset=utf-8\r\n", p_content_type);
	header += vformat("Content-Length: %d\r\n\r\n", body_utf8.length());
	PackedByteArray out = header.to_utf8_buffer();
	out.append_array(p_body.to_utf8_buffer());
	return out;
}

bool AIGameMCPServer::_authorized(const Dictionary &p_headers) const {
	if (auth_token.is_empty()) {
		return true;
	}
	const String auth = String(p_headers.get("authorization", String()));
	if (auth.to_lower().begins_with("bearer ") && auth.substr(7).strip_edges() == auth_token) {
		return true;
	}
	const String x = String(p_headers.get("x-aga-token", String()));
	if (x == auth_token) {
		return true;
	}
	// Query token handled by caller via URL parse into headers["x-aga-token"].
	return false;
}

Dictionary AIGameMCPServer::_tools_list_mcp() const {
	Dictionary out;
	Array tools_arr;
	if (tools.is_null()) {
		out["tools"] = tools_arr;
		return out;
	}
	Dictionary schemas = tools->get_tool_schemas();
	Array names = schemas.keys();
	names.sort();
	for (int i = 0; i < names.size(); i++) {
		Dictionary s = schemas[names[i]];
		Dictionary t;
		t["name"] = s.get("name", names[i]);
		t["description"] = s.get("description", String());
		Dictionary params = s.get("parameters", Dictionary());
		if (params.is_empty()) {
			params["type"] = "object";
			params["properties"] = Dictionary();
		}
		t["inputSchema"] = params;
		tools_arr.push_back(t);
	}
	// Meta tools for Cursor agents.
	{
		Dictionary t;
		t["name"] = "aga_mcp_status";
		t["description"] = "Status of the live Godot AI Game Architect MCP bridge (port, peers, tools).";
		Dictionary schema;
		schema["type"] = "object";
		schema["properties"] = Dictionary();
		t["inputSchema"] = schema;
		tools_arr.push_back(t);
	}
	out["tools"] = tools_arr;
	return out;
}

Dictionary AIGameMCPServer::_tools_call_mcp(const String &p_name, const Dictionary &p_args) const {
	Dictionary result;
	Array content;
	Dictionary text_part;
	text_part["type"] = "text";
	if (p_name == "aga_mcp_status") {
		text_part["text"] = JSON::stringify(get_status());
		content.push_back(text_part);
		result["content"] = content;
		result["isError"] = false;
		return result;
	}
	if (tools.is_null()) {
		text_part["text"] = "{\"ok\":false,\"error\":\"tools_not_bound\"}";
		content.push_back(text_part);
		result["content"] = content;
		result["isError"] = true;
		return result;
	}
	Dictionary call = tools->call_tool(p_name, p_args);
	text_part["text"] = JSON::stringify(call);
	content.push_back(text_part);
	result["content"] = content;
	result["isError"] = !(bool)call.get("ok", true) && call.has("error");
	result["structuredContent"] = call;
	return result;
}

Dictionary AIGameMCPServer::_handle_json_rpc(const Dictionary &p_req) const {
	Dictionary resp;
	resp["jsonrpc"] = "2.0";
	if (p_req.has("id")) {
		resp["id"] = p_req["id"];
	}
	const String method = p_req.get("method", String());
	if (method.is_empty()) {
		Dictionary err;
		err["code"] = -32600;
		err["message"] = "Invalid Request";
		resp["error"] = err;
		return resp;
	}
	// Notifications (no id) — acknowledge with empty for HTTP bridge.
	if (!p_req.has("id") && method.begins_with("notifications/")) {
		resp["result"] = Dictionary();
		return resp;
	}
	if (method == "initialize") {
		Dictionary result;
		result["protocolVersion"] = "2025-06-18";
		Dictionary caps;
		Dictionary tools_cap;
		tools_cap["listChanged"] = false;
		caps["tools"] = tools_cap;
		result["capabilities"] = caps;
		Dictionary info;
		info["name"] = "ai-game-architect-godot";
		info["version"] = "0.1.0";
		result["serverInfo"] = info;
		result["instructions"] = "Live Godot 4 editor tools via AI Game Architect. Prefer mutating tools (scaffold_3d_world, apply_hud_from_layout_spec, write_gdscript) and ClassDB lookup (find_api_for_intent, describe_engine_class).";
		resp["result"] = result;
		return resp;
	}
	if (method == "ping") {
		resp["result"] = Dictionary();
		return resp;
	}
	if (method == "tools/list") {
		resp["result"] = _tools_list_mcp();
		return resp;
	}
	if (method == "tools/call") {
		Dictionary params = p_req.get("params", Dictionary());
		const String name = params.get("name", String());
		Dictionary args = params.get("arguments", Dictionary());
		resp["result"] = _tools_call_mcp(name, args);
		return resp;
	}
	Dictionary err;
	err["code"] = -32601;
	err["message"] = "Method not found: " + method;
	resp["error"] = err;
	return resp;
}

bool AIGameMCPServer::_try_handle_http(Peer &p_peer) {
	const int header_end = p_peer.request_buf.find("\r\n\r\n");
	if (header_end < 0) {
		return false;
	}
	const String head = p_peer.request_buf.substr(0, header_end);
	PackedStringArray lines = head.split("\r\n");
	if (lines.is_empty()) {
		return false;
	}
	PackedStringArray req_line = lines[0].split(" ");
	if (req_line.size() < 2) {
		return false;
	}
	const String method = req_line[0].to_upper();
	String path = req_line[1];
	String query;
	const int qpos = path.find("?");
	if (qpos >= 0) {
		query = path.substr(qpos + 1);
		path = path.substr(0, qpos);
	}

	Dictionary headers;
	int content_length = 0;
	for (int i = 1; i < lines.size(); i++) {
		const int colon = lines[i].find(":");
		if (colon < 0) {
			continue;
		}
		const String key = lines[i].substr(0, colon).strip_edges().to_lower();
		const String val = lines[i].substr(colon + 1).strip_edges();
		headers[key] = val;
		if (key == "content-length") {
			content_length = val.to_int();
		}
	}
	// token= from query
	if (!query.is_empty()) {
		PackedStringArray parts = query.split("&");
		for (int i = 0; i < parts.size(); i++) {
			PackedStringArray kv = parts[i].split("=");
			if (kv.size() >= 2 && (kv[0] == "token" || kv[0] == "aga_token")) {
				headers["x-aga-token"] = kv[1].uri_decode();
			}
		}
	}

	const int body_start = header_end + 4;
	if (content_length > 0 && p_peer.request_buf.length() < body_start + content_length) {
		return false; // wait for body
	}
	const String body = content_length > 0 ? p_peer.request_buf.substr(body_start, content_length) : String();

	PackedByteArray response;
	if (method == "OPTIONS") {
		response = _http_response(200, String());
	} else if (path == "/health" || path == "/") {
		Dictionary st = get_status();
		st["service"] = "ai-game-architect-mcp";
		response = _http_response(200, JSON::stringify(st));
	} else if (!_authorized(headers) && path != "/health") {
		Dictionary err;
		err["ok"] = false;
		err["error"] = "unauthorized";
		err["hint"] = "Pass Authorization: Bearer <token> or ?token=";
		response = _http_response(401, JSON::stringify(err));
	} else if (path == "/mcp/tools" && method == "GET") {
		response = _http_response(200, JSON::stringify(_tools_list_mcp()));
	} else if ((path == "/mcp" || path == "/mcp/rpc") && method == "POST") {
		Variant parsed = JSON::parse_string(body);
		if (parsed.get_type() != Variant::DICTIONARY) {
			Dictionary err;
			err["jsonrpc"] = "2.0";
			Dictionary e;
			e["code"] = -32700;
			e["message"] = "Parse error";
			err["error"] = e;
			err["id"] = Variant();
			response = _http_response(400, JSON::stringify(err));
		} else {
			Dictionary rpc_resp = _handle_json_rpc(parsed);
			request_count++;
			response = _http_response(200, JSON::stringify(rpc_resp));
		}
	} else if (path == "/mcp/call" && method == "POST") {
		Variant parsed = JSON::parse_string(body);
		Dictionary req = parsed.get_type() == Variant::DICTIONARY ? Dictionary(parsed) : Dictionary();
		const String name = req.get("name", String());
		Dictionary args = req.get("arguments", Dictionary());
		Dictionary call_result = _tools_call_mcp(name, args);
		request_count++;
		response = _http_response(200, JSON::stringify(call_result));
	} else {
		Dictionary err;
		err["ok"] = false;
		err["error"] = "not_found";
		Array paths;
		paths.push_back("/health");
		paths.push_back("/mcp");
		paths.push_back("/mcp/tools");
		paths.push_back("/mcp/call");
		err["paths"] = paths;
		response = _http_response(404, JSON::stringify(err));
	}

	if (p_peer.tcp.is_valid()) {
		p_peer.tcp->put_data(response.ptr(), response.size());
		p_peer.tcp->disconnect_from_host();
	}
	p_peer.closed = true;
	return true;
}

void AIGameMCPServer::_poll_peers() {
	for (int i = peers.size() - 1; i >= 0; i--) {
		Peer &peer = peers.write[i];
		if (peer.tcp.is_null()) {
			peers.remove_at(i);
			continue;
		}
		peer.tcp->poll();
		const StreamPeerTCP::Status st = peer.tcp->get_status();
		if (st == StreamPeerTCP::STATUS_NONE || st == StreamPeerTCP::STATUS_ERROR) {
			peers.remove_at(i);
			continue;
		}
		if (st != StreamPeerTCP::STATUS_CONNECTED) {
			continue;
		}
		const int avail = peer.tcp->get_available_bytes();
		if (avail > 0) {
			PackedByteArray chunk;
			chunk.resize(avail);
			Error err = peer.tcp->get_data(chunk.ptrw(), avail);
			if (err == OK) {
				peer.request_buf += String::utf8((const char *)chunk.ptr(), chunk.size());
				if (peer.request_buf.length() > 8 * 1024 * 1024) {
					peers.remove_at(i);
					continue;
				}
			}
		}
		if (!peer.request_buf.is_empty()) {
			_try_handle_http(peer);
			if (peer.closed) {
				peers.remove_at(i);
			}
		}
	}
}

void AIGameMCPServer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_tools", "tools"), &AIGameMCPServer::set_tools);
	ClassDB::bind_method(D_METHOD("get_tools"), &AIGameMCPServer::get_tools);
	ClassDB::bind_method(D_METHOD("start", "port", "token"), &AIGameMCPServer::start, DEFVAL(DEFAULT_PORT), DEFVAL(String()));
	ClassDB::bind_method(D_METHOD("stop"), &AIGameMCPServer::stop);
	ClassDB::bind_method(D_METHOD("is_listening"), &AIGameMCPServer::is_listening);
	ClassDB::bind_method(D_METHOD("get_port"), &AIGameMCPServer::get_port);
	ClassDB::bind_method(D_METHOD("get_auth_token"), &AIGameMCPServer::get_auth_token);
	ClassDB::bind_method(D_METHOD("get_status"), &AIGameMCPServer::get_status);
}

#endif // TOOLS_ENABLED
