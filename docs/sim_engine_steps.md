# Advanced simulation engine — step plan

Honest progress rule: a roadmap is not an accomplishment. This document sequences work toward a high-fidelity, high-performance survey simulation. This is not a finished product; no step claims otherwise.

## STEP 1 — Portable sim core (this PR)

**Status: implemented (slice)**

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

- Drive soft-ground twin queries and probe settle labels from sim time, not wall time.
- Record twin contact predictions into session audit with step fingerprints.
- Optional fixed-step coast regen for docked craft under the same clock.

## STEP 3 — Spatial interest + voxel streaming LOD

- Interest volumes around explorer / craft; demote far tiles to coarser cadence.
- Wire `UVoxelVolumeComponent` region requests to sim-core priority bands.
- Budget meshing (dual contouring / surface nets) as Background systems.

## STEP 4 — Parallel subsystem batches

- Partition Independent systems (env labels vs builder FSM) for worker-friendly batches.
- Keep authorize-before-act and audit on the game thread.
- Benchmark portable harness + optional UE Insights markers.

## STEP 5 — Higher-fidelity field models (labeled)

- Extend sampling / atmosphere / soft-ground with inspectable parameters and harness fixtures.
- Still procedural unless real ingest lands; keep claim limits visible.
- Multi-pass aerial survey modes keyed to sim time and craft band.

## STEP 6 — Playable presentation + packaging

- Expose sim telemetry in packaged builds; cook path already in `docs/packaging.md`.
- Stress grids beyond 3×3 under budget; document perf envelopes.
- Still not “the most advanced simulation game ever” until evidence says so.

## Decision test

Before starting a step: Does it expand useful capability? Are observations separated from interpretations? Are claims proportional? Can people inspect, challenge, or leave?
