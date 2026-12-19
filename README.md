Open Universe — Founding Principles

Preamble

Open Universe is founded on the belief that exploration, engineering, and the pursuit of knowledge should be accessible to people beyond the institutions that traditionally control advanced tools.

We intend to build a shared environment where people can explore, construct, experiment, investigate, contribute, and develop useful knowledge together.

Our ambition is large. Our standards must be larger.

1. Knowledge before reputation

Ideas are judged by evidence, reasoning, and testing—not popularity, credentials, wealth, status, or authority. No person is automatically right or wrong because of who they are.

2. Observation before interpretation

What was observed must remain distinguishable from what someone believes it means. Preserve original measurements, inputs, methods, and outputs. Never rewrite an observation to fit an expected conclusion.

3. Evidence before conformity

Established scientific models deserve serious consideration, but they must remain open to examination. Unexpected results must be investigated rather than automatically accepted or dismissed.

4. Preserve anomalies

When an observation appears to contradict accepted mathematics, physics, or another established model, preserve it as an unresolved result. Record the conditions, investigate errors, repeat the work, and seek independent testing. An anomaly is neither a discovery by default nor something to discard by default.

5. Reproducibility and independent replication

Research should be inspectable. Preserve relevant data, code, model versions, parameters, dependencies, computational environments, and methods. Distinguish reproducing a computation from independently replicating an investigation.

6. Uncertainty must be visible

Every model has limitations. Assumptions, approximations, numerical errors, uncertainty, and known failure conditions must be disclosed. A precise-looking number is not necessarily an accurate result.

7. Freedom to investigate and disagree

Good-faith questions, criticism, and unconventional hypotheses must be allowed. Disagreement is not misconduct. Claims remain subject to scrutiny, and evidence determines their credibility.

8. Human agency over automation

AI exists to extend human capability, not replace human responsibility. AI may assist with research, learning, engineering, and analysis, but consequential changes require explicit human authorization and an auditable record.

9. Voluntary participation

No one should have to surrender their device, data, bandwidth, privacy, or computing resources to participate. Distributed computing must be opt-in, transparent, controllable, and stoppable.

10. Useful computation

Computing contributions must serve defined scientific, engineering, educational, or infrastructure purposes. Work must have appropriate verification. Hashes, claimed processing power, and time online are not proof of useful results.

11. Credit follows contribution

People who create, test, review, maintain, document, fund, or independently reproduce work deserve accurate and traceable attribution. Credit must not be arbitrarily reassigned.

12. Fair economic participation

Contributors should have clear terms before their work is commercially used. Ownership, licensing, revenue calculations, deductions, payment schedules, and dispute procedures must be transparent. No token or royalty should be presented as guaranteed income.

13. Collaboration without centralized ownership of truth

Technical stewardship may be necessary, but no individual, company, institution, token holder, or AI system should possess unquestionable authority over scientific truth.

14. Privacy and security

Collect only necessary data. Explain resource use. Protect credentials and personal information. Use secure defaults, limited permissions, and accountable access controls.

15. Accessibility and education

The project should welcome beginners without limiting experts. People should be able to learn through participation and inspect the underlying equations, assumptions, code, and datasets.

16. Honest progress

Distinguish proposed capabilities from implemented, tested, independently reproduced, and validated capabilities. A roadmap is not an accomplishment. A simulation is not a physical experiment.

17. Progress must benefit people

Technology should expand human understanding, opportunity, and capability. Not make people powerless over systems they depend on. Recognition matters less than useful progress.

The decision test

Every major proposal should answer:

1. Does it expand useful human capability or understanding?
2. Can participants understand and control it?
3. Are observations separated from interpretations?
4. Can results be independently inspected?
5. Are privacy, safety, and consent respected?
6. Are contributors properly recognized and treated fairly?
7. Are claims proportional to demonstrated evidence?
8. Can people question, correct, or leave the system?

If a proposal conflicts with these principles, that conflict must be addressed openly before adoption.

Our founding commitment: Make the work inspectable. Make participation voluntary. Make credit traceable. Keep claims proportional to evidence.

## open_universe Unreal baseline

- Unreal project descriptor: `/home/runner/work/open_universe/open_universe/open_universe.uproject`
- Runtime modules:
  - `open_universe`
  - `VoxelWorldCore`
  - `VoxelDataIngest`
  - `VoxelMeshing`
- Tile generation + mesh export scaffolding:
  - `Source/VoxelWorldCore/Public/TileMapGenerator.h`
  - `Source/VoxelWorldCore/Public/RealityScanMeshExporter.h`
- Mesh extraction:
  - `Source/VoxelMeshing/Public/DualContouringGenerator.h`
  - `Source/VoxelMeshing/Public/SurfaceNetsGenerator.h`
  - `Source/VoxelMeshing/Public/VoxelTextureAssembler.h`
- Dockerized build scaffolding:
  - `docker/Dockerfile` (`ue-build` default; optional `ue-engine` bake)
  - `docker/ue-engine-source/` (ue4-docker 0.0.124 from-source Installed Build)
  - `docker/bake-ue-engine-from-source.sh`
  - `docker/docker-compose.yml`
  - `docker/UE_ENGINE_IMAGE.md` (licensed bake paths A–D + required secrets)
- Comment line-map tooling:
  - `tools/generate_comment_map.py`
  - `docs/comment_line_map.csv`

## Field survey

The default game is a single-player survey with Iona, a local rules assistant. Optional local rasters can be dropped in `Data/survey/` (`OULocalIngest`); GRIB/NetCDF/GDAL are not linked. She can observe and propose. Consequential actions run only after the player authorizes them. See `docs/game_avatar_assistant.md`.

Play from `/Engine/Maps/Entry` in Unreal Engine 5.4. WASD walks, mouse looks, Shift jogs, E authorizes, and X denies. The surveyed heightfield cooks Chaos collision for walking, and Iona can propose an authorized physics probe onto that world twin. Gameplay uses SI gravity, ISA density, 3-D continuum FE soil contact with a 1-D fallback, local/orbital gravity diagnostics, and labeled mass/drag/inertia values from `OUPhysics`. Claims stay labeled: Chaos contact is a simulation, not a physical experiment. STEP 1 of the advanced sim engine (`OUSimCore`) is a portable fixed-timestep scheduler with cadence LOD and soft budgets — see `docs/sim_engine_steps.md`. It is not a finished product. The portable rules can be checked without the engine:

```bash
python3 tools/check_game_build.py
```

## Cook / package (playable build)

Survey systems cook against `/Engine/Maps/Entry` with `OUSurveyGameMode`. Portable checks do not need Unreal; packaging does.

```bash
python3 tools/check_cook_pipeline.py   # wiring only
export UE_ROOT=/path/to/UE_5.4         # licensed Linux engine + RunUAT
./tools/cook_game.sh                   # BuildCookRun → Packages/
```

Details: `docs/packaging.md`. Do not invent Epic credentials; engine-image bake secrets are listed in `docker/UE_ENGINE_IMAGE.md`.

## Validation scripts

- `python3 tools/check_unreal_baseline.py`
- `python3 tools/check_comment_map_sync.py`
- `python3 tools/check_game_build.py`
- `python3 tools/check_cook_pipeline.py`