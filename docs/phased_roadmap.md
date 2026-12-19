# Open Universe — phased roadmap

This roadmap distinguishes **proposed** work from **implemented** work. A simulation is not a physical experiment. Claims stay proportional to evidence.

## Scope lock (current program)

| Track | Status |
|---|---|
| **A. World twin + real physics** | **Implemented (slice)** — surveyed heightfield twin, Chaos collision, authorize-gated physics probe, base + higher-quality scan-detail layers, shareable community detail packs |
| **B. Research system** | **Implemented (slice)** — portable hypotheses, authorize-gated file + replication note, experiment recipes + method capabilities; not a tech tree |
| **C. Field facilities + PartBuilder modular parts** | **Implemented (thin + in-game assemble + AI builder + UObject STL/OBJ import)** — facility establish, portable PartBuilder commit/establish/mount, session catalog persistence, in-game PartBuilder HUD loop, AI builder pawn FSM; UObject PartBuilder compiled under `Source/open_universe/Asset/` with STL/OBJ triangle import. Cooked socketed actors still later |
| **Both A+B/C integration** | In progress via authorize-before-act (`OULogic`) and Prototype → Established records |

## Phase 0 — Foundations (done)

- Portable `OULogic` survey session: observation / interpretation separation, authorize-before-act, audit.
- Field survey loop with Iona on a 3×3 grid (`OUSurveyGameMode`, `OUSurveyWorld`). Local drop-in rasters are used when present; otherwise the labeled procedural fallback.
- Honest limits documented in `docs/game_avatar_assistant.md`.

## Phase 1 — World twin physics (done, slice)

**Implemented**

- Portable twin math: `Source/open_universe/Logic/OUWorldTwin.*` (observed samples vs simulated contact).
- Survey mesh cooks complex-as-simple Chaos collision matching visible terrain.
- `DeployPhysicsProbe` proposal — human authorization required; Chaos rigid body on the twin mesh.
- Labeled gravity / simulation claims in config, HUD, and speech.

**Not claimed**

- Not GIS ground truth. Not a lab measurement of materials or gravity.
- Not a full digital twin of Earth or a validated sensor product.

**Scan layers (local)**

- Portable `OUScanLayers`: coarse **Base** foundation per measured tile; authorize-gated **Detail** overlay (`ContributeScanDetail`) at strictly higher resolution.
- Base is recorded on observe; detail does not delete the base. Journal / `ou.ListScanLayers` show coverage.
- Portable `OUCommunityPack` (`ou_community_pack_v1`): export local detail (+ base context) under `Saved/CommunityPacks/`; import stages a pack; authorize-gated `MergeCommunityPack` applies overlays locally (`ou.ExportCommunityPack` / `ou.ImportCommunityPack`). Not an online workshop.

## Phase 2 — Research system (done, slice)

**Implemented**

- Portable research records in `Source/open_universe/Logic/OUResearch.*` (Open / Challenged / ReplicationNoted / Withdrawn).
- Authorize-gated `FileResearchHypothesis` and `RecordReplicationNote` in the survey loop.
- Hypotheses link to observation fingerprints; report section keeps observation ≠ interpretation.
- Portable experiment recipes in `Source/open_universe/Logic/OUExperiment.*` with Locked / Available / Completed evaluation.
- Authorize-gated `RunExperimentRecipe` after a successful part mount; awards inspectable **method capability** labels (not tech-tree unlocks).
- Built-in recipes: `recipe.field_instrument_check` → `method.instrument_baseline`; `recipe.site_consistency_pass` → `method.site_consistency` (requires baseline + replication note; chained after a successful baseline run).
- Console `ou.ListRecipes` / `ou.ShowJournal`; HUD field journal (`J`); catalog persistence + start/`ou.LoadSession` restore for runs + capabilities; report section `EXPERIMENT RECIPES`.
- Report readiness requires the research goal (hypothesis decided; if authorized, replication note decided) and, when a mount was authorized, an experiment recipe decision.

**Out of scope until a later slice**

- Full experiment recipe authoring UI, multiplayer replication orchestration, or claiming independent physical replication from in-engine runs alone.

## Phase 3 — Field facilities + PartBuilder (thin playable slice)

**Implemented**

- Portable **Prototype vs Established** lifecycle (`OULifecycle`) including `MakePrototypePart`.
- Authorize-gated `EstablishFieldFacility` (marker + session record).
- Portable PartBuilder core `OUPartRegistry` + authorize-gated `CommitModularPart` (Prototype instrument mount; world marker).
- In-game PartBuilder assemble loop (`OUPartBuilder` + HUD panel): **B** open, **N** begin draft, **M** mesh preset, **O** socket preset, **G** propose commit, **U** clear; `ou.ShowPartBuilder`.
- Player drafts feed `CommitModularPart` when ready; otherwise the loop still falls back to the default instrument-mount draft.
- AI builder characters (`OUBuilderAgent` + `AOUBuilderPawn`): **H** dispatch to current tile, **K** status panel; pawn walks, assembles `part.agent_mount`, queues authorize-gated `CommitModularPart`; `ou.SpawnBuilder` / `ou.ShowBuilderAgent`. Local rules FSM only — not an LLM, never auto-authorizes.
- Authorize-gated `EstablishModularPart` (Prototype → Established for committed parts).
- Authorize-gated `MountPartOnFacility` (socket mount record + world marker).
- Portable catalog persistence `OUSessionPersist` + `Saved/Sessions` / `Saved/Parts` writes; console `ou.SaveSession` / `ou.ListParts` / `ou.ShowProgress`.
- Report readiness requires the part-commit decision and, when authorized, establish (+ mount when a facility was also authorized).

**Later**

- Spawn socketed actors from cooked meshes. UObject PartBuilder now lives in `Source/open_universe/Asset/` and parses STL/OBJ triangles; it does not cook a StaticMesh.
- Optional density volumes + VoxelMeshing for voxel-native prototypes.
- Multi-agent crews, BehaviorTree/AIModule navigation, or autonomous establish/mount chains without human E/X.

## Phase 4 — Prototype → Established lifecycle

**Rules (proposed product rules)**

1. New facilities/parts enter as **Prototype** unless an authorized establish action says otherwise.
2. **Established** means: human-authorized promotion recorded in audit — not “proven true in the physical world.”
3. Observations about a prototype (mesh, sockets, survey placement) stay separate from interpretations (fitness, readiness).
4. Anomaly or failed validation does not auto-delete observations; preserve and challenge per founding principles.

**Implemented (thin hooks)**

- Data model + survey-loop `EstablishFieldFacility` and `EstablishModularPart`.
- Socket mount record `MountPartOnFacility`.
- World markers / session + catalog records — not a full construction sim.

## Phase 5 — Player interactivity (slice)

**Implemented**

- Portable `OUInteract` builds context-sensitive prompts from session hints + tile underfoot.
- Survey HUD interaction strip: authorize/deny key chips when a proposal waits; otherwise focus + next-loop keys.
- Brief feedback toasts after observe / authorize / deny / challenge / catalog save.
- `P` / `PersistSession` saves the catalog (same as `ou.SaveSession`); console `ou.ShowInteract`.

**Not claimed**

- Not a full UMG interaction menu, not radial wheels, not multiplayer presence UX.

## Phase 5b — Field vitals / health (slice)

**Implemented**

- Portable `OUHealth` explorer vitals: HP, fall / anomaly-exposure / chemical-exposure damage, passive environmental ticks, field-kit heal, downed → rescue respawn.
- Fall below the field applies fall damage then rescues to survey start; downed restores a fraction of max HP.
- Stepping onto an unresolved anomaly tile applies a one-shot exposure cost (simulation readiness, not a discovery).
- Basin / low-relief tiles are labeled contaminant-candidate zones: one-shot chemical exposure on entry, plus ongoing chemical-zone passive drain while present.
- Away from an Established facility, a mild field-fatigue passive drain applies; facility tiles clear passive load.
- `Y` / `ou.ApplyFieldKit` heals; Established facility tiles add a labeled rest bonus.
- HUD **FIELD VITALS** bar + ENV line + SESSION line; `ou.ShowVitals`; impaired prompts suggest the field kit.

**Not claimed**

- Not medical truth, not combat scoring, not chemistry/toxicology, not weather science, not a physical experiment, not a full injury/medicine sim.

## Phase 5c — Survey flight / spaceflight slice

**Implemented**

- Portable `OUFlight` craft state: Docked / Ascent / Transit / SurveyOrbit / Descent mode labels driven by altitude bands + vertical velocity.
- Playable `AOUSurveyCraft` vehicle: board/disembark with **L**, WASD thrust, Space/Ctrl vertical, Shift boost. Motion uses SI mass, gravity, quadratic drag, and ISA rotor thrust.
- Propellant budget burns with thrust (including hover) and regenerates when docked.
- ISA **atmosphere density**: higher altitude lowers rotor thrust and raises burn cost; HUD shows ATM %.
- HUD **SURVEY FLIGHT** panel (mode, band, altitude, propellant bar); interaction prompts for board/disembark; `ou.ShowFlight` / `ou.ToggleFlight`.
- Tile observe continues while piloting so aerial passes still feed the survey record.

**Not claimed**

- Not orbital mechanics, not a Kerbal-style space sim, not propellant chemistry, not a certified ISA atmosphere product, not weather science, not a physical experiment.

## Phase 5d — Survey sampling fidelity

**Implemented**

- Portable `OUSampling`: GroundWalk vs AerialSkim platforms, procedural Clear/Overcast/Gusty weather labels, slope/relief noise, multi-pass uncertainty reduction, detail-layer bonus, soft-ground settle on basin/low-relief tiles.
- Observations carry platform / weather / uncertainty / confidence-scale / pass / footprint; interpretations scale confidence from the sampling model.
- Twin contact predictions apply labeled soft-ground settle on contaminant-candidate tiles.
- HUD **SURVEY SAMPLING** line; console `ou.ShowSampling`.

**Not claimed**

- Not a validated sensor product, not GRIB/weather science, not soil science, not a physical experiment.

## Phase 7 — Advanced sim core (STEP 1)

**Implemented (slice)**

- Portable `OUSimCore`: fixed-timestep accumulator (60 Hz), max-substep clamp, priority bands, cadence LOD (`PeriodSteps`), soft µs budget for budget-aware systems, deterministic seed + step fingerprint.
- `AOUSurveyGameMode` pumps the engine from `Tick`; environment passive vitals and AI builder cadence register as sim systems (replacing separate 0.5 s / 0.25 s timers).
- HUD **SIM CORE** line; console `ou.ShowSim`.
- Step plan for subsequent engine work: `docs/sim_engine_steps.md`.

**Not claimed**

- Not a finished simulation game, not validated multi-physics, not GPU compute, not a physical experiment.

## Phase 7b — Deterministic twin integration (STEP 2)

**Implemented (slice)**

- Portable `OUTwinSim` tags twin contact + soft-ground settle with sim step / fingerprint.
- Session audit via `NoteTwinSimContact`; probe settle overlay includes sim step + fp (Chaos Z remains a UE observation).
- Sim systems `twin.contact` (~1 Hz) and `flight.dock_regen` (fixed-step pad regen when docked).

**Not claimed**

- Not Chaos validation, not soil science, not a physical experiment.

## Phase 7c — Spatial interest LOD (STEP 3)

**Implemented (slice)**

- Portable `OUInterest`: Near/Mid/Far bands, stream candidates, mesh-mode labels.
- Sim systems `spatial.interest`, `voxel.stream` (RequestRegion scaled), `mesh.budget` (Background).
- SESSION HUD LOD line.

**Not claimed**

- Not GIS tiling science, not a completed DualContouring/SurfaceNets extract, not a physical experiment.

## Phase 7d — Parallel subsystem batches (STEP 4)

**Implemented (slice)**

- Portable `OUSimBatch` planner + `OUSimCore` Affinity/Lane on system descs.
- Independent env/builder/stream/mesh lanes; GameThread serial for twin/interest/dock (authorize/audit stay off workers).
- Soft-budget parallel wave charging; Insights-style markers in `ou.ShowSim`.

**Not claimed**

- Not a multithreaded runtime, not UE task-graph integration, not a physical experiment.

## Phase 7e — Higher-fidelity field models (STEP 5)

**Implemented (slice)**

- Portable `OUFieldModel`: inspectable sampling/atmosphere/soft-ground knobs.
- Aerial survey modes (ReconSkim / DetailGrid / OrbitStack) + pass bonus into sampling Evaluate.
- SESSION FIELD HUD line; `ou.ShowSampling` includes param table.

**Not claimed**

- Not weather/soil science, not validated sensors, not a physical experiment.

## Phase 7f — Playable presentation + packaging (STEP 6)

**Implemented (slice)**

- Packaged sim telemetry block in `ou.ShowSim` / SESSION status.
- Portable `OUSimPerf` stress envelopes (3×3 / 5×5 / 7×7); `ou.ShowSimPerf`.
- Survey grid clamp raised to 7 for stress (default play remains 3×3).
- Perf notes in `docs/packaging.md`.

**Not claimed**

- Not a platform benchmark guarantee, not a finished product, not a physical experiment.

## Phase 8 — SI physics kernel (first slice)

**Implemented (slice)**

- Portable `OUPhysics`: standard gravity 9.80665 m/s², ISA density, quadratic drag, contact impulse, human walk/jog/jump, 2.50 kg probe, 18 kg survey VTOL.
- Chaos `DefaultGravityZ=-980.665`. Explorer Shift is jog, not unassisted fly.
- HUD **SI PHYSICS**; `ou.ShowPhysics`.

**Not claimed**

- Not a laboratory measurement, not a certified ISA product, not a physical experiment.

## Phase 8b — Soil, local gravity, orbit diagnostics, inertia

**Implemented (slice)**

- 1-D finite-element soil column (8 elements, 2.00 m) with inspectable compacted-fill / soft-clay moduli. Twin contact reports FE settlement under the probe load. Soft-ground 0.18 m remains a sampling label.
- Inverse-square local g, free-air and Bouguer plate diagnostics, circular/escape speed, and Sutton-Graves reentry heating. Survey-orbit bands stay labels; the 18 kg VTOL is not in orbit.
- Rigid-body inertia: aluminium thick-shell probe tensor (Chaos `InertiaTensorScale`) and craft cylinder pitch/yaw tensor.

**Not claimed**

- Not laboratory soil cores, not a certified ISA product, not a physical experiment. Phase 8c adds the 3-D continuum slice, third-body diagnostics, and a flown reentry diagnostic; those later slices stay labeled simulation.

## Phase 8c — 3-D soil, flown reentry, third-body diagnostics, fall KE, 60 Hz craft lock

**Implemented (slice)**

- 3-D continuum hex8 soil patch (6×6×6, 1.20 m × 2.00 m) with isotropic elasticity, depth-stiffened E, and Jacobi-preconditioned CG. Twin contact prefers the 3-D settlement. The 8-element 1-D column remains the inspectable fallback if CG does not converge. Fixture moduli only — not laboratory cores.
- Ballistic probe reentry integrated through ISA, inverse-square g, quadratic drag, and Sutton-Graves heating. Diagnostic trajectory only; the 18 kg survey VTOL cannot fly it.
- Moon/Sun third-body and tide accelerations from labeled mean distances. Pawns still use Earth local g.
- Fall-hazard kinetic energy for the 80 kg explorer. A labeled 20 m survey-field drop maps to the existing 35 readiness cost. Simulation readiness, not injury biomechanics.
- Survey-craft SI integration locked to 60 Hz substeps. CharacterMovement and Chaos stay on the engine tick.

**Not claimed**

- Not laboratory soil cores, not a certified ISA/weather product, not an ephemeris, not a claim the VTOL can fly reentry or lunar trajectories, not UE 5.4 PIE verification, not a physical experiment.

## Phase 8d — Local file ingest, soil/weather samples, CAD import, heightfield extract

**Implemented (slice)**

- Portable `OULocalIngest` reads ESRI ASCII Grid, CSV rasters, and uncompressed single-band TIFF/GeoTIFF. GDAL, NetCDF, GRIB2, HDF5, and BAG are not linked and are not claimed as decoded.
- Survey world uses `Data/survey/` or `Saved/SurveyIngest/` drop-in files when present; otherwise `procedural://` remains the labeled fallback.
- `SoilDataSource` / `WeatherDataSource` feed `OUPhysics` and sampling when local CSV samples exist. Missing files keep fixture soil moduli and ISA / procedural weather labels.
- UObject PartBuilder is compiled in `Source/open_universe/Asset/`. STL and OBJ import store triangles and return false when no geometry is parsed. The playable HUD loop stays portable `OUPartBuilder`.
- Visible survey mesh is built from the heightfield extract of the same elevation samples. Volume rebuild flushes extract. DualContouring is recorded when it produces triangles; the walk mesh stays the heightfield extract.

**Not claimed**

- Not GIS ground truth, not GDAL reprojection, not laboratory cores, not GRIB weather, not cooked CAD assets, not UE 5.4 PIE verification, not a physical experiment.
- Project pin remains Unreal Engine 5.4.

## Phase 6 — Continuous authorize-before-act

All consequential kinds remain behind `OULogic` proposals and single-use tokens:

| Kind (examples) | Phase |
|---|---|
| LoadRegion, PreserveAnomaly, ExportMesh, RebuildVolume, FileFieldReport | Phase 0 |
| DeployPhysicsProbe, ContributeScanDetail | Phase 1 |
| FileResearchHypothesis, RecordReplicationNote, RunExperimentRecipe | Phase 2 |
| EstablishFieldFacility, CommitModularPart, EstablishModularPart, MountPartOnFacility | Phase 3/4 hooks |

Unauthenticated execution paths must refuse and audit.

## Verification

| Check | Meaning |
|---|---|
| `python3 tools/check_game_build.py` | Portable rules + structure; no Unreal cook |
| `python3 tools/check_cook_pipeline.py` | Cook/package wiring (configs, scripts, docs); no RunUAT |
| `./tools/cook_game.sh` with `UE_ROOT` | BuildCookRun → `Packages/` (licensed engine required) |
| UE 5.4 PIE on `/Engine/Maps/Entry` | Playable survey + physics probe (engine verify) |
| UE 5.8.4 checkout | Version skew — do not assume project/engine match |

## Decision test (from README)

Before expanding a phase: Does it expand useful capability? Are observations separated from interpretations? Are claims proportional? Can people inspect, challenge, or leave?
