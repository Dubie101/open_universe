# Baking a Unreal Engine binary image

This repo’s default Docker target (`ue-build`) does **not** include Unreal Engine.
A separate target (`ue-engine`) bakes a **prebuilt Linux engine tree** into the
image for licensed internal use.

## EULA (must read)

- Images that contain **Engine Tools** (Editor, `Build.sh`, engine binaries) must
  **not** be pushed to a **public** container registry.
- Private distribution to other Engine licensees of the **same engine version**
  (private GHCR / private Hub / internal registry) is the intended path.
- Agreeing you hold an Epic license does not by itself authorize a public push.
- See [Unreal Containers — EULA restrictions](https://unrealcontainers.com/docs/obtaining-images/eula-restrictions)
  and the [Unreal Engine EULA](https://www.unrealengine.com/eula).

## Version skew

| Component | Version |
|-----------|---------|
| `open_universe.uproject` `EngineAssociation` | **5.4** |
| `github.com/Dubie101/UnrealEngine` (`release`) | **5.8.4** |

Baking the 5.8.4 checkout into an image does **not** make it a drop-in for a 5.4
project. Prefer a compiled 5.4 Linux tree for `open_universe`, or raise the
project association deliberately after compatibility work.

## What this environment already has

| Item | Status |
|------|--------|
| UnrealEngine source at `/agent/repos/UnrealEngine` | Present (~8.7 G), branch `release` / 5.8.4 |
| `Engine/Binaries/Linux/UnrealEditor` | **Missing** (source-only; Setup not run) |
| GitHub Actions / Cursor secrets for Hub or Epic | **Not present** in this agent environment |
| Full in-agent compile of UnrealEditor | **Not feasible** here (~15 GiB RAM / 4 cores) |

## Bake paths

### A. Local bake from a prebuilt `UE_ROOT` (preferred)

On a machine that already has a **compiled** Linux engine:

```bash
export UE_ROOT=/path/to/UnrealEngine   # must contain Engine/Binaries/Linux/UnrealEditor*
./docker/bake-ue-engine.sh
# optional: TARGET=ue-engine-project ./docker/bake-ue-engine.sh
```

Under the hood this is BuildKit additional context:

```bash
docker buildx build -f docker/Dockerfile --target ue-engine \
  --build-context unreal="${UE_ROOT}" \
  -t openuniverse:ue-engine .
```

### B. CI bake from a private archive (secret-gated)

`Docker Image CI` keeps building `ue-build` on every PR (no engine).

Manual bake: **Actions → Docker Image CI → Run workflow** (`workflow_dispatch`),
job `bake-ue-engine`. It runs only when repository configuration is present.

#### Required GitHub Actions configuration

| Name | Type | Purpose |
|------|------|---------|
| `UE_ENGINE_BAKE_ENABLED` | **Variable** (`vars`) | Set to `true` to allow the bake job |
| `UE_ENGINE_ARCHIVE_URL` | **Secret** | HTTPS URL of a private tarball/zip of a **prebuilt** Linux engine tree (root should contain `Engine/`) |
| `UE_ENGINE_ARCHIVE_AUTH_HEADER` | **Secret** (optional) | e.g. `Authorization: Bearer …` when the archive URL needs auth |

#### Optional publish (private registry only)

**Do not publish to the Unreal / Epic organization** (no `UnrealEngine` / Epic Hub or
GHCR org namespace). If you publish at all, use a **private** registry you control
for open_universe (e.g. your own Hub user/org or `ghcr.io/<your-account>`).

| Name | Type | Purpose |
|------|------|---------|
| `UE_ENGINE_PUBLISH` | **Variable** | Set to `true` to push after bake |
| `DOCKER_USER` | **Variable** | Registry username for **your** private namespace (not Unreal/Epic) |
| `DOCKER_PAT` | **Secret** | Registry token with write access to a **private** repo/package |
| `DOCKER_REGISTRY` | **Variable** (optional) | Default `docker.io`; use `ghcr.io` for GitHub Container Registry |
| `DOCKER_IMAGE` | **Variable** (optional) | Default `${DOCKER_USER}/openuniverse-ue-engine` — **must be private** |

If bake is enabled but archive/publish secrets are missing, the job **fails with a
blocker message** listing exactly what to add. Credentials are never invented.

### C. Compile-from-source inside CI / this agent (not automatic)

Compiling UnrealEditor Linux from the 8.7 G source tree needs Setup/GitDependencies
bandwidth, tens of GB disk during build, and far more RAM than GitHub-hosted
runners or this cloud agent provide. Do not expect path D to succeed on
`ubuntu-latest`.

Use a **self-hosted** high-memory runner or build the engine on a workstation,
then use path A, B, or D.

### D. From-source Installed Build (ue4-docker combined Dockerfile)

`docker/ue-engine-source/` holds the **ue4-docker 0.0.124** combined Dockerfile
(prerequisites → source → builder → minimal Installed Build Linux) plus the
required helper scripts. Defaults clone **`https://github.com/Dubie101/UnrealEngine.git`**
branch **`release`** (override with `GIT_REPO` / `GIT_BRANCH`).

```bash
# Workstation / self-hosted builder with large RAM+disk + Docker Buildx
./docker/bake-ue-engine-from-source.sh
# optional overrides:
#   GIT_REPO=… GIT_BRANCH=… TAG=ou:ue-engine-source BASEIMAGE=ubuntu:22.04
# private git remote only — do not invent tokens; set UE_GIT_USERNAME / UE_GIT_PASSWORD
#   or UE_GIT_USERNAME_FILE / UE_GIT_PASSWORD_FILE
```

Resulting image layout: `UE_ROOT=/home/ue4/UnrealEngine` (Installed Build). Keep
it **private**. After a successful build you can also point path A’s
`bake-ue-engine.sh` at an extracted tree if you want the `/opt/unreal-engine`
project bake layout.

#### CI (secret-gated `workflow_dispatch`)

`Docker Image CI` input `bake_ue_engine_from_source=true` runs job
`bake-ue-engine-from-source` only when configuration is present. It never runs on
PR push. GitHub-hosted runners are expected to be **too small**; prefer
self-hosted.

| Name | Type | Purpose |
|------|------|---------|
| `UE_ENGINE_SOURCE_BAKE_ENABLED` | **Variable** | Set to `true` to allow the from-source bake job |
| `UE_GIT_USERNAME` | **Secret** (optional for public remotes) | BuildKit `username` secret for git clone |
| `UE_GIT_PASSWORD` | **Secret** (optional for public remotes) | BuildKit `password` secret for git clone |
| `UE_ENGINE_GIT_REPO` | **Variable** (optional) | Override default Dubie101/UnrealEngine URL |
| `UE_ENGINE_GIT_BRANCH` | **Variable** (optional) | Override default `release` |

Optional publish uses the same private-registry rules as path B (`UE_ENGINE_PUBLISH`,
`DOCKER_USER`, `DOCKER_PAT`, …) and still **refuses Unreal/Epic org namespaces**.
Credentials are never invented; missing config fails with a blocker list.

Helper scripts provenance: `docker/ue-engine-source/ORIGIN.md`.

## Compose

Default compose still mounts `UE_ROOT_HOST` into `ue-build`.

Optional bake-oriented service (image must already exist):

```bash
docker compose -f docker/docker-compose.yml --profile baked run --rm open-universe-baked
```

From-source Installed Build image (path D):

```bash
OU_UE_ENGINE_SOURCE_IMAGE=ou:ue-engine-source \
  docker compose -f docker/docker-compose.yml --profile engine-source run --rm open-universe-engine-source
# cook against that image:
OU_UE_ENGINE_IMAGE=ou:ue-engine-source OU_UE_ROOT=/home/ue4/UnrealEngine \
  docker compose -f docker/docker-compose.yml --profile cook-baked run --rm open-universe-cook-baked
```

Cook/package (RunUAT) with a mounted or baked engine — see `docs/packaging.md`:

```bash
docker compose -f docker/docker-compose.yml --profile cook run --rm open-universe-cook
docker compose -f docker/docker-compose.yml --profile cook-baked run --rm open-universe-cook-baked
```
