# Origin of these files

| File | Source |
|------|--------|
| `Dockerfile` | ue4-docker **0.0.124** combined Linux Dockerfile (prerequisites → source → builder → minimal). Same content as `Engine/Extras/Containers/Dockerfiles/linux/dev/Dockerfile` in `Dubie101/UnrealEngine`. Adapted defaults: `BASEIMAGE=ubuntu:22.04`, `GIT_REPO=https://github.com/Dubie101/UnrealEngine.git`, `GIT_BRANCH=release`, plus `UE_ROOT` for open_universe cook/bake. |
| `git-credential-helper-secrets.sh` | ue4-docker 0.0.124 `ue4-source/linux/` (= UE Extras `dev/`) |
| `set-changelist.py` | ue4-docker 0.0.124 `ue4-source/linux/` |
| `expand-runtime-args.py` | ue4-docker 0.0.124 `ue4-minimal/linux/` |
| `split-components.py` | ue4-docker 0.0.124 `ue4-minimal/linux/` |
| `print-editor-target.py` | ue4-docker 0.0.124 `ue4-minimal/linux/` |

Upstream: https://github.com/adamrehn/ue4-docker (tag/version 0.0.124).

Do not regenerate against Epic org publish targets. Private bake only — see `../UE_ENGINE_IMAGE.md`.
