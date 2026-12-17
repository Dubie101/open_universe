FROM ubuntu:22.04 AS ue-prereqs

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates=20261130ubuntu0.22.04.1 \
    curl=7.81.0-1ubuntu1.30 \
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
# The engine is NOT baked into the image (Epic's licence forbids redistribution).
# Mount a locally installed/built UE 5.4 at UE_ROOT and run the container.
ENV UE_ROOT=/opt/unreal-engine \
    UE_TARGET=open_universeEditor \
    UE_PLATFORM=Linux \
    UE_CONFIG=Development
CMD ["bash", "-c", "test -x \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" && \"$UE_ROOT/Engine/Build/BatchFiles/Linux/Build.sh\" \"$UE_TARGET\" \"$UE_PLATFORM\" \"$UE_CONFIG\" -Project=/workspace/open_universe.uproject -WaitMutex -NoHotReloadFromIDE"]
