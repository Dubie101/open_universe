# Required Module Scope

The project baseline intentionally keeps only the runtime modules required for:

1. Tile map generation orchestration
2. Importable mesh export with RealityScan metadata
3. Voxel/sensor ingestion interfaces and async loading paths
4. The field-survey game and local Iona rules assistant in `open_universe`

The survey uses the engine `ProceduralMeshComponent` plugin. It does not add another runtime module. Iona's rules live in Unreal-free C++ so they can be tested without the engine. See `docs/game_avatar_assistant.md`.

Excluded modules and duplicate class headers were removed from the runtime graph to reduce UHT parsing overhead and avoid duplicate symbol/class declarations.
