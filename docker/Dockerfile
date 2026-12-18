# syntax=docker/dockerfile:1.7
# Multi-stage image for open_universe.
#
# Default CI target: ue-build (toolchain + project; mount UE_ROOT at runtime).
# Licensed bake target: ue-engine (requires a prebuilt Linux engine tree via
# BuildKit additional context `unreal` — see docker/UE_ENGINE_IMAGE.md).

FROM ubuntu:22.04 AS ue-prereqs

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates=20261130ubuntu0.22.04.1 \
    curl=7.81.0-1ubuntu1.32 \
    libcurl4=7.81.0-1ubuntu1.32 \
    git=1:2.34.1-1ubuntu1.20 \
    unzip=6.0-26ubuntu3.2 \
    zip=3.0-12ubuntu0.1 \
    python3=3.10.6-1~22.04.1 \
    python3-pip=22.0.2+dfsg-1ubuntu0.7 \
    clang=1:14.0-55~exp2 \
    lld=1:14.0-55~exp2 \
    cmake=3.22.1-1ubuntu1.22.04.2 \
    ninja-build=1.10.1-1 \
    mono-complete=6.8.0.105+dfsg-3.2 \
    dos2unix=7.4.2-2 \
    jq=1.6-2.1ubuntu3.4 \
    && rm -rf /var/lib/apt/lists/*

FROM ue-prereqs AS project-deps
WORKDIR /workspace
COPY . /workspace
RUN python3 -m pip install --no-cache-dir --upgrade pip==24.3.1

FROM project-deps AS ue-build
# Default path: engine is NOT baked in. Mount a licensed local UE install at
# UE_ROOT (compose uses UE_ROOT_HOST). Prefer UE matching EngineAssociation
# in open_universe.uproject (currently 5.4); the Dubie101/UnrealEngine
# checkout in this workspace is 5.8.4 — version skew is intentional to flag.
# Editor compile is the default CMD. For cook/package use compose profile
# `cook` (tools/cook_game.sh) — see docs/packaging.md.
ENV UE_ROOT=/opt/unreal-engine \
    UE_TARGET=open_universeEditor \
    UE_PLATFORM=Linux \
    UE_CONFIG=Development \
    OU_COOK_MODE=package \
    OU_COOK_MAP=/Engine/Maps/Entry \
    OU_ARCHIVE_DIR=/workspace/Packages
CMD ["bash", "-c", "test -x \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" && \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" \"$UE_TARGET\" \"$UE_PLATFORM\" \"$UE_CONFIG\" -Project=/workspace/open_universe.uproject -WaitMutex -NoHotReloadFromIDE"]

# ---------------------------------------------------------------------------
# ue-engine: bake a prebuilt Linux Unreal Engine tree into the image.
#
# EULA: Engine Tools images must stay PRIVATE (org registry / GHCR private).
# Do not push to a public Hub repo. Recipients must be Engine licensees for
# the same engine version. See docker/UE_ENGINE_IMAGE.md.
#
# Build (local, after you have compiled Linux UnrealEditor under UE_ROOT):
#   docker buildx build -f docker/Dockerfile --target ue-engine \
#     --build-context unreal="${UE_ROOT}" -t openuniverse:ue-engine .
# ---------------------------------------------------------------------------
FROM ue-prereqs AS ue-engine
WORKDIR /opt/unreal-engine
# BuildKit additional context named `unreal` (not the open_universe build context).
COPY --from=unreal / /opt/unreal-engine
# Fail the bake if the tree is source-only (no Linux editor binary).
RUN set -eu; \
    if [ -x /opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor ]; then \
      echo "Found UnrealEditor binary"; \
    elif ls /opt/unreal-engine/Engine/Binaries/Linux/UnrealEditor-Linux-* >/dev/null 2>&1; then \
      echo "Found UnrealEditor-Linux-* binary"; \
    else \
      echo "ERROR: no Linux UnrealEditor binary under Engine/Binaries/Linux/." >&2; \
      echo "Compile the engine (Setup.sh, GenerateProjectFiles.sh, Build.sh UnrealEditor Linux Development)" >&2; \
      echo "or supply a prebuilt tree / archive — see docker/UE_ENGINE_IMAGE.md." >&2; \
      ls -la /opt/unreal-engine/Engine/Binaries/Linux/ >&2 || true; \
      exit 1; \
    fi; \
    test -x /opt/unreal-engine/Engine/Build/BatchFiles/Linux/Build.sh
ENV UE_ROOT=/opt/unreal-engine \
    UE_TARGET=open_universeEditor \
    UE_PLATFORM=Linux \
    UE_CONFIG=Development
CMD ["bash"]

# Project + baked engine (still private / licensee-only if it contains Engine Tools).
FROM ue-engine AS ue-engine-project
WORKDIR /workspace
COPY . /workspace
ENV UE_ROOT=/opt/unreal-engine \
    UE_TARGET=open_universeEditor \
    UE_PLATFORM=Linux \
    UE_CONFIG=Development
CMD ["bash", "-c", "test -x \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" && \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" \"$UE_TARGET\" \"$UE_PLATFORM\" \"$UE_CONFIG\" -Project=/workspace/open_universe.uproject -WaitMutex -NoHotReloadFromIDE"]
