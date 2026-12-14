#include "VoxelMeshGenerator.h"

#include "VoxelDataPacket.h"

namespace
{
    int32 InferGridSize(const UVoxelDataPacket* Packet)
    {
        if (!Packet)
        {
            return 0;
        }

        const int32 Count = Packet->HeightData.Num() > 0 ? Packet->HeightData.Num() : Packet->RawData.Num();
        if (Count < 4)
        {
            return 0;
        }

        const int32 Size = FMath::RoundToInt(FMath::Sqrt(static_cast<double>(Count)));
        return Size * Size == Count ? Size : 0;
    }

    float SampleHeight(const UVoxelDataPacket* Packet, int32 Index)
    {
        if (Packet->HeightData.IsValidIndex(Index))
        {
            return Packet->HeightData[Index];
        }
        if (Packet->RawData.IsValidIndex(Index))
        {
            return static_cast<float>(Packet->RawData[Index]);
        }
        return 0.0f;
    }
}

FVoxelExtractedMesh UVoxelMeshGenerator::BuildMeshFromPacket_Implementation(const UVoxelDataPacket* Packet)
{
    FVoxelExtractedMesh Mesh;
    Mesh.GeneratorName = TEXT("Heightfield");
    const int32 Resolution = InferGridSize(Packet);
    if (Resolution < 2)
    {
        return Mesh;
    }

    const bool bHasBounds = Packet->Bounds.IsValid != 0;
    const FVector BoundsSize = bHasBounds ? Packet->Bounds.GetSize() : FVector::ZeroVector;
    const float FallbackStep = FMath::Max(Packet->Resolution, 1.0f);
    const float StepX = BoundsSize.X > KINDA_SMALL_NUMBER ? BoundsSize.X / static_cast<float>(Resolution - 1) : FallbackStep;
    const float StepY = BoundsSize.Y > KINDA_SMALL_NUMBER ? BoundsSize.Y / static_cast<float>(Resolution - 1) : FallbackStep;
    const float OriginX = bHasBounds ? Packet->Bounds.Min.X : 0.0f;
    const float OriginY = bHasBounds ? Packet->Bounds.Min.Y : 0.0f;

    Mesh.Vertices.Reserve(Resolution * Resolution);
    Mesh.UVs.Reserve(Resolution * Resolution);
    Mesh.Normals.Reserve(Resolution * Resolution);
    Mesh.VertexColors.Init(FLinearColor::White, Resolution * Resolution);

    float MinHeight = TNumericLimits<float>::Max();
    float MaxHeight = TNumericLimits<float>::Lowest();
    for (int32 Index = 0; Index < Resolution * Resolution; ++Index)
    {
        const float Height = SampleHeight(Packet, Index);
        MinHeight = FMath::Min(MinHeight, Height);
        MaxHeight = FMath::Max(MaxHeight, Height);
    }
    const float HeightSpan = FMath::Max(MaxHeight - MinHeight, 0.001f);

    for (int32 Y = 0; Y < Resolution; ++Y)
    {
        for (int32 X = 0; X < Resolution; ++X)
        {
            const int32 Index = Y * Resolution + X;
            const float Height = SampleHeight(Packet, Index);
            Mesh.Vertices.Add(FVector(OriginX + (X * StepX), OriginY + (Y * StepY), Height));
            Mesh.UVs.Add(FVector2D(
                static_cast<float>(X) / static_cast<float>(Resolution - 1),
                static_cast<float>(Y) / static_cast<float>(Resolution - 1)));
            Mesh.VertexColors[Index] = FLinearColor((Height - MinHeight) / HeightSpan, (Height - MinHeight) / HeightSpan, (Height - MinHeight) / HeightSpan, 1.0f);
        }
    }

    Mesh.Normals.Init(FVector::ZeroVector, Mesh.Vertices.Num());
    Mesh.Triangles.Reserve((Resolution - 1) * (Resolution - 1) * 6);
    for (int32 Y = 0; Y < Resolution - 1; ++Y)
    {
        for (int32 X = 0; X < Resolution - 1; ++X)
        {
            const int32 A = Y * Resolution + X;
            const int32 B = A + 1;
            const int32 C = A + Resolution;
            const int32 D = C + 1;
            Mesh.Triangles.Add(A);
            Mesh.Triangles.Add(B);
            Mesh.Triangles.Add(D);
            Mesh.Triangles.Add(A);
            Mesh.Triangles.Add(D);
            Mesh.Triangles.Add(C);

            const FVector Normal = FVector::CrossProduct(Mesh.Vertices[B] - Mesh.Vertices[A], Mesh.Vertices[D] - Mesh.Vertices[A]).GetSafeNormal();
            const FVector UpNormal = Normal.Z < 0.0f ? -Normal : Normal;
            Mesh.Normals[A] += UpNormal;
            Mesh.Normals[B] += UpNormal;
            Mesh.Normals[D] += UpNormal;
            Mesh.Normals[C] += UpNormal;
        }
    }

    for (FVector& Normal : Mesh.Normals)
    {
        Normal = Normal.GetSafeNormal();
        if (Normal.IsNearlyZero())
        {
            Normal = FVector::UpVector;
        }
    }

    return Mesh;
}
