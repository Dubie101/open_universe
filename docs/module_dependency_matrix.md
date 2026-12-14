# Module Dependency Matrix

This matrix scopes the required runtime module graph for `open_universe` and excludes non-required modules from upstream concepts.

| Candidate Module | Needed For | Keep/Drop | Direct Dependencies | Notes |
|---|---|---|---|---|
| `open_universe` | Unreal game entry target and field survey | Keep | `Core`, `CoreUObject`, `Engine`, `InputCore`, `ProceduralMeshComponent`, `VoxelWorldCore`, `VoxelDataIngest` | Primary project module. `ProceduralMeshComponent` is an enabled engine plugin. |
| `VoxelWorldCore` | Tile map generation, mesh export, RealityScan packaging | Keep | `Core`, `CoreUObject`, `Engine`, `Json`, `JsonUtilities` | Hosts tile orchestrator and export pipeline.
| `VoxelDataIngest` | Sensor ingest abstraction feeding tiles | Keep | `Core`, `CoreUObject`, `Engine`, `VoxelWorldCore` | Keeps async ingestion boundaries.
| `VoxelMeshing` | Advanced meshing variants | Drop (for now) | N/A | Not required for baseline tile + export flow.
| `VoxelWorldPlugin` | Plugin packaging | Drop (for now) | N/A | Out of scope for minimum required modules.
| Unreal Engine source modules (extra) | Optional editor/runtime features | Drop unless transitively required | N/A | Keep module graph minimal; rely on engine defaults only.

## Effective Runtime Graph

`open_universe -> ProceduralMeshComponent, InputCore, VoxelWorldCore -> (Engine/Core stack)`

`open_universe -> VoxelDataIngest -> VoxelWorldCore`
