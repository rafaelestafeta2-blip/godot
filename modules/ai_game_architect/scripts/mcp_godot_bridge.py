#!/usr/bin/env python3
"""
stdio MCP bridge → live Godot AI Game Architect HTTP MCP server.

Cursor launches this process. It speaks MCP JSON-RPC on stdin/stdout and
forwards tools/list + tools/call to the editor listening on 127.0.0.1:PORT.

Env:
  AGA_MCP_URL      default http://127.0.0.1:8765/mcp
  AGA_MCP_TOKEN    bearer / ?token= (must match editor panel token)
  AGA_MCP_TIMEOUT  seconds (default 120)

Cursor mcp.json example:

  {
    "mcpServers": {
      "godot-ai-game-architect": {
        "command": "python3",
        "args": ["/ABS/PATH/to/godot/modules/ai_game_architect/scripts/mcp_godot_bridge.py"],
        "env": {
          "AGA_MCP_URL": "http://127.0.0.1:8765/mcp",
          "AGA_MCP_TOKEN": "<token from Godot panel>"
        }
      }
    }
  }
"""

from __future__ import annotations

import json
import logging
import os
import sys
import urllib.error
import urllib.request

PROTOCOL_VERSION = "2025-06-18"
URL = os.environ.get("AGA_MCP_URL", "http://127.0.0.1:8765/mcp").rstrip("/")
TOKEN = os.environ.get("AGA_MCP_TOKEN", "")
TIMEOUT = float(os.environ.get("AGA_MCP_TIMEOUT", "120"))

logging.basicConfig(
    stream=sys.stderr,
    level=logging.INFO,
    format="aga-mcp-bridge: %(levelname)s %(message)s",
)


def send(msg: dict) -> None:
    sys.stdout.write(json.dumps(msg, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def godot_rpc(method: str, params: dict | None = None, req_id=1) -> dict:
    payload = {"jsonrpc": "2.0", "id": req_id, "method": method, "params": params or {}}
    data = json.dumps(payload).encode("utf-8")
    headers = {"Content-Type": "application/json", "Accept": "application/json"}
    if TOKEN:
        headers["Authorization"] = f"Bearer {TOKEN}"
        headers["X-AGA-Token"] = TOKEN
    url = URL if URL.endswith("/mcp") or URL.endswith("/rpc") else URL + "/mcp"
    req = urllib.request.Request(url, data=data, headers=headers, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=TIMEOUT) as resp:
            body = resp.read().decode("utf-8")
            return json.loads(body)
    except urllib.error.HTTPError as e:
        err_body = e.read().decode("utf-8", errors="replace")
        logging.error("Godot HTTP %s: %s", e.code, err_body[:500])
        return {
            "jsonrpc": "2.0",
            "id": req_id,
            "error": {"code": -32000, "message": f"Godot HTTP {e.code}: {err_body[:300]}"},
        }
    except Exception as e:  # noqa: BLE001
        logging.error("Godot unreachable at %s: %s", url, e)
        return {
            "jsonrpc": "2.0",
            "id": req_id,
            "error": {
                "code": -32000,
                "message": f"Godot MCP not reachable at {url}. Open the Godot editor, enable MCP in AI Game Architect panel. ({e})",
            },
        }


def handle(msg: dict) -> dict | None:
    method = msg.get("method")
    mid = msg.get("id")
    params = msg.get("params") or {}

    # Notifications → no response
    if mid is None:
        return None

    if method == "initialize":
        return {
            "jsonrpc": "2.0",
            "id": mid,
            "result": {
                "protocolVersion": PROTOCOL_VERSION,
                "capabilities": {"tools": {"listChanged": False}},
                "serverInfo": {"name": "godot-ai-game-architect", "version": "0.1.0"},
                "instructions": (
                    "Bridge to a LIVE Godot 4 editor. Godot must be running with AI Game Architect MCP enabled. "
                    "Use find_api_for_intent / describe_engine_class before inventing APIs. "
                    "HUD/menus must land in the Play main scene via apply_hud_from_layout_spec."
                ),
            },
        }

    if method == "ping":
        return {"jsonrpc": "2.0", "id": mid, "result": {}}

    if method in ("tools/list", "tools/call"):
        remote = godot_rpc(method, params if method == "tools/call" else {}, req_id=mid)
        # Re-stamp id for the Cursor client
        if isinstance(remote, dict):
            remote["id"] = mid
            if "jsonrpc" not in remote:
                remote["jsonrpc"] = "2.0"
            return remote
        return {
            "jsonrpc": "2.0",
            "id": mid,
            "error": {"code": -32603, "message": "Invalid Godot response"},
        }

    return {
        "jsonrpc": "2.0",
        "id": mid,
        "error": {"code": -32601, "message": f"Method not found: {method}"},
    }


def main() -> None:
    logging.info("stdio MCP bridge → %s (token=%s)", URL, "yes" if TOKEN else "no")
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            msg = json.loads(line)
        except json.JSONDecodeError as e:
            logging.error("bad json: %s", e)
            continue
        reply = handle(msg)
        if reply is not None:
            send(reply)


if __name__ == "__main__":
    main()
