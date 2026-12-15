# AI Game Architect — Studio-grade HUD Rules (mandatory)

Match Google AI Studio polish: glass chrome, clear hierarchy, breathing space, strong contrast.

1. NEVER place Control nodes with absolute `position = Vector2(...)` for layout.
2. NEVER ship default Godot gray StyleBoxes; always apply `base_game_theme.tres`.
3. Root HUD must be: `CanvasLayer` → `MarginContainer` (SafeArea) → layout containers.
4. Wrap top status and bottom actions in `PanelContainer` with `theme_type_variation = HUDChrome`.
5. Use `AccentButton` / `GhostButton` (≥52px), pill `ProgressBar`, `HUDTitle` / `HUDCaption`.
6. Win/lose overlays live inside a `GlassPanel`; fade chrome in with Tween.
7. One job per section (top status / playfield gap / bottom actions). No floating badge clutter.
8. Before inventing UI node types, call `describe_engine_class` / `search_engine_api`.
9. HUD clone pipeline when a reference image is attached:
   `extract_hud_skin_from_reference` → measured `layout_spec` with rects → optional icon crops → `apply_hud_from_layout_spec` → `compare_hud_to_reference` until similarity ≥ 0.82 (target 0.92). Iterate with the diff heatmap. Controls still cannot become a photographic bitmap.
10. **Play scene rule:** the HUD the player sees MUST be merged into `application/run/main_scene` (usually `res://scenes/main.tscn`). A side-only `hud_from_reference.tscn` is for compare — if Play still shows the old scaffold HUD, menus/buttons will look completely wrong. `apply_hud_from_layout_spec` merges into the Play scene automatically.
11. Measured clones: keep `safe_margin: 0`; never inflate SafeArea margins after apply (shifts every button). `Content` under SafeArea must use `SIZE_EXPAND_FILL`.
