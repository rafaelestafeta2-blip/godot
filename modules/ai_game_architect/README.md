# AI Game Architect (`modules/ai_game_architect`)

Modular editor module that adds an autonomous game-creation agent surface to Godot 4 without touching the Vulkan renderer core.

## Phases

1. **Design system + tools** — theme, SceneTree tools, HUD rules  
2. **Gemini loop + chat UI** — function calling, phased plan, touch dock  
3. **Autocorrect + HUD templates + asset library** — validation gate, genre HUDs, reusable assets  
4. **Android editor readiness** — mobile safe-area/touch fixes + ARM64/Vulkan build docs  
5. **AAAA mobile path** — rich `scaffold_mobile_game` + quality gate + Android export presets  
6. **Full engine lookup** — live ClassDB + EditorHelp via `search_engine_api` / `describe_engine_class` / `get_engine_systems_map`  

See `docs/AAAA_MOBILE_PATH.md`.

## Phase 4 (Android)

- Runtime safe-area margins via `DisplayServer.get_display_safe_area()`
- Larger touch targets + scrollable dock for short viewports
- Gemini `HTTPRequest` uses non-threaded mode on Android
- Full guide: [`docs/ANDROID_BUILD.md`](docs/ANDROID_BUILD.md)
- Helper: `scripts/build_android_editor_arm64.sh`

### Quick Android editor build (host machine with SDK/NDK)

```bash
export ANDROID_HOME=/path/to/Android/Sdk
./modules/ai_game_architect/scripts/build_android_editor_arm64.sh
adb install -r bin/android_editor_builds/android_editor-android-debug.apk
```

## Tools (high level)

Inspect / mutate scene & scripts, `apply_hud_template`, asset library, `run_autocorrect_cycle`. See `data/tools_schema.json`.

## Desktop editor build

```bash
scons platform=linuxbsd target=editor module_ai_game_architect_enabled=yes accesskit=no
```
