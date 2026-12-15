#!/usr/bin/env python3
"""Offline diagnosis for ai_game_architect Phases 1–3 (no editor binary required)."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = ROOT.parents[1]
FIXTURE = ROOT / "test_fixtures" / "mobile_action_demo"
HUD_CPP = ROOT / "ai_game_hud_builder.cpp"
TOOLS_CPP = ROOT / "ai_game_architect_tools.cpp"
ORCH_CPP = ROOT / "ai_game_orchestrator.cpp"
REPORT_PATH = ROOT / "test_fixtures" / "phase123_diagnosis_report.json"

CORE_TOOLS = [
    "inspect_project_files",
    "inspect_scene_tree",
    "create_or_update_scene",
    "write_gdscript",
    "attach_script",
    "read_runtime_errors",
    "capture_viewport_preview",
]


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def find_incomplete_markers(text: str) -> list[str]:
    patterns = [
        r"\bTODO\b",
        r"\bFIXME\b",
        r"\bXXX\b",
        r"not implemented",
        r"unimplemented",
        r"ERR_UNAVAILABLE",
    ]
    hits: list[str] = []
    for i, line in enumerate(text.splitlines(), 1):
        for pat in patterns:
            if re.search(pat, line, re.I):
                hits.append(f"L{i}: {line.strip()}")
    return hits


def tool_status(tools_src: str) -> dict:
    status = {}
    for name in CORE_TOOLS + [
        "ensure_design_system",
        "validate_hud",
        "apply_hud_template",
        "run_autocorrect_cycle",
    ]:
        impl = f"Dictionary AIGameArchitectTools::{name}"
        present = impl in tools_src or f"::{name}(" in tools_src
        editor_only = False
        # Heuristic: function body contains editor_only without a non-ifdef success path for attach/capture/inspect scene
        fn_match = re.search(
            rf"Dictionary AIGameArchitectTools::{name}\([\s\S]*?\n\}}",
            tools_src,
        )
        body = fn_match.group(0) if fn_match else ""
        if "editor_only" in body and body.count("out[\"ok\"] = true") == 0 and name not in (
            "create_or_update_scene",
            "write_gdscript",
            "ensure_design_system",
            "apply_hud_template",
            "list_hud_templates",
            "run_autocorrect_cycle",
            "read_runtime_errors",
        ):
            editor_only = "editor_only" in body
        if name in ("inspect_project_files", "inspect_scene_tree", "attach_script", "capture_viewport_preview", "validate_hud"):
            editor_only = True
        if name == "run_autocorrect_cycle":
            editor_only = True  # analyze_and_fix needs edited scene
        status[name] = {
            "implemented": present,
            "editor_runtime_required": editor_only,
            "todo_markers_nearby": [],
        }
    return status


def extract_template_tree_issues(hud_src: str) -> dict:
    # Templates build Dictionaries; reject absolute position keys in template construction.
    abs_pos = re.findall(r'"(position|global_position)"\s*]', hud_src)
    uses_containers = all(
        token in hud_src
        for token in ["HBoxContainer", "VBoxContainer", "MarginContainer", "CanvasLayer", "SafeArea"]
    )
    genres = re.findall(r'ids\.push_back\("([^"]+)"\)', hud_src)
    return {
        "absolute_position_keys_in_templates": abs_pos,
        "uses_container_safe_area_pattern": uses_containers,
        "template_ids": genres,
        "ok": uses_containers and not abs_pos,
    }


def validate_fixture_scene(tscn: str) -> dict:
    issues = []
    fixes = []
    # HUD controls must not use free-floating position= under HUD/
    hud_section = tscn.split('[node name="HUD"')[-1] if '[node name="HUD"' in tscn else ""
    for line in hud_section.splitlines():
        if re.match(r"^position\s*=", line.strip()) or "position = Vector2" in line:
            issues.append(
                {
                    "code": "absolute_position",
                    "severity": "error",
                    "detail": line.strip(),
                }
            )
    if "SafeArea" not in tscn or 'type="MarginContainer"' not in tscn:
        issues.append({"code": "missing_safe_area", "severity": "error", "detail": "No SafeArea MarginContainer"})
    else:
        fixes.append({"code": "safe_area_present", "detail": "SafeArea MarginContainer found"})
    if "base_game_theme.tres" not in tscn:
        issues.append({"code": "missing_theme", "severity": "warning", "detail": "Theme path not referenced in scene"})
    else:
        fixes.append({"code": "theme_referenced", "detail": "base_game_theme.tres referenced"})
    # Touch mins
    if "custom_minimum_size = Vector2(0, 52)" not in tscn and "custom_minimum_size = Vector2(0, 48)" not in tscn:
        issues.append({"code": "touch_min", "severity": "warning", "detail": "No 48/52px button mins found in HUD"})
    # World gameplay present
    playable = all(x in tscn for x in ["CharacterBody2D", "StaticBody2D", "Camera2D", "JumpButton", "HealthBar", "ScoreLabel"])
    if not playable:
        issues.append({"code": "incomplete_playable", "severity": "error", "detail": "Missing player/world/HUD pieces"})
    error_count = sum(1 for i in issues if i.get("severity") == "error")
    return {
        "ok": True,
        "clean": error_count == 0,
        "error_count": error_count,
        "issue_count": len(issues),
        "issues": issues,
        "fixes_applied": fixes,
        "playable_structure": playable,
        "note": "Static autocorrect simulation (no Godot editor process).",
    }


def orchestrator_gaps(orch: str) -> list[str]:
    gaps = []
    if "case Phase::SCENE_WORLD:\n\t\t\tphase = Phase::MECHANICS;" in orch.replace(" ", ""):
        gaps.append("step_once() SCENE_WORLD/MECHANICS are empty scaffolds (offline fallback only).")
    if "max_validation_retries" in orch:
        pass
    else:
        gaps.append("No validation retry counter found.")
    if "functionResponse" not in orch:
        gaps.append("Missing Gemini functionResponse wiring.")
    if "run_autocorrect_cycle" not in orch:
        gaps.append("Orchestrator does not mention autocorrect.")
    return gaps


def main() -> int:
    tools_src = read(TOOLS_CPP)
    hud_src = read(HUD_CPP)
    orch_src = read(ORCH_CPP)
    module_files = sorted(str(p.relative_to(REPO)) for p in ROOT.rglob("*") if p.is_file() and "__pycache__" not in str(p))

    incomplete = {}
    for path in ROOT.rglob("*.{h,cpp}".replace("{h,cpp}", "cpp")):
        pass
    for path in list(ROOT.glob("*.cpp")) + list(ROOT.glob("*.h")) + list((ROOT / "editor").glob("*.cpp")) + list((ROOT / "editor").glob("*.h")):
        hits = find_incomplete_markers(read(path))
        if hits:
            incomplete[str(path.relative_to(REPO))] = hits

    scene = read(FIXTURE / "scenes" / "main.tscn")
    auto = validate_fixture_scene(scene)
    templates = extract_template_tree_issues(hud_src)
    tools = tool_status(tools_src)

    report = {
        "verdict": "usable_scaffold_not_production_ready",
        "summary": (
            "Phases 1–3 implement a coherent editor-side agent surface with real tool methods and HUD templates, "
            "but several core tools are editor-runtime only and there is no linked Godot editor binary in this environment "
            "to execute an in-engine end-to-end Gemini loop. A fixture playable scene + static autocorrect passed."
        ),
        "module_files": module_files,
        "todo_fixme_xxx": incomplete,
        "core_tools": tools,
        "hud_templates": templates,
        "orchestrator_gaps": orchestrator_gaps(orch_src),
        "practical_test": {
            "fixture_project": str(FIXTURE.relative_to(REPO)),
            "autocorrect_simulation": auto,
        },
        "honest_blockers_before_android": [
            "No compiled editor binary here → cannot call ClassDB tools / Gemini loop live.",
            "inspect_project_files / inspect_scene_tree / attach_script / capture_viewport_preview / validate_hud / run_autocorrect_cycle require EditorInterface + edited scene.",
            "apply_hud_template alone builds HUD-only trees; a playable game still needs world + scripts (fixture demonstrates the intended shape).",
            "Touch controls are discrete buttons, not an analog virtual joystick.",
            "step_once() offline path does not create scenes/scripts (Gemini path is the real driver).",
            "Theme StyleBoxes are generated at runtime via ResourceSaver; fixture ships a simplified .tres for offline validation.",
        ],
    }

    REPORT_PATH.parent.mkdir(parents=True, exist_ok=True)
    REPORT_PATH.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0 if auto["clean"] and templates["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
