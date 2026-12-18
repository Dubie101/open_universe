# Cooking and packaging Open Universe

This document connects the survey game systems (modules, configs, Docker, CI) into a single cook/package path for a playable build.

## What “cook” means here

| Step | Script | Needs Unreal? | Output |
|------|--------|---------------|--------|
| Portable rules + structure | `python3 tools/check_game_build.py` | No | Pass/fail only |
| Cook pipeline structure | `python3 tools/check_cook_pipeline.py` | No | Pass/fail only |
| Editor compile | `tools/build_game.sh` | Yes (`UE_ROOT`) | Editor binaries under `Binaries/` |
| Cook / stage / package | `tools/cook_game.sh` | Yes (`UE_ROOT` + RunUAT) | `Packages/` archive |

A machine without Unreal can validate that the cook path is wired. It cannot produce a playable package.

## Playable map and game mode

The project has no custom `.umap` under `Content/`. Runtime systems spawn the survey field on the engine entry map:

| Setting | Value |
|---------|-------|
| `GameDefaultMap` / `EditorStartupMap` | `/Engine/Maps/Entry` |
| `GlobalDefaultGameMode` | `/Script/open_universe.OUSurveyGameMode` |
| Packaging `MapsToCook` | `/Engine/Maps/Entry` |

`Content/.gitkeep` keeps an empty `Content/` tree so Unreal project discovery and staging have a project content root.

## Prerequisites (licensed engine)

1. Hold an Epic Unreal Engine license for the engine version you use.
2. Install or compile a **Linux** engine tree that matches `open_universe.uproject` `EngineAssociation` (**5.4** today).
3. Point `UE_ROOT` at that tree. It must contain `Engine/Build/BatchFiles/RunUAT.sh`.

The workspace checkout `Dubie101/UnrealEngine` on branch `release` may be a newer source tree (version skew). Do not assume it cooks this 5.4 project without deliberate association work.

**Do not invent Epic credentials.** CI bake of Engine Tools images is secret-gated; see `docker/UE_ENGINE_IMAGE.md` (paths A–D: prebuilt `UE_ROOT`, `UE_ENGINE_ARCHIVE_URL` archive bake, and optional from-source ue4-docker Dockerfile under `docker/ue-engine-source/`). This repo never embeds Hub passwords or Epic tokens.

## Local package (recommended)

```bash
export UE_ROOT=/path/to/UE_5.4   # compiled Linux engine
./tools/cook_game.sh
```

Defaults:

| Env | Default | Meaning |
|-----|---------|---------|
| `UE_ROOT` | `/opt/unreal-engine` | Engine root |
| `UE_PLATFORM` | `Linux` | Cook/package platform |
| `UE_CONFIG` | `Development` | Client/server config |
| `OU_COOK_MODE` | `package` | `cook` \| `cookstage` \| `package` |
| `OU_COOK_MAP` | `/Engine/Maps/Entry` | Map passed to BuildCookRun |
| `OU_ARCHIVE_DIR` | `<repo>/Packages` | Archive directory for `package` mode |

Modes:

- `cook` — cook only (`-skipbuild`; use after an editor/game compile)
- `cookstage` — cook + stage + pak
- `package` — build game target + cook + stage + pak + archive

Without `UE_ROOT` / RunUAT, `cook_game.sh` still runs portable checks and exits 0 with a clear “no cook performed” message (same honesty pattern as `build_game.sh`).

## Docker

Default image target `ue-build` does **not** bake the engine. Mount a licensed install:

```bash
export UE_ROOT_HOST=/path/to/UE_5.4
docker compose -f docker/docker-compose.yml run --rm open-universe-builder
```

Cook/package via the cook service:

```bash
export UE_ROOT_HOST=/path/to/UE_5.4
docker compose -f docker/docker-compose.yml --profile cook run --rm open-universe-cook
```

Optional baked image (private / licensee-only Engine Tools):

```bash
# after docker/bake-ue-engine.sh or secret-gated CI bake
docker compose -f docker/docker-compose.yml --profile baked run --rm open-universe-baked
docker compose -f docker/docker-compose.yml --profile cook-baked run --rm open-universe-cook-baked
```

## Config glue

| File | Role in cook |
|------|----------------|
| `Config/DefaultEngine.ini` | Default maps + `OUSurveyGameMode` |
| `Config/DefaultGame.ini` | `ProjectPackagingSettings` (map list, pak, `Packages` staging) |
| `Config/DefaultInput.ini` | Survey input bindings cooked into the build |
| `Source/open_universe.Target.cs` | **Game** target used by packaging |
| `Source/open_universeEditor.Target.cs` | Editor compile / PIE |
| `open_universe.uproject` | Modules + ProceduralMeshComponent |

Packaging settings live under `[/Script/UnrealEd.ProjectPackagingSettings]` in `DefaultGame.ini`. Staging/archive output is gitignored under `Packages/`.

## CI

`ci-smoke` runs:

1. `tools/check_unreal_baseline.py`
2. `tools/check_comment_map_sync.py`
3. `tools/check_game_build.py`
4. `tools/check_cook_pipeline.py`

It does **not** run RunUAT. GitHub-hosted runners have no licensed UE binary and no Epic credentials in this project by design.

## Sim telemetry in packaged builds (STEP 6)

Playable packages keep sim telemetry available without editor-only gates:

| Surface | What you get |
|---------|----------------|
| HUD **SIM CORE** | Step / time / batch / fingerprint (skipped only when the interact strip overlaps) |
| `ou.ShowSim` | Full sim status + **PACKAGED SIM TELEMETRY** block |
| `ou.ShowSimPerf` | Portable stress envelopes (3×3 play; 5×5 / 7×7 under soft budget) |
| SESSION status | Same HUD lines including LOD / FIELD / twin |

Default survey grid remains **3×3**. World clamp allows up to **7×7** for stress. Envelopes are portable harness labels (`OUSimPerf`) — not a platform FPS/GPU guarantee.

## Honest limits

- Portable success ≠ a cooked game.
- Chaos world-twin contact in the survey remains a simulation, not a physical experiment.
- Perf envelopes are soft-budget labels, not hardware benchmarks.
- Engine Tools container images must stay private (EULA). See `docker/UE_ENGINE_IMAGE.md`.
