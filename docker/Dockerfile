FROM ubuntu:22.04 AS ue-prereqs

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates=20230311ubuntu0.22.04.1 \
    curl=7.81.0-1ubuntu1.20 \
    git=1:2.34.1-1ubuntu1.12 \
    unzip=6.0-26ubuntu3.2 \
    zip=3.0-12build2 \
    python3=3.10.6-1~22.04.1 \
    python3-pip=22.0.2+dfsg-1ubuntu0.5 \
    clang=1:14.0-55~exp2 \
    lld=1:14.0-55~exp2 \
    cmake=3.22.1-1ubuntu1.22.04.2 \
    ninja-build=1.10.1-1 \
    mono-complete=6.8.0.105+dfsg-3.2 \
    dos2unix=7.4.2-2 \
    jq=1.6-2.1ubuntu3 \
    && rm -rf /var/lib/apt/lists/*

FROM ue-prereqs AS project-deps
WORKDIR /workspace
COPY . /workspace
RUN python3 -m pip install --no-cache-dir --upgrade pip==24.3.1

FROM project-deps AS ue-build
ARG UE_ROOT=/opt/unreal-engine
ARG UE_TARGET=open_universeEditor
ARG UE_PLATFORM=Linux
ARG UE_CONFIG=Development
ARG BUILD_UID=1000
ARG BUILD_GID=1000
ENV UE_ROOT="${UE_ROOT}" \
    UE_TARGET="${UE_TARGET}" \
    UE_PLATFORM="${UE_PLATFORM}" \
    UE_CONFIG="${UE_CONFIG}" \
    PROJECT_FILE=/workspace/open_universe.uproject
RUN test "${BUILD_UID}" -gt 0 && test "${BUILD_GID}" -gt 0 \
    && groupadd --gid "${BUILD_GID}" builder \
    && useradd --uid "${BUILD_UID}" --gid "${BUILD_GID}" --create-home --shell /usr/sbin/nologin builder \
    && chown -R builder:builder /workspace
COPY docker/build-unreal.sh /usr/local/bin/build-unreal.sh
RUN chmod 0755 /usr/local/bin/build-unreal.sh
USER builder
ENTRYPOINT ["/usr/local/bin/build-unreal.sh"]
