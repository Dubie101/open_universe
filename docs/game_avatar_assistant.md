# Field survey and Iona

This is a single-player field survey on the existing voxel ingest and tile APIs. Iona is a local rules assistant. She is not a networked model, not a scientific authority, and not able to take a consequential action unless the player authorizes that exact proposal.

## Play

Open the project in Unreal Engine 5.4 and play the default map (`/Engine/Maps/Entry`). The game mode is `OUSurveyGameMode`. There is no project Content map; the survey is built at runtime from a 3 by 3 grid. If `Data/survey/elevation.asc` (or `.csv` / uncompressed `.tif`) is present, `OULocalIngest` reads that local file. Otherwise elevation stays the labeled `procedural://survey/elevation` fallback.

| Input | Action |
|---|---|
| WASD or arrows | Move |
| Mouse | Look |
| Left Shift, hold | Shift jog on foot. Boost while piloting the survey craft. |
| Space | Jump on foot. Ascend while piloting the craft. |
| Left Ctrl | Descend while piloting the craft. |
| E | Authorize the pending proposal |
| X | Deny the pending proposal |
| F | Ask Iona about the current record |
| C | Challenge the current interpretation. Samples stay. |
| V | Dismiss or recall Iona |
| T | Show or hide the audit tail |
| J | Show or hide the field journal (facilities / hypotheses / parts / recipes) |
| R | Ask for a field report proposal |
| P | Save the survey catalog under `Saved/Sessions/` (and committed parts under `Saved/Parts/`) |
| Y | Apply a field-kit heal (bonus on an Established facility tile) |
| L | Board or disembark the survey craft (must be near the pad to board; near surface band to disembark) |
| H | Dispatch an AI builder pawn (Field Tech) to the current tile — walks, assembles a PartBuilder draft, queues CommitModularPart for E/X |
| K | Show or hide the AI builder status panel |
| Console `ou.Challenge <reason>` | Challenge with custom text |
| Console `ou.RunRulesDemo` | Run the portable rules demo. Does not change the live survey. |
| Console `ou.SaveSession` | Same as P — write the survey catalog under `Saved/Sessions/` and committed parts under `Saved/Parts/` |
| Console `ou.LoadSession` | Restore the newest catalog under `Saved/Sessions/` into the live session |
| Console `ou.ShowProgress` | Print lifecycle / progress status to the log |
| Console `ou.ShowInteract` | Print the context-sensitive interaction prompt (focus tile, keys, feedback) |
| Console `ou.ShowVitals` | Print explorer field-vitals (HP / status / last hazard) |
| Console `ou.ApplyFieldKit` | Same as Y — apply a field-kit heal |
| Console `ou.ShowFlight` | Print survey-craft flight status (mode / band / propellant / atmosphere) |
| Console `ou.ToggleFlight` | Same as L — board or disembark the survey craft |
| Console `ou.ShowSampling` | Print survey sampling fidelity (platform / weather / uncertainty) |
| Console `ou.ShowSim` | Print portable sim-core status (fixed step / cadence / fingerprint) |
| Console `ou.ShowPhysics` | Print SI physics kernel status (gravity / ISA / soil / orbit / reentry / inertia / probe / craft) |
| Console `ou.ShowJournal` | Print the field journal to the log |
| Console `ou.ListParts` | List committed modular parts and socket mounts |
| Console `ou.ListRecipes` | List experiment recipes, runs, and method capabilities |
| Console `ou.ShowPartBuilder` | Toggle the in-game PartBuilder panel and print draft status |
| Console `ou.ShowBuilderAgent` | Toggle the AI builder status panel and print agent FSM status |
| Console `ou.SpawnBuilder` | Spawn/dispatch an AI builder pawn to the current tile (same as H) |
| Console `ou.ListScanLayers` | List base-layer tiles and higher-quality detail overlays |
| Console `ou.ExportCommunityPack` | Write a shareable scan-detail pack under `Saved/CommunityPacks/` |
| Console `ou.ImportCommunityPack` | Stage the newest pack under `Saved/CommunityPacks/` for authorize-gated merge |

The bottom HUD is a context-sensitive **interaction prompt**, not a static key dump. When a proposal is waiting, it highlights **E authorize** / **X deny**. Otherwise it shows the tile underfoot and the next useful keys (ask, report, journal, save). Short feedback toasts appear after observe / authorize / deny / challenge / save. Prompts guide input; they are not a score and not physical validation.

Falling below the field applies simulated fall damage, then returns the explorer to the survey start. If vitals reach zero the explorer is **downed** and rescued with partial readiness restored. Unresolved anomaly tiles apply a small one-shot exposure cost when first stepped on. Basin and low-relief tiles are labeled **contaminant-candidate** zones: entering applies a one-shot chemical exposure cost, and remaining there applies an ongoing passive readiness drain. Surveying away from an Established facility applies a milder field-fatigue drain; facility tiles clear passive load. Press **Y** (or `ou.ApplyFieldKit`) for a field kit; standing on an Established facility tile adds a labeled rest bonus. The HUD **FIELD VITALS** bar tracks readiness and shows the active environment. This is playable simulation readiness — not medical truth, not chemistry or toxicology, not combat scoring, and not a physical experiment.

On foot the explorer walks at a preferred gait of **1.40 m/s**, jogs at **3.20 m/s** while Shift is held, and jumps from a **0.40 m** recreational hop. Unassisted flight is not available; aerial work uses the survey craft.

A **survey craft** parks near the start pad. Press **L** (or `ou.ToggleFlight`) when nearby to board. While piloting: WASD thrust, Space/Ctrl vertical, Shift boost. The craft is an **18 kg** survey VTOL with Earth gravity, quadratic drag, ISA air density, and altitude-hold hover while propellant remains. Climb through Ascent → Transit → SurveyOrbit altitude bands for an aerial pass over the grid; tile observe still runs from craft position. Descend near the surface band and press **L** again to disembark. ISA **atmosphere** density reduces rotor thrust and raises propellant burn at altitude (HUD ATM %). Bands and propellant stay survey labels — not orbital mechanics, not a certified ISA product, not chemistry, and not a space sim.

The portable **OUPhysics** kernel publishes standard gravity **9.80665 m/s²**, inverse-square local g, ISA layers through 86 km, quadratic drag, Coulomb contact, a 1-D finite-element soil column, a 3-D hex8 continuum soil patch with 1-D fallback, orbital diagnostics, Moon/Sun third-body diagnostics, a flown Sutton-Graves reentry trajectory, probe/craft inertia tensors, fall kinetic energy, and a 60 Hz craft integrator. Chaos `DefaultGravityZ` is **−980.665 cm/s²**. The authorized probe is a **2.50 kg**, **0.10 m** radius aluminium shell with sphere drag, compacted-soil restitution/friction, and a thick-shell inertia tensor. Twin contact reports 3-D FE soil settlement under the probe load; the **0.18 m** soft-ground value stays a sampling label. Survey-orbit bands remain altitude labels — circular speed near Earth is about **7.9 km/s**, and the 18 kg VTOL does not reach it. Moon/Sun tides and the flown reentry path are diagnostics; the VTOL still flies with Earth local g. Falling 20 m below the field maps explorer kinetic energy onto the labeled 35 readiness cost. HUD **SI PHYSICS** and `ou.ShowPhysics` print the inspectable numbers. This is labeled simulation physics, not a laboratory measurement.

Each tile observe runs a **sampling fidelity** model (`OUSampling`): ground walk vs aerial skim, procedural weather labels (Clear / Overcast / Gusty), slope/relief noise, multi-pass uncertainty reduction, and optional detail-layer bonus. Estimated uncertainty and a confidence scale attach to the observation; interpretations use that scale. Basin / low-relief tiles also get a soft-ground settle label on twin contact. The HUD **SURVEY SAMPLING** line and `ou.ShowSampling` show the last quality. This is a labeled simulation model — not a validated sensor and not weather science.

A portable **sim core** (`OUSimCore`, STEP 1) pumps a fixed 60 Hz timestep from the game mode tick. Environment passive vitals and the AI builder cadence run as registered systems with period LOD and a soft frame budget. The HUD **SIM CORE** line and `ou.ShowSim` show step index, sim time, and an inspectable fingerprint. STEP 2 (`OUTwinSim`) keys twin contact / soft-ground settle labels and probe settle notes to that sim clock, and regenerates docked craft propellant on fixed steps. STEP 3 (`OUInterest`) classifies Near/Mid/Far tiles from explorer or craft focus, streams voxel regions at coarser resolution for Mid, and labels DualContouring / SurfaceNets / Deferred mesh work under the soft budget. STEP 4 (`OUSimBatch`) partitions Independent lanes (env / builder / stream / mesh) into worker-friendly waves while authorize-before-act, audit, and twin stay GameThread-serial; parallel width models soft-budget charges and Insights-style markers — not a multithreaded runtime claim. STEP 5 (`OUFieldModel`) exposes inspectable sampling/atmosphere/soft-ground parameters and multi-pass aerial survey modes keyed to sim time and craft band (still procedural fixtures). STEP 6 (`OUSimPerf`) keeps sim telemetry available in packaged builds (`ou.ShowSim`) and documents portable stress envelopes for 3×3 / 5×5 / 7×7 grids (`ou.ShowSimPerf`) — not a platform benchmark claim. This is an optimized scheduler foundation — not a finished simulation game and not a physical experiment. Later steps are listed in `docs/sim_engine_steps.md` and `docs/packaging.md`.

Walking a measured tile records a coarse **base-layer** map sample for that tile. After the first measured tile, Iona proposes deploying a Chaos physics probe onto the surveyed world twin. Authorize with E to drop a rigid-body sphere onto the collision mesh cooked from the same elevation triangles you walk on. Observed heights stay separate from simulated contact predictions. Soft-ground settle on contaminant-candidate tiles is a twin label, not soil science. This is Unreal Chaos game physics, not a physical experiment.

After the physics-probe decision, Iona may propose **ContributeScanDetail**: an authorize-gated higher-quality overlay on the base layer for a tile. The base stays on record; detail refines it. This is a local survey twin record, not GIS ground truth.

Share detail overlays as files: `ou.ExportCommunityPack` writes `Saved/CommunityPacks/pack_*.json` (`ou_community_pack_v1`). Another session can `ou.ImportCommunityPack` to stage the newest pack; Iona proposes **MergeCommunityPack**, and E authorize-merges overlays locally (existing local detail is not overwritten). This is file export/import only — not an online workshop, not multiplayer sync, and not GIS ground truth.

After the physics-probe decision, Iona may propose **EstablishFieldFacility**: a thin Prototype → Established lifecycle record. Authorizing places a labeled staging-pad marker from engine basic shapes and records the facility as Established in the session. That label is an authorized survey claim, not PartBuilder construction and not physical validation.

After the facility decision, Iona may propose **FileResearchHypothesis** (interpretation linked to an observation fingerprint), then **CommitModularPart** (portable PartBuilder Prototype instrument mount), then **EstablishModularPart** (Prototype → Established), then **RecordReplicationNote** if the hypothesis was authorized, then **MountPartOnFacility** when both the facility and part were authorized Established, then **RunExperimentRecipe** (field instrument baseline → optional site consistency when that recipe unlocks). Press **J** for the field journal. Press **B** for the in-game PartBuilder: **N** begin a draft at the current tile, **M** cycle mesh presets, **O** add socket presets, **G** propose an authorize-gated commit, **U** clear the draft (`ou.ShowPartBuilder` dumps the same panel). Press **H** to dispatch an AI-controlled Field Tech pawn that walks to the current tile, assembles a Prototype draft (`part.agent_mount`), and queues CommitModularPart for your **E/X** authorization (`K` / `ou.ShowBuilderAgent` status; `ou.SpawnBuilder` same as H). The builder is a local rules FSM — not an LLM and never auto-authorizes. A ready player or AI-builder draft is what gets committed; otherwise CommitModularPart still uses the default instrument-mount draft. On start, the newest `Saved/Sessions/catalog_*.json` is restored when present (`ou.LoadSession` does the same). Successful catalog-changing executes also write `Saved/Sessions/catalog_<session>.json` and `Saved/Parts/*.json`. None of these are discoveries, tech unlocks, or independent lab replication. See `docs/phased_roadmap.md`.

## What Iona will and will not do

- Observations and interpretations are separate lines. A missing sample is reported as missing. It is not turned into a zero.
- Confidence from these procedural samples is capped. A precise-looking number is not a validated result.
- Anomaly text says "Unresolved anomaly candidate" and "not a discovery."
- The far-corner tile is a labeled calibration spike. It is a harness artifact, not a field measurement.
- Load, preserve, export, rebuild, and report proposals do nothing until E authorizes that proposal. X denies it. Tokens are single-use.
- Dismiss stops speech and new proposals. The record continues. Recall brings her back.
- Challenge lowers display confidence only. The original interpretation and samples stay.
- Audit lines are appended under `Saved/Audit/iona_<session>.jsonl`.
- An authorized report is written under `Saved/Reports/`. A failed write can be requested again.
- An authorized mesh export is written under `Saved/SurveyExports/` with RealityScan-style metadata. A calibration export also tries to write a harness note beside the mesh.

## Honest limits

Implemented:

- Portable rules engine in `Source/open_universe/Logic/`, shared by the game and by `tools/test_survey_session.cpp`.
- Portable world-twin heightfield helpers in `Source/open_universe/Logic/OUWorldTwin.*` (observed samples vs simulated contact).
- Third-person explorer, generated terrain mesh with complex-as-simple Chaos collision, minimap, canvas HUD, and a local avatar built from engine shapes.
- Portable interaction prompts (`OUInteract`) with context-sensitive HUD affordances, underfoot focus line, authorize key chips, and outcome feedback toasts; `P` saves the catalog; `ou.ShowInteract` dumps the prompt.
- Portable field vitals (`OUHealth`): fall / anomaly / chemical exposure, passive chemical-zone + field-fatigue ticks, field-kit heal (**Y** / `ou.ApplyFieldKit`), downed → rescue respawn; HUD vitals + ENV line; `ou.ShowVitals`. Simulation readiness only — not chemistry.
- Portable survey flight (`OUFlight` + `AOUSurveyCraft`): board/disembark (**L** / `ou.ToggleFlight`), altitude-band modes, propellant budget, atmosphere density → thrust/burn, HUD flight panel, `ou.ShowFlight`. Thin transit slice — not orbital mechanics.
- Portable survey sampling (`OUSampling`): platform / weather / uncertainty / multi-pass / soft-ground; wires into observe confidence; HUD **SURVEY SAMPLING**; `ou.ShowSampling`.
- Authorized Chaos physics probe deploy onto the surveyed twin mesh (`DeployPhysicsProbe`).
- Portable base + detail scan layers (`OUScanLayers`) with authorize-gated `ContributeScanDetail` and `ou.ListScanLayers`.
- Portable community scan-detail packs (`OUCommunityPack`) with `ou.ExportCommunityPack` / `ou.ImportCommunityPack` and authorize-gated `MergeCommunityPack`.
- Portable Prototype vs Established facility lifecycle (`OULifecycle`) and authorize-gated `EstablishFieldFacility` (engine-shape marker + session record).
- Portable research hypotheses (`OUResearch`) with authorize-gated `FileResearchHypothesis` and `RecordReplicationNote`.
- Portable experiment recipes (`OUExperiment`) with authorize-gated `RunExperimentRecipe`, method capability labels, recipe chaining, and `ou.ListRecipes`.
- Field journal HUD/console (`J` / `ou.ShowJournal`) summarizing facilities, hypotheses, parts, mounts, and recipes as records.
- Portable PartBuilder registry (`OUPartRegistry`) with authorize-gated `CommitModularPart`, `EstablishModularPart`, and `MountPartOnFacility` (Prototype → Established + socket mount; world markers).
- In-game PartBuilder assemble HUD (`OUPartBuilder` + **B** panel): mesh/socket presets, draft validation, propose → E/X authorize-gated commit; not cooked asset packs.
- Compiled UObject PartBuilder (`Source/open_universe/Asset/`): STL/OBJ triangle import. Success requires parsed geometry. Not a cooked StaticMesh.
- AI builder characters (`OUBuilderAgent` + `AOUBuilderPawn`): **H** dispatch / **K** status; walk → assemble → authorize-gated commit contribution; local FSM only.
- Portable session catalog persistence (`OUSessionPersist`) with auto-write, start restore, `ou.SaveSession`, and `ou.LoadSession` (includes experiment runs + capabilities).
- Volume load and rebuild calls into the existing voxel volume API. Rebuild flushes extract and rebuilds the visible mesh from the heightfield extract.
- Portable local ingest (`OULocalIngest`) for ASCII/CSV/uncompressed TIFF drop-ins under `Data/survey/`.

Not implemented, and not claimed:

- No medical simulation, combat system, or claim that field vitals equal physical health measurements.
- No certified ISA atmosphere product, no ephemeris, and no claim that survey-orbit bands equal real spaceflight. Orbital speed, Moon/Sun tides, and the flown Sutton-Graves reentry path are kernel diagnostics. The 18 kg VTOL cannot fly those trajectories.
- No laboratory soil cores, and no claim that Chaos contact equals a laboratory drop test. The 3-D continuum patch and the 1-D column use inspectable fixture moduli unless a local soil CSV sample is present. A CSV sample is still not a laboratory core.
- No validated sensor product, GRIB weather science, or laboratory soil-science model behind sampling / soft-ground labels. A local weather CSV sample can replace the procedural weather label; it is not GRIB.
- No tech tree, no silent unlock flags, and no claim that in-engine recipe runs or replication notes equal independent physical replication.
- No cooked socketed actors from imported geometry. STL/OBJ import stores triangles; it does not cook a StaticMesh.
- No LLM-driven builders, BehaviorTree/AIModule navigation, or auto-authorize of establish/mount chains.
- No full experiment recipe authoring UI. Catalog restore does not rewrite tile observations already walked this session.
- No large language model, no network call, and no account or personal-data collection. The assistant does not ask for a callsign.
- No validated sensor. Elevation and satellite tiles use local drop-in files when present, otherwise the labeled procedural ingest fallback. File ingest applies `VerticalScale`. The procedural path still clamps `VerticalScale` below 1, so the 0.25 survey setting does not reduce procedural amplitude below the clamp.
- The visible terrain is a centimeter mesh of the heightfield extract, shifted so the lowest sample sits near the ground. Spoken heights stay in the original sample meters.
- World-twin Chaos contact is a simulation against that surveyed mesh. It is not GIS ground truth and not a lab measurement of gravity or materials.
- `RequestRegion` asks sources to load and then flushes extract into chunk meshes. The walk surface remains the heightfield extract of the surveyed elevation samples.
- Rebuild flushes dirty-chunk extract and rebuilds the visible heightfield extract mesh. DualContouring is recorded when it produces triangles; it does not replace the walk mesh.
- This repository does not contain a cooked or packaged game. A machine without Unreal Engine 5.4 can run the rules tests only.

## Checks without Unreal

```bash
python3 tools/check_game_build.py
```

That compiles and runs the portable rules tests. It does not cook a map.

If Unreal is installed, `tools/build_game.sh` runs those checks and then the Linux editor compile when `UE_ROOT` points at an engine. A missing engine is reported. It is not reported as a successful cook.

To cook and package a playable Linux build (game target + `/Engine/Maps/Entry`), use `tools/cook_game.sh` with the same `UE_ROOT`. See `docs/packaging.md`. Portable CI validates cook wiring via `tools/check_cook_pipeline.py` without RunUAT.
