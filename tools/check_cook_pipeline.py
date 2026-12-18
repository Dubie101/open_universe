#!/usr/bin/env python3
"""Validate the cook/package pipeline without requiring Unreal Engine."""

from __future__ import annotations

import pathlib
import re
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]

REQUIRED_FILES = [
    "open_universe.uproject",
    "Source/open_universe.Target.cs",
    "Source/open_universeEditor.Target.cs",
    "Config/DefaultEngine.ini",
    "Config/DefaultGame.ini",
    "Config/DefaultInput.ini",
    "tools/build_game.sh",
    "tools/cook_game.sh",
    "tools/check_game_build.py",
    "docs/packaging.md",
    "docker/Dockerfile",
    "docker/docker-compose.yml",
    "Content/.gitkeep",
]


def fail(message: str) -> int:
    print(message)
    return 1


def require_text(path: pathlib.Path, needles: list[str]) -> list[str]:
    text = path.read_text(encoding="utf-8")
    return [needle for needle in needles if needle not in text]


def main() -> int:
    missing = [path for path in REQUIRED_FILES if not (REPO_ROOT / path).exists()]
    if missing:
        print("Missing cook pipeline files:")
        for path in missing:
            print(f" - {path}")
        return 1

    checks = {
        "open_universe.uproject": ['"EngineAssociation": "5.4"', '"Name": "open_universe"'],
        "Source/open_universe.Target.cs": ["TargetType.Game", "open_universe"],
        "Source/open_universeEditor.Target.cs": ["TargetType.Editor", "open_universe"],
        "Config/DefaultEngine.ini": [
            "GameDefaultMap=/Engine/Maps/Entry",
            "EditorStartupMap=/Engine/Maps/Entry",
            "GlobalDefaultGameMode=/Script/open_universe.OUSurveyGameMode",
        ],
        "Config/DefaultGame.ini": [
            "[/Script/UnrealEd.ProjectPackagingSettings]",
            'MapsToCook=(FilePath="/Engine/Maps/Entry")',
            'StagingDirectory=(Path="Packages")',
            "UsePakFile=True",
            "BuildConfiguration=PPBC_Development",
        ],
        "tools/cook_game.sh": [
            "BuildCookRun",
            "RunUAT",
            "OU_COOK_MODE",
            "check_cook_pipeline.py",
            "Do not invent Epic",
        ],
        "tools/build_game.sh": ["cook_game.sh", "check_game_build.py"],
        "docs/packaging.md": [
            "tools/cook_game.sh",
            "UE_ROOT",
            "/Engine/Maps/Entry",
            "Packages/",
            "Do not invent Epic credentials",
        ],
        "docker/docker-compose.yml": ["cook_game.sh", "OU_COOK_MODE"],
        "docker/Dockerfile": ["ue-build", "UE_ROOT"],
        "README.md": ["tools/cook_game.sh", "docs/packaging.md"],
    }

    for relative, needles in checks.items():
        absent = require_text(REPO_ROOT / relative, needles)
        if absent:
            print(f"{relative} is missing: {', '.join(absent)}")
            return 1

    cook_script = (REPO_ROOT / "tools" / "cook_game.sh").read_text(encoding="utf-8")
    if re.search(r"(?i)epic.?password|hub.?password|fake.?credential|invent.*secret", cook_script):
        return fail("cook_game.sh must not embed or invent credentials")

    packaging = (REPO_ROOT / "docs" / "packaging.md").read_text(encoding="utf-8")
    if "UE_ENGINE_ARCHIVE_URL" not in packaging:
        return fail("docs/packaging.md must point at the licensed engine bake secrets checklist")

    # Executable bit is best-effort in git; ensure shebang is present.
    for script in ("tools/cook_game.sh", "tools/build_game.sh"):
        first = (REPO_ROOT / script).read_text(encoding="utf-8").splitlines()[0]
        if not first.startswith("#!"):
            return fail(f"{script} is missing a shebang")

    print("Cook/package pipeline structure is present. No Unreal cook was run.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
