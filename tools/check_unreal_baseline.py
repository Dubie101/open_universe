#!/usr/bin/env python3
from __future__ import annotations

import pathlib
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]

REQUIRED = [
    "open_universe.uproject",
    "Source/open_universe.Target.cs",
    "Source/open_universeEditor.Target.cs",
    "Source/open_universe/open_universe.Build.cs",
    "Source/VoxelWorldCore/VoxelWorldCore.Build.cs",
    "Source/VoxelDataIngest/VoxelDataIngest.Build.cs",
    "Source/VoxelMeshing/VoxelMeshing.Build.cs",
    "Source/VoxelMeshing/Public/DualContouringGenerator.h",
    "Source/VoxelMeshing/Public/SurfaceNetsGenerator.h",
    "Source/VoxelMeshing/Public/VoxelTextureAssembler.h",
    "Source/VoxelWorldCore/Public/TileMapGenerator.h",
    "Source/VoxelWorldCore/Public/RealityScanMeshExporter.h",
    "Source/open_universe/Logic/OULogic.h",
    "Source/open_universe/OUSurveyGameMode.cpp",
    "Source/open_universe/OUSurveyWorld.cpp",
    "Config/DefaultEngine.ini",
    "Config/DefaultGame.ini",
    "Content/.gitkeep",
    "docs/game_avatar_assistant.md",
    "docs/packaging.md",
    "tools/check_game_build.py",
    "tools/check_cook_pipeline.py",
    "tools/cook_game.sh",
    "tools/test_survey_session.cpp",
    "docker/Dockerfile",
]


def main() -> int:
    missing = [path for path in REQUIRED if not (REPO_ROOT / path).exists()]
    if missing:
        print("Missing required baseline files:")
        for path in missing:
            print(f" - {path}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
