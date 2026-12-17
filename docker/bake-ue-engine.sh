#!/usr/bin/env bash
# Bake a prebuilt Linux Unreal Engine tree into openuniverse:ue-engine.
# Requires Docker Buildx and a compiled engine at UE_ROOT.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
UE_ROOT="${UE_ROOT:-}"
TARGET="${TARGET:-ue-engine}"
TAG="${TAG:-openuniverse:${TARGET}}"

if [[ -z "${UE_ROOT}" ]]; then
  echo "Set UE_ROOT to a compiled Unreal Engine tree (Linux UnrealEditor present)." >&2
  echo "Example: UE_ROOT=/opt/unreal-engine $0" >&2
  exit 2
fi

EDITOR_BIN="${UE_ROOT}/Engine/Binaries/Linux/UnrealEditor"
if [[ ! -x "${EDITOR_BIN}" ]] && ! compgen -G "${UE_ROOT}/Engine/Binaries/Linux/UnrealEditor-Linux-*" >/dev/null; then
  echo "ERROR: no Linux UnrealEditor under ${UE_ROOT}/Engine/Binaries/Linux/" >&2
  echo "This checkout may be source-only. Run Setup + GenerateProjectFiles + Build.sh first," >&2
  echo "or point UE_ROOT at a different prebuilt tree. See docker/UE_ENGINE_IMAGE.md." >&2
  exit 1
fi

if ! docker buildx version >/dev/null 2>&1; then
  echo "ERROR: docker buildx is required for --build-context unreal=..." >&2
  exit 1
fi

echo "Baking target=${TARGET} from UE_ROOT=${UE_ROOT} -> ${TAG}"
docker buildx build \
  -f "${ROOT}/docker/Dockerfile" \
  --target "${TARGET}" \
  --build-context "unreal=${UE_ROOT}" \
  -t "${TAG}" \
  --load \
  "${ROOT}"

docker image ls "${TAG}"
echo "Done. Keep this image private (EULA / Engine Tools)."
