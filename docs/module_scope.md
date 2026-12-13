# Required Module Scope

The project baseline intentionally keeps only the runtime modules required for:

1. Tile map generation orchestration
2. Importable mesh export with RealityScan metadata
3. Voxel/sensor ingestion interfaces and async loading paths

Excluded modules and duplicate class headers were removed from the runtime graph to reduce UHT parsing overhead and avoid duplicate symbol/class declarations.
