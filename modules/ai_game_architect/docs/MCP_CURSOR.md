# Connect Cursor ↔ live Godot (MCP)

The in-editor agent still talks to **Gemini** over HTTP.  
Separately, this MCP bridge lets **Cursor** (this cloud/desktop agent) call the same Godot tools on the **open project**.

```
Cursor  --stdio MCP-->  mcp_godot_bridge.py  --HTTP-->  Godot editor :8765
                                              (AIGameMCPServer)
                                              → AIGameArchitectTools
```

## 1. Godot editor

1. Build/run an editor with `module_ai_game_architect_enabled=yes`.
2. Open your game project.
3. Open the **AI Game Architect** dock.
4. Enable **MCP for Cursor**, note the **port** (default `8765`) and **token**.
5. Click **Start MCP** (or save settings with MCP enabled — it auto-starts).

Check: `curl -s http://127.0.0.1:8765/health`

## 2. Cursor MCP config

Add to your Cursor MCP settings (`mcp.json`):

```json
{
  "mcpServers": {
    "godot-ai-game-architect": {
      "command": "python3",
      "args": [
        "/ABS/PATH/TO/godot/modules/ai_game_architect/scripts/mcp_godot_bridge.py"
      ],
      "env": {
        "AGA_MCP_URL": "http://127.0.0.1:8765/mcp",
        "AGA_MCP_TOKEN": "PASTE_TOKEN_FROM_PANEL"
      }
    }
  }
}
```

Restart MCP / Cursor so the server appears. You should see tools like `scaffold_3d_world`, `apply_hud_from_layout_spec`, `find_api_for_intent`, `write_gdscript`, …

## 3. What this unlocks

Cursor can inspect the scene tree, write GDScript, scaffold 3D worlds, merge HUD into the Play main scene, look up ClassDB — **on the live editor**, not only by editing files in git.

## 4. Limits (honest)

| Setup | Works? |
|---|---|
| Cursor Desktop + Godot on the **same machine** | Yes (localhost) |
| Cursor Cloud agent + Godot on your **phone/PC** | Only if Godot’s MCP port is reachable (tunnel/VPN). Cloud cannot magically see localhost on your phone. |
| Gemini dock agent inside Godot | Unchanged — still Gemini API, not MCP |

## 5. Security

- Binds to **127.0.0.1 only**.
- Requires **Bearer token** (panel-generated).
- Do not expose the port to the public internet.
