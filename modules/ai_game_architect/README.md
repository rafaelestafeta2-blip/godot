# AI Game Architect (`modules/ai_game_architect`)

Modular editor module that adds an autonomous game-creation agent surface to Godot 4 without touching the Vulkan renderer core.

## Phase 1 (this PR)

- Design system factory → `res://ai_game_architect/design_system/base_game_theme.tres`
- Structured tool-calling layer (`AIGameArchitectTools`)
- HUD layout helpers + validation (`AIGameHUDBuilder`)
- Orchestrator scaffold with Gemini function-calling payload (`AIGameOrchestrator`)
- Touch-friendly editor dock (`AI Game Architect`)

## Tools (JSON / Gemini function calling)

| Tool | Purpose |
|------|---------|
| `inspect_project_files` | List scripts, scenes, 2D/3D assets, audio, themes |
| `inspect_scene_tree` | Hierarchy, types, properties, signals, scripts |
| `create_or_update_scene` | Build/update `.tscn` from a typed node tree |
| `write_gdscript` | Write + reload typed GDScript |
| `attach_script` | Attach script to a node in the edited scene |
| `read_runtime_errors` | Captured engine errors for self-correction |
| `capture_viewport_preview` | PNG of 2D/3D editor viewport |
| `ensure_design_system` | Install theme + HUD rules into the project |
| `validate_hud` | Reject absolute Control positions / missing theme |

## HUD rules (enforced)

1. No absolute `position = Vector2(...)` layout for Controls
2. Always apply `base_game_theme.tres` (dark glass, rounded, teal accent)
3. Structure: `CanvasLayer` → `MarginContainer` (safe area) → containers / anchors

## Build

Editor target only (`config.py` gates on `env.editor_build`):

```bash
scons platform=linuxbsd target=editor module_ai_game_architect_enabled=yes
```

## Phase 2 (next)

Live Gemini HTTP tool loop, richer scene diffs, and mobile editor UX polish.
