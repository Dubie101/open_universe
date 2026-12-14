#include "SurfaceNetsGenerator.h"

#include "VoxelDensityField.h"

FVoxelExtractedMesh USurfaceNetsGenerator::BuildMeshFromPacket_Implementation(const UVoxelDataPacket* Packet)
{
    FVoxelDensityVolume Volume;
    if (!VoxelDensity::BuildFromPacket(Packet, Volume))
    {
        return Super::BuildMeshFromPacket_Implementation(Packet);
    }

    TArray<FVoxelDualVertex> CellVertices;
    VoxelDensity::BuildCellVertices(Volume, false, CellVertices);

    FVoxelExtractedMesh Mesh;
    VoxelDensity::EmitSurface(Volume, CellVertices, TEXT("SurfaceNets"), Mesh);
    return Mesh;
}
