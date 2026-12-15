#!/usr/bin/env bash
# Build Godot Android editor (arm64, Vulkan) with ai_game_architect enabled.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
cd "$ROOT_DIR"

if [[ -z "${ANDROID_HOME:-}" && -z "${ANDROID_SDK_ROOT:-}" ]]; then
  echo "ERROR: Set ANDROID_HOME to your Android SDK root." >&2
  exit 1
fi

export ANDROID_HOME="${ANDROID_HOME:-$ANDROID_SDK_ROOT}"

echo "==> Building Android editor arm64 (Vulkan) with module_ai_game_architect_enabled=yes"
scons platform=android \
  arch=arm64 \
  target=editor \
  production=yes \
  vulkan=yes \
  module_ai_game_architect_enabled=yes \
  accesskit=no \
  generate_android_binaries=yes \
  "$@"

echo
echo "==> Done. Look for APKs under: bin/android_editor_builds/"
ls -la bin/android_editor_builds/ 2>/dev/null || true
echo
echo "Install example:"
echo "  adb install -r bin/android_editor_builds/android_editor-android-debug.apk"
