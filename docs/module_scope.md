# Required Module Scope

The runtime graph covers:

1. Tile map generation orchestration
2. Importable mesh export with RealityScan metadata
3. Voxel/sensor ingestion interfaces and async loading paths
4. Mesh extraction and multi-spectral layer assembly

`VoxelWorldPlugin` stays out of the runtime graph until packaging is required. Concrete mesh generators live in `VoxelMeshing` so `VoxelWorldCore` does not depend on a specific extraction algorithm.
