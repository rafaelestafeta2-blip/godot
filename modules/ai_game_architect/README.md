# AI Game Architect (`modules/ai_game_architect`)

Modular editor module that adds an autonomous game-creation agent surface to Godot 4 without touching the Vulkan renderer core.

## Phases

1. **Design system + tools** — theme, SceneTree tools, HUD rules
2. **Gemini loop + chat UI** — function calling, phased plan, touch dock
3. **Autocorrect + HUD templates + asset library** — validation gate, genre HUDs, reusable assets

## Phase 3 highlights

- `run_autocorrect_cycle` after mutations and before task completion
- Detects/fixes absolute Control positions, missing themes, weak safe-area, broken scripts/NodePaths, overlap hints
- HUD templates: `action_mobile`, `rpg_adventure`, `racing` via `apply_hud_template`
- Asset catalog at `res://ai_game_architect/asset_library/catalog.json`

## Tools

| Tool | Purpose |
|------|---------|
| `inspect_project_files` | Scripts/scenes/assets (+ materials/textures/models) |
| `refresh_asset_library` / `list_reusable_assets` / `suggest_assets_for_task` | Reuse existing project content |
| `apply_hud_template` | Premium genre HUD with design system |
| `run_autocorrect_cycle` | Errors + scene/HUD inspect + preview + safe fixes |

## How to test the autocorrect cycle

1. Build editor with the module enabled and open any project.
2. Open dock **AI Game Architect**, save a Gemini API key.
3. Manual smoke (no Gemini required for local tools):
   - In the Script Editor / debugger console, or via a tiny EditorScript / GDScript tool call if exposed, invoke:
     - `AIGameArchitectTools.new().apply_hud_template("action_mobile")`
     - then `AIGameArchitectTools.new().run_autocorrect_cycle(2)`
   - Or from the chat agent: ask *“Cria um HUD mobile de ação e valida”*.
4. Expected autocorrect behavior:
   - Captures runtime errors (`read_runtime_errors`)
   - Inspects edited scene tree + HUD rules
   - Captures viewport PNG under `res://ai_game_architect/previews/`
   - Auto-fixes safe issues (theme, absolute positions, SafeArea injection/margins)
   - Returns `clean=true` when no remaining severity=error issues
5. Completion gate: if the model tries to finish while `clean=false`, the orchestrator injects a validation retry (up to 3) with the issue JSON so tools keep fixing.

### Minimal offline checklist

```text
1. Install theme → ensure_design_system
2. apply_hud_template("racing")
3. Intentionally set a Control position in the editor to Vector2(400, 300)
4. run_autocorrect_cycle → should report absolute_position and clear it
5. refresh_asset_library → catalog.json created; list_reusable_assets("textures")
```

## Build

```bash
scons platform=linuxbsd target=editor module_ai_game_architect_enabled=yes accesskit=no
```
