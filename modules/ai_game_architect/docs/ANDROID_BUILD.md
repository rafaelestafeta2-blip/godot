# AI Game Architect — Android editor build (ARM64 + Vulkan)

This module is **editor-only** (`config.py` → `env.editor_build`). For mobile it ships inside the **Godot Android editor APK**, not inside exported game templates.

## Compatibility review (Phase 4)

| Area | Status | Notes |
|------|--------|-------|
| Editor APIs (`EditorInterface`, docks) | OK | Only compiled in editor builds, including Android editor |
| Touch UI | OK | Action buttons ≥48–52px; dock content in `ScrollContainer` |
| Safe-area / notches | OK | `AIGameThemeFactory::compute_safe_margin()` uses `DisplayServer.get_display_safe_area()` |
| HTTP / Gemini | OK | HTTPS only; on Android HTTPRequest runs **without** worker threads |
| Viewport preview | Soft fail | Returns `viewport_unavailable` if no 2D/3D tab is open |
| Desktop-only APIs | Avoided | No X11/Wayland/Windows-specific calls in the module |
| Renderer | Vulkan | Android editor/templates use Vulkan when `vulkan=yes` (default) |

## Dependencies

1. **JDK 17** (Temurin/OpenJDK)
2. **Android SDK** with:
   - Platform tools / build-tools
   - NDK **29.0.14206865** (auto-installed by SCons on first Android build if `sdkmanager` is available)
   - API level matching Godot (`ndk_platform=android-24` minimum)
3. **Python 3.10+**, **SCons 4.4+**, `pip install zstandard` (Python ≤3.13)
4. Env var: `export ANDROID_HOME=/path/to/Android/Sdk`

## Recommended commands (editor APK, ARM64 + Vulkan)

From the Godot repo root:

```bash
# Fast path: device/emulator arm64 only
scons platform=android arch=arm64 target=editor production=yes vulkan=yes \
  module_ai_game_architect_enabled=yes accesskit=no \
  generate_android_binaries=yes
```

Official multi-arch editor (slower; use when you need emulators on x86_64 too):

```bash
scons platform=android arch=arm32 production=yes target=editor module_ai_game_architect_enabled=yes accesskit=no
scons platform=android arch=arm64 production=yes target=editor module_ai_game_architect_enabled=yes accesskit=no
scons platform=android arch=x86_32 production=yes target=editor module_ai_game_architect_enabled=yes accesskit=no
scons platform=android arch=x86_64 production=yes target=editor module_ai_game_architect_enabled=yes accesskit=no \
  generate_android_binaries=yes
```

Outputs land under:

- `bin/android_editor_builds/` (APK/AAB)
- Native libs under Gradle intermediates / `bin/`

Install on a device/emulator:

```bash
adb devices
adb install -r ./bin/android_editor_builds/android_editor-android-debug.apk
# Exact APK name may vary with Gradle product flavors; list the folder if needed:
ls -la bin/android_editor_builds/
```

Optional helper script in this module:

```bash
./modules/ai_game_architect/scripts/build_android_editor_arm64.sh
```

## GitHub Actions (APK artifact)

Workflow: `.github/workflows/ai_game_architect_android_apk.yml`

1. Enable Actions on the repo if this is a fork: **Settings → Actions → General → Allow all actions**.
2. Push to `cursor/ai-game-architect-*` (or run **Actions → AI Game Architect — Android Editor APK → Run workflow**).
3. Download the artifact `ai-game-architect-android-editor-arm64` (APK/AAB).

Install:

```bash
adb install -r android_editor-android-debug.apk
```

## Export templates (games), if you also need custom templates

The module is **not** linked into `template_*` because `can_build` requires `editor_build`. Games exported from this editor do **not** need the module in the template. Only build templates if you changed other engine code:

```bash
scons platform=android target=template_debug arch=arm64 vulkan=yes generate_android_binaries=yes
scons platform=android target=template_release arch=arm64 vulkan=yes generate_android_binaries=yes
```

## Practical test checklist (device / emulator)

### Before launch

1. `adb devices` shows `device` (not `unauthorized`).
2. Vulkan-capable image/device (API 24+; prefer API 30+).
3. Network available (Gemini HTTPS).

### On first open

1. Godot Android editor starts without instant exit.
2. Open/create a project.
3. Dock **AI Game Architect** is visible and scrollable in portrait.
4. Soft keyboard does not permanently cover Send (scroll the dock).
5. Touch targets for Send/Stop feel comfortable (≥48dp).

### Functional smoke

1. Save API key → survives editor restart (`EditorSettings`).
2. **Install theme** writes `res://ai_game_architect/design_system/`.
3. Chat: “Cria um HUD action_mobile e valida”.
4. Confirm `apply_hud_template` / autocorrect messages in chat.
5. Optional: open a 2D scene, ask for viewport capture; if none open, expect soft `viewport_unavailable`.

### Logs if compile fails

```bash
# SCons / NDK
# Look for ANDROID_HOME / NDK version mismatches (expected NDK 29.0.14206865)

# Gradle packaging
cd platform/android/java
./gradlew :editor:assembleAndroidDebug --stacktrace

# Device install / runtime
adb logcat -c
adb logcat | rg -i "godot|vulkan|ai_game|AndroidRuntime|FATAL|DEBUG"
```

Common failures:

| Symptom | Likely cause |
|---------|--------------|
| `platform=android` missing in SCons | `ANDROID_HOME` unset |
| NDK download/install errors | No `cmdline-tools/latest/bin/sdkmanager` |
| APK installs then exits | Missing `libgodot_android.so` for device ABI / wrong arch |
| Black screen / renderer abort | Device without Vulkan; check `adb logcat` for Vulkan init |
| Gemini `loop_failed` / TLS | Emulator without network / clock skew / blocked egress |
| `viewport_unavailable` | No editor 2D/3D viewport active — open a scene |

### Clean rebuild

```bash
cd platform/android/java && ./gradlew clean && cd -
scons platform=android arch=arm64 target=editor production=yes vulkan=yes \
  module_ai_game_architect_enabled=yes accesskit=no generate_android_binaries=yes
```
