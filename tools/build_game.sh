#!/usr/bin/env bash
# Run portable survey checks, then compile the editor target only if Unreal is present.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
python3 "$ROOT/tools/check_game_build.py"

UE_ROOT="${UE_ROOT:-/opt/unreal-engine}"
BUILD="$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh"
if [[ -x "$BUILD" ]]; then
  echo "Compiling open_universeEditor with $BUILD"
  "$BUILD" open_universeEditor Linux Development -Project="$ROOT/open_universe.uproject" -WaitMutex
  echo "Editor compile finished. This script does not cook or package."
else
  echo "Unreal Engine was not found at $UE_ROOT."
  echo "Portable rules tests ran. No editor build or cook was performed."
fi
