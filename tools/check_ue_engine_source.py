#!/usr/bin/env python3
"""Validate ue4-docker from-source bake wiring (no Docker / Unreal required)."""

from __future__ import annotations

import pathlib
import sys

REPO_ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE_DIR = REPO_ROOT / "docker" / "ue-engine-source"

REQUIRED_FILES = [
    "docker/ue-engine-source/Dockerfile",
    "docker/ue-engine-source/ORIGIN.md",
    "docker/ue-engine-source/git-credential-helper-secrets.sh",
    "docker/ue-engine-source/set-changelist.py",
    "docker/ue-engine-source/expand-runtime-args.py",
    "docker/ue-engine-source/split-components.py",
    "docker/ue-engine-source/print-editor-target.py",
    "docker/bake-ue-engine-from-source.sh",
    "docker/UE_ENGINE_IMAGE.md",
]

DOCKERFILE_NEEDLES = [
    "ARG BASEIMAGE=ubuntu:22.04",
    "https://github.com/Dubie101/UnrealEngine.git",
    'ARG GIT_BRANCH="release"',
    "git-credential-helper-secrets.sh",
    "set-changelist.py",
    "expand-runtime-args.py",
    "split-components.py",
    "print-editor-target.py",
    "Make Installed Build Linux",
    "ENV UE_ROOT=/home/ue4/UnrealEngine",
    "AS prerequisites",
    "as source",
    "as builder",
    "as minimal",
]

DOCS_NEEDLES = [
    "### D. From-source Installed Build",
    "docker/ue-engine-source/",
    "bake-ue-engine-from-source.sh",
    "UE_ENGINE_SOURCE_BAKE_ENABLED",
]

WORKFLOW_NEEDLES = [
    "bake_ue_engine_from_source",
    "bake-ue-engine-from-source",
    "UE_ENGINE_SOURCE_BAKE_ENABLED",
]

COMPOSE_NEEDLES = [
    "engine-source",
    "open-universe-engine-source",
    "OU_UE_ENGINE_SOURCE_IMAGE",
    "OU_UE_ROOT",
]


def main() -> int:
    missing = [p for p in REQUIRED_FILES if not (REPO_ROOT / p).exists()]
    if missing:
        print("Missing required files:")
        for path in missing:
            print(f"  - {path}")
        return 1

    errors: list[str] = []

    dockerfile = (SOURCE_DIR / "Dockerfile").read_text(encoding="utf-8")
    for needle in DOCKERFILE_NEEDLES:
        if needle not in dockerfile:
            errors.append(f"Dockerfile missing: {needle}")

    docs = (REPO_ROOT / "docker" / "UE_ENGINE_IMAGE.md").read_text(encoding="utf-8")
    for needle in DOCS_NEEDLES:
        if needle not in docs:
            errors.append(f"UE_ENGINE_IMAGE.md missing: {needle}")

    workflow = (REPO_ROOT / ".github" / "workflows" / "docker-image.yml").read_text(
        encoding="utf-8"
    )
    for needle in WORKFLOW_NEEDLES:
        if needle not in workflow:
            errors.append(f"docker-image.yml missing: {needle}")

    compose = (REPO_ROOT / "docker" / "docker-compose.yml").read_text(encoding="utf-8")
    for needle in COMPOSE_NEEDLES:
        if needle not in compose:
            errors.append(f"docker-compose.yml missing: {needle}")

    # Refuse accidental Unreal-org publish defaults in the from-source helper.
    bake_sh = (REPO_ROOT / "docker" / "bake-ue-engine-from-source.sh").read_text(
        encoding="utf-8"
    )
    for bad in ("ghcr.io/unrealengine", "docker.io/unrealengine", "epicgames/"):
        if bad in bake_sh.lower():
            errors.append(f"bake-ue-engine-from-source.sh must not default to {bad}")

    helper = SOURCE_DIR / "git-credential-helper-secrets.sh"
    if not helper.stat().st_mode & 0o111:
        errors.append("git-credential-helper-secrets.sh is not executable")

    if errors:
        print("ue-engine-source wiring check failed:")
        for err in errors:
            print(f"  - {err}")
        return 1

    print("ue-engine-source wiring OK (path D / ue4-docker 0.0.124)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
