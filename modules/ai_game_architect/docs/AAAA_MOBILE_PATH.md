# Path to AAAA-quality native Godot games on Android

Goal: match the “wow” of Google AI Studio / Android Studio agents, but output **native Godot** playable on a phone — with correct engine APIs and studio-grade HUDs.

## Honest framing

AAAA is a **destination**. The agent cannot memorize every engine line, but it **looks up the live API** and ships gated scaffolds:

| Capability | Status |
|---|---|
| Live ClassDB + EditorHelp docs | `search_engine_api`, `describe_engine_class`, `list_classes_inheriting`, `get_engine_systems_map` |
| Gameplay node suggestions | `suggest_nodes_for_gameplay` |
| Playable scaffolds | `scaffold_mobile_game` — action / rpg / racing with HUDChrome glass bars |
| Studio HUD tokens | `HUDChrome`, `GlassPanel`, `AccentButton`, `GhostButton`, pill bars, fade-in motion |
| HUD clone pipeline | Attach image → `extract_hud_skin_from_reference` → measured rects → `apply_hud_from_layout_spec` → `compare_hud_to_reference` (diff loop + multimodal refine) |
| GitHub / AI Studio import | `import_github_project` fetches public repo, detects web/AI Studio vs Godot, copies assets, rebuilds native Godot |
| Anti-bug quality gate | `run_quality_gate` + `validate_gdscript_source` + autocorrect |
| Android export preset | `configure_android_export` (Godot Project → Export → Android builds the APK) |
| Android editor APK on-device | Build with `docs/ANDROID_BUILD.md` |

## Agent contract

1. `get_engine_systems_map` + `suggest_nodes_for_gameplay` before inventing nodes.
2. `scaffold_mobile_game(genre, title)` for a complete starter.
3. `run_quality_gate` must return `AAAA_STUDIO_PASS` (HUDChrome + AccentButton + no absolute HUD positions).
4. Iterate only with `describe_engine_class`-backed edits; then `run_autocorrect_cycle`.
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
