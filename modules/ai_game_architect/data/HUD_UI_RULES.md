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
9. When a HUD reference image is attached: extract a `layout_spec`, call `apply_hud_from_layout_spec`, then `capture_viewport_preview` and refine once. Match labels/buttons/zones; Controls cannot photographically clone bitmap art.
