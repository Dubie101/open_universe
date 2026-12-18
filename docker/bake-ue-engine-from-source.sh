#!/usr/bin/env bash
# Compile an Installed Build Linux image from Unreal Engine source (ue4-docker
# 0.0.124 combined Dockerfile under docker/ue-engine-source/).
#
# This is path D in docker/UE_ENGINE_IMAGE.md. Prefer path A/B when you already
# have a prebuilt Linux engine tree. Requires Docker BuildKit, large disk/RAM,
# and (for private remotes) git BuildKit secrets — never invent credentials.
#
# EULA: keep the resulting Engine Tools image PRIVATE. Never push to Unreal/Epic
# org registries.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
CONTEXT="${ROOT}/docker/ue-engine-source"
TAG="${TAG:-ou:ue-engine-source}"
BASEIMAGE="${BASEIMAGE:-ubuntu:22.04}"
GIT_REPO="${GIT_REPO:-https://github.com/Dubie101/UnrealEngine.git}"
GIT_BRANCH="${GIT_BRANCH:-release}"
CHANGELIST="${CHANGELIST:-}"
BUILDGRAPH_ARGS="${BUILDGRAPH_ARGS:--NoP4 -set:WithLinuxArm64=false -set:WithClient=true -set:WithServer=true}"

# BuildKit secrets for git (Dockerfile marks username/password required).
# Public remotes (default Dubie101/UnrealEngine) can use empty files.
# Private remotes: export UE_GIT_USERNAME / UE_GIT_PASSWORD, or point
# UE_GIT_USERNAME_FILE / UE_GIT_PASSWORD_FILE at existing secret files.
SECRET_DIR="$(mktemp -d "${TMPDIR:-/tmp}/ue-git-secrets.XXXXXX")"
cleanup() { rm -rf "${SECRET_DIR}"; }
trap cleanup EXIT

USERNAME_FILE="${UE_GIT_USERNAME_FILE:-${SECRET_DIR}/username}"
PASSWORD_FILE="${UE_GIT_PASSWORD_FILE:-${SECRET_DIR}/password}"

if [[ ! -f "${USERNAME_FILE}" ]]; then
  printf '%s' "${UE_GIT_USERNAME:-}" >"${USERNAME_FILE}"
fi
if [[ ! -f "${PASSWORD_FILE}" ]]; then
  printf '%s' "${UE_GIT_PASSWORD:-}" >"${PASSWORD_FILE}"
fi
chmod 600 "${USERNAME_FILE}" "${PASSWORD_FILE}"

if ! docker buildx version >/dev/null 2>&1; then
  echo "ERROR: docker buildx is required (BuildKit secrets + cache mounts)." >&2
  exit 1
fi

echo "Building Installed Build from source:"
echo "  GIT_REPO=${GIT_REPO}"
echo "  GIT_BRANCH=${GIT_BRANCH}"
echo "  BASEIMAGE=${BASEIMAGE}"
echo "  TAG=${TAG}"
echo "Keep this image private (EULA / Engine Tools). Do not push to Unreal/Epic orgs."

BUILD_ARGS=(
  -f "${CONTEXT}/Dockerfile"
  --target minimal
  --build-arg "BASEIMAGE=${BASEIMAGE}"
  --build-arg "GIT_REPO=${GIT_REPO}"
  --build-arg "GIT_BRANCH=${GIT_BRANCH}"
  --build-arg "BUILDGRAPH_ARGS=${BUILDGRAPH_ARGS}"
  --secret "id=username,src=${USERNAME_FILE}"
  --secret "id=password,src=${PASSWORD_FILE}"
  -t "${TAG}"
  --load
)

if [[ -n "${CHANGELIST}" ]]; then
  BUILD_ARGS+=(--build-arg "CHANGELIST=${CHANGELIST}")
fi

# Optional Horde / cloud DDC secrets — only mount when the caller provides files.
# Names match the Dockerfile --mount=type=secret,id=... list. Missing mounts are OK
# (those secrets are not marked required).
optional_secret_ids=(
  IsBuildMachine
  UE_HORDE_URL
  UE_HORDE_TOKEN
  UE_CloudDataCacheAccessToken
  UE_CloudDataCacheHost
  UE_CloudDataCacheHttpVersion
  UE_CloudDataCacheWriteOnly
  UE_CloudPublishDescriptorHost
  UE_CloudPublishDescriptorHttpVersion
  UE_CloudPublishHost
  UE_CloudPublishHttpVersion
)
for sid in "${optional_secret_ids[@]}"; do
  env_file_var="UE_BUILD_SECRET_${sid}_FILE"
  src_file="${!env_file_var:-}"
  if [[ -n "${src_file}" && -f "${src_file}" ]]; then
    BUILD_ARGS+=(--secret "id=${sid},src=${src_file}")
  fi
done

docker buildx build "${BUILD_ARGS[@]}" "${CONTEXT}"

docker image ls "${TAG}"
echo "Done. Image UE_ROOT=/home/ue4/UnrealEngine (also exported as UE_ROOT)."
echo "Compose: OU_UE_ENGINE_IMAGE=${TAG} docker compose -f docker/docker-compose.yml --profile baked run --rm open-universe-baked"
echo "Or bake project layer: UE_ROOT=… ./docker/bake-ue-engine.sh after extracting/exporting the tree."
