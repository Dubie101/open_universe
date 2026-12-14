#pragma once

#include "CoreMinimal.h"
#include "VoxelExtractedMesh.generated.h"

USTRUCT(BlueprintType)
struct VOXELWORLDCORE_API FVoxelExtractedMesh
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    TArray<FVector> Vertices;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    TArray<int32> Triangles;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    TArray<FVector> Normals;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    TArray<FVector2D> UVs;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    TArray<FLinearColor> VertexColors;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Mesh")
    FString GeneratorName;

    bool HasTriangles() const
    {
        return Vertices.Num() >= 3 && Triangles.Num() >= 3 && (Triangles.Num() % 3) == 0;
    }
};
