# Advanced simulation engine — step plan

Honest progress rule: a roadmap is not an accomplishment. This document sequences work toward a high-fidelity, high-performance survey simulation. This is not a finished product; no step claims otherwise.

## STEP 1 — Portable sim core

**Status: implemented (slice)** — merged `#30`

Highest-leverage foundation that compounds systems already on `main` (world twin, health, flight, sampling, builder):

| Capability | What it does |
|---|---|
| Fixed-timestep accumulator | Deterministic `OUSimCore::Engine` at 60 Hz with catch-up clamp |
| Cadence LOD | Subsystems register `PeriodSteps` (env 30, builder 15) instead of ad-hoc timers |
| Soft frame budget | Background/budget-aware systems skip when soft µs budget is spent |
| Inspectable fingerprint | Step index + system identity mix for replay/audit labels |
| GameMode pump | Single `Tick` → `Pump(DeltaSeconds)` replaces dual env/builder timers |

**Not claimed:** finished sim game, validated multi-physics, GPU compute, or independent lab truth.

Play/check: HUD **SIM CORE** line; console `ou.ShowSim`; `python3 tools/check_game_build.py`.

## STEP 2 — Deterministic twin integration

**Status: implemented (slice)**

| Capability | What it does |
|---|---|
| `OUTwinSim` | Tags twin contact predictions with sim step / time / fingerprint |
| Soft-ground settle | Settle meters still from `OUSampling`; audit/HUD labels keyed to sim clock |
| Probe settle label | Chaos settle Z stays a UE observation; overlay includes sim step + fp |
| Audit | `NoteTwinSimContact` writes non-consequential twin_sim audit with fingerprint |
| Docked regen | `flight.dock_regen` runs `OUFlight::TickFlight` on fixed dt when not piloting |

**Not claimed:** Chaos validation, soil science, finished product, physical experiment.

Play/check: SESSION twin hud line; probe label after settle; `python3 tools/check_game_build.py`.

## STEP 3 — Spatial interest + voxel streaming LOD

**Status: implemented (slice)**

| Capability | What it does |
|---|---|
| `OUInterest` | Chebyshev Near/Mid/Far bands from explorer or craft focus tile |
| Cadence map | Near→High/15, Mid→Normal/30, Far→Background/120 (+ resolution scales) |
| `voxel.stream` | Budget-aware Background: `RequestRegion` at interest-scaled resolution |
| `mesh.budget` | Labels DualContouring / SurfaceNets / Deferred job counts (Background). Visible walk mesh is the heightfield extract |
| HUD | SESSION LOD line (`N/M/F` + stream count) |

**Not claimed:** GIS tiling science, completed mesh extract, finished product, physical experiment.

## STEP 4 — Parallel subsystem batches

**Status: implemented (slice)**

| Capability | What it does |
|---|---|
| `OUSimBatch` | Plans GameThread serial waves + Independent lane waves per priority |
| Affinity / Lane | `env` / `builder` / `stream` / `mesh` Independent; twin/interest/dock serial |
| Soft budget | Parallel waves charge modeled max-lane cost (FakeSystemCost harness) |
| Insights label | `OUSim/Parallel|Serial/wN/...` markers in sim status / telemetry |
| HUD | SIM line includes `batch=waves×width` |

**Not claimed:** multithreaded runtime, UE task graph integration, finished product, physical experiment.

## STEP 5 — Higher-fidelity field models (labeled)

**Status: implemented (slice)**

| Capability | What it does |
|---|---|
| `OUFieldModel` | Inspectable sampling / atmosphere / soft-ground parameter tables |
| Aerial survey modes | ReconSkim / DetailGrid / OrbitStack keyed to craft band + sim time |
| Pass bonus | Multi-pass credit folded into `OUSampling::Context` before Evaluate |
| HUD / console | FIELD line; `ou.ShowSampling` appends field-model status + params |
| Fixtures | Portable `DefaultFixtures()` for harness coverage |

**Not claimed:** weather science, soil science, validated sensors, finished product, physical experiment.

## STEP 6 — Playable presentation + packaging

**Status: implemented (slice)**

| Capability | What it does |
|---|---|
| Packaged telemetry | `ou.ShowSim` / `GetSimStatusText` include `PACKAGED SIM TELEMETRY` (Shipping-safe labels) |
| `OUSimPerf` | Portable stress envelopes for 3×3 (play), 5×5, 7×7 under soft budget |
| `ou.ShowSimPerf` | Console dump of envelope report |
| Grid clamp | Survey world allows up to 7×7 for stress (default remains 3×3) |
| Docs | Perf envelopes noted in `docs/packaging.md` |

**Not claimed:** finished product, platform benchmark guarantee, “most advanced sim game,” physical experiment.

## Decision test

Before starting a step: Does it expand useful capability? Are observations separated from interpretations? Are claims proportional? Can people inspect, challenge, or leave?
