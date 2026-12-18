#!/usr/bin/env bash
# Run portable survey checks, then compile the editor target only if Unreal is present.
# For cook/package (playable build), use tools/cook_game.sh — see docs/packaging.md.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
python3 "$ROOT/tools/check_game_build.py"
python3 "$ROOT/tools/check_cook_pipeline.py"

UE_ROOT="${UE_ROOT:-/opt/unreal-engine}"
BUILD="$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh"
if [[ -x "$BUILD" ]]; then
  echo "Compiling open_universeEditor with $BUILD"
  "$BUILD" open_universeEditor Linux Development -Project="$ROOT/open_universe.uproject" -WaitMutex
  echo "Editor compile finished. This script does not cook or package."
  echo "Next: OU_COOK_MODE=package ./tools/cook_game.sh"
else
  echo "Unreal Engine was not found at $UE_ROOT."
  echo "Portable rules and cook-pipeline checks ran. No editor build or cook was performed."
  echo "When UE_ROOT points at a licensed 5.4 Linux engine, use tools/cook_game.sh to package."
fi
