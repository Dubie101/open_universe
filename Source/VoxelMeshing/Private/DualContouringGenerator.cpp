#include "DualContouringGenerator.h"

#include "VoxelDensityField.h"

FVoxelExtractedMesh UDualContouringGenerator::BuildMeshFromPacket_Implementation(const UVoxelDataPacket* Packet)
{
    FVoxelDensityVolume Volume;
    if (!VoxelDensity::BuildFromPacket(Packet, Volume))
    {
        return Super::BuildMeshFromPacket_Implementation(Packet);
    }

    TArray<FVoxelDualVertex> CellVertices;
    VoxelDensity::BuildCellVertices(Volume, true, CellVertices);

    FVoxelExtractedMesh Mesh;
    VoxelDensity::EmitSurface(Volume, CellVertices, TEXT("DualContouring"), Mesh);
    return Mesh;
}
