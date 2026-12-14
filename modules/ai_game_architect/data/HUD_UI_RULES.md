# AI Game Architect — HUD / UI Rules (mandatory)

1. NEVER place Control nodes with absolute `position = Vector2(...)` for layout.
2. NEVER ship default Godot gray StyleBoxes; always apply `base_game_theme.tres`.
3. Root HUD must be: `CanvasLayer` → `MarginContainer` (safe-area) → layout containers.
4. Prefer `anchors_preset` / `set_anchors_and_offsets_preset`, `HBoxContainer`, `VBoxContainer`, `CenterContainer`.
5. Use design tokens from AIGameThemeFactory (glass panels, teal accent, rounded corners).
6. Touch targets must be >= 48px tall for mobile.
7. One job per HUD section; avoid overlapping floating badges on gameplay media.
