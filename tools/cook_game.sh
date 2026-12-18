#!/usr/bin/env bash
# Cook and optionally package open_universe for a playable Linux build.
# Requires a licensed Unreal Engine tree (matching EngineAssociation, currently 5.4).
# Does not invent Epic credentials or download the engine.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

python3 "$ROOT/tools/check_cook_pipeline.py"
python3 "$ROOT/tools/check_game_build.py"

UE_ROOT="${UE_ROOT:-/opt/unreal-engine}"
PLATFORM="${UE_PLATFORM:-Linux}"
CONFIG="${UE_CONFIG:-Development}"
ARCHIVE_DIR="${OU_ARCHIVE_DIR:-$ROOT/Packages}"
MAP="${OU_COOK_MAP:-/Engine/Maps/Entry}"
# cook | cookstage | package  (package = build+cook+stage+pak+archive)
MODE="${OU_COOK_MODE:-package}"

UAT=""
for candidate in \
  "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" \
  "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.bat"
do
  if [[ -x "$candidate" ]] || [[ -f "$candidate" ]]; then
    UAT="$candidate"
    break
  fi
done

BUILD_SH="$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh"
if [[ -z "$UAT" ]]; then
  echo "Unreal Automation Tool was not found under UE_ROOT=$UE_ROOT."
  echo "Set UE_ROOT to a compiled Unreal Engine install that matches open_universe.uproject EngineAssociation."
  echo "Portable cook-pipeline and rules checks ran. No cook or package was performed."
  echo "See docs/packaging.md. Do not invent Epic Hub credentials in CI."
  exit 0
fi

if [[ ! -x "$BUILD_SH" ]] && [[ "$PLATFORM" == "Linux" ]]; then
  echo "WARNING: Linux Build.sh missing at $BUILD_SH — RunUAT may still locate the toolchain."
fi

mkdir -p "$ARCHIVE_DIR"

UAT_ARGS=(
  BuildCookRun
  -project="$ROOT/open_universe.uproject"
  -noP4
  -platform="$PLATFORM"
  -clientconfig="$CONFIG"
  -serverconfig="$CONFIG"
  -utf8output
  -map="$MAP"
  -CookCultures=en
)

case "$MODE" in
  cook)
    UAT_ARGS+=(-cook -skipbuild)
    ;;
  cookstage)
    UAT_ARGS+=(-cook -stage -pak -skipbuild)
    ;;
  package)
    UAT_ARGS+=(
      -build
      -cook
      -stage
      -pak
      -archive
      -archivedirectory="$ARCHIVE_DIR"
    )
    ;;
  *)
    echo "Unknown OU_COOK_MODE=$MODE (expected cook|cookstage|package)" >&2
    exit 2
    ;;
esac

echo "Cooking open_universe with $UAT"
echo "  UE_ROOT=$UE_ROOT PLATFORM=$PLATFORM CONFIG=$CONFIG MODE=$MODE MAP=$MAP"
echo "  ARCHIVE_DIR=$ARCHIVE_DIR"
# shellcheck disable=SC2086
"$UAT" "${UAT_ARGS[@]}"

echo "Cook/package finished (mode=$MODE)."
if [[ "$MODE" == "package" ]]; then
  echo "Archived output under $ARCHIVE_DIR"
fi
