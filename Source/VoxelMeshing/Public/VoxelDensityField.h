#pragma once

#include "CoreMinimal.h"
#include "VoxelExtractedMesh.h"

class UVoxelDataPacket;

struct FVoxelDensityVolume
{
    int32 SizeX = 0;
    int32 SizeY = 0;
    int32 SizeZ = 0;
    FVector Origin = FVector::ZeroVector;
    FVector Spacing = FVector::OneVector;
    TArray<float> Values;

    bool IsValid() const
    {
        return SizeX >= 2 && SizeY >= 2 && SizeZ >= 2 && Values.Num() == SizeX * SizeY * SizeZ;
    }

    int32 Index(int32 X, int32 Y, int32 Z) const
    {
        return X + SizeX * (Y + SizeY * Z);
    }

    float At(int32 X, int32 Y, int32 Z) const
    {
        return Values[Index(X, Y, Z)];
    }

    FVector Corner(int32 X, int32 Y, int32 Z) const
    {
        return Origin + FVector(X * Spacing.X, Y * Spacing.Y, Z * Spacing.Z);
    }
};

struct FVoxelDualVertex
{
    bool bActive = false;
    FVector Position = FVector::ZeroVector;
    FVector Normal = FVector::UpVector;
};

namespace VoxelDensity
{
    bool BuildFromPacket(const UVoxelDataPacket* Packet, FVoxelDensityVolume& OutVolume);
    void BuildCellVertices(const FVoxelDensityVolume& Volume, bool bSolveQef, TArray<FVoxelDualVertex>& OutVertices);
    void EmitSurface(const FVoxelDensityVolume& Volume, const TArray<FVoxelDualVertex>& CellVertices, const FString& GeneratorName, FVoxelExtractedMesh& OutMesh);
}
