# Path to AAAA-quality native Godot games on Android

Goal: match the “wow” of Android Studio / web-agent game builders, but output **native Godot** playable on a phone.

## Honest framing

AAAA is a **destination**, not a checkbox. This module now has a phone-first MVP leap:

| Capability | Status |
|---|---|
| One-shot playable mobile scaffold | `scaffold_mobile_game` (action / rpg / racing) |
| Touch HUD + SafeArea + theme | Yes |
| Gemini iterative refinement | Yes (needs API key + editor) |
| Android editor APK validated here | Not yet (needs SDK on build machine) |
| Full AAA content pipeline (art, audio, narrative, netcode) | Future hills |

## What to do on the phone

1. Build/install Godot **Android editor** with this module (`docs/ANDROID_BUILD.md`).
2. Create/open a project.
3. Dock **AI Game Architect** → **Scaffold phone game** (or ask Gemini: “cria um platformer mobile”).
4. Press **Play**. Touch ◀▶ Jump Dash Fire.
5. Iterate in chat: enemies, levels, polish.

## Agent contract (native, not web)

- Prefer `scaffold_mobile_game` over assembling HUD-only scenes.
- Renderer preference: `mobile`.
- Controls: on-screen touch, ≥52px targets.
- Validate with `run_autocorrect_cycle` before claiming done.

## Next hills toward AAAA

1. Ship and dogfood the Android editor APK on a real device.
2. Add level chunk presets, enemy packs, audio hooks.
3. Eval suite: “request → playable in <N tool turns”.
4. Performance budgets for mid-range Android GPUs.
5. Export one-tap from editor to installable game APK.
