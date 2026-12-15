# Path to AAAA-quality native Godot games on Android

Goal: match the “wow” of Google AI Studio / Android Studio agents, but output **native Godot** playable on a phone — with correct engine APIs and studio-grade HUDs.

## Honest framing

AAAA is a **destination**. The agent is not fine-tuned on every engine C++ line; instead it **looks up the LIVE ClassDB + EditorHelp** of this build (full public surface) and ships gated scaffolds — AI Studio style: understand intent → call tools → apply in-engine.

| Capability | Status |
|---|---|
| Live ClassDB + EditorHelp docs | `search_engine_api`, `describe_engine_class`, `list_classes_inheriting`, `get_engine_systems_map`, `get_engine_api_stats`, `find_api_for_intent` |
| Gameplay node suggestions | `suggest_nodes_for_gameplay` |
| AAAA 3D open world | `scaffold_3d_world` (noise terrain + sun/env + player + director + menu music) |
| Apply user assets by intent | `apply_user_assets` (textures→terrain, music→menu, models→character) |
| Lighting / character | `improve_world_lighting`, `scaffold_character_system` |
| Playable scaffolds (2D mobile) | `scaffold_mobile_game` — action / rpg / racing with HUDChrome glass bars |
| Studio HUD tokens | `HUDChrome`, `GlassPanel`, `AccentButton`, `GhostButton`, pill bars, fade-in motion |
| HUD clone pipeline | Attach image → `extract_hud_skin_from_reference` → measured rects → `apply_hud_from_layout_spec` (**merges into Play main scene**) → `compare_hud_to_reference` |
| GitHub / AI Studio import | `import_github_project` fetches public repo, detects web/AI Studio vs Godot, copies assets, prompts HUD rebuild into **main.tscn** (not a side file) |
| Anti-bug quality gate | `run_quality_gate` + `validate_gdscript_source` + autocorrect |
| Android export preset | `configure_android_export` (Godot Project → Export → Android builds the APK) |
| Android editor APK on-device | Build with `docs/ANDROID_BUILD.md` |

## Agent contract

1. Unsure which API? `find_api_for_intent` → `describe_engine_class`. Prefer `get_engine_systems_map` / `get_engine_api_stats` for orientation.
2. 3D open world / terrain / lighting / character → `scaffold_3d_world` / `apply_user_assets` / `improve_world_lighting` / `scaffold_character_system`.
3. 2D mobile starter → `scaffold_mobile_game(genre, title)`; `run_quality_gate` → `AAAA_STUDIO_PASS`.
4. Iterate only with ClassDB-backed edits; then `run_autocorrect_cycle`.
5. Export the **game** with Godot’s built-in Android exporter — do not reinvent exporters.

## Genres

- `action_mobile` — platforms, enemies, coins, goal, joystick, pause/win
- `rpg_adventure` — 3-wave touch combat, HP/MP, Attack/Skill/Item/Flee
- `racing` — steer/brake/nitro, 3 laps, soft walls, finish overlay

## Next hills

1. Dogfood Android editor APK on device.
2. Level chunk presets + audio hooks.
3. Eval suite: request → playable in N tool turns.
4. Mid-range Android GPU budgets.
