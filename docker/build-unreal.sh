#!/bin/sh
set -eu

build_script="${UE_ROOT}/Engine/Build/BatchFiles/Linux/Build.sh"
if [ ! -x "${build_script}" ]; then
    echo "Unreal Engine build script is unavailable: ${build_script}" >&2
    echo "Mount the engine at UE_ROOT_HOST when running this container." >&2
    exit 1
fi

exec "${build_script}" "${UE_TARGET}" "${UE_PLATFORM}" "${UE_CONFIG}" \
    -Project="${PROJECT_FILE}" -WaitMutex -NoHotReloadFromIDE
