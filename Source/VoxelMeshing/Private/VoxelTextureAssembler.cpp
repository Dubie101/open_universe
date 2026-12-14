#include "VoxelTextureAssembler.h"

#include "VoxelDataPacket.h"
#include "VoxelDataSource.h"

namespace
{
    void CollectValues(const UVoxelDataPacket* Packet, TArray<float>& OutValues)
    {
        if (!Packet)
        {
            return;
        }

        if (Packet->HeightData.Num() > 0)
        {
            OutValues = Packet->HeightData;
            return;
        }

        OutValues.Reserve(Packet->RawData.Num());
        for (const uint8 Value : Packet->RawData)
        {
            OutValues.Add(static_cast<float>(Value));
        }
    }

    void LayerNamesForSensor(EVoxelSensorType SensorType, FString (&OutNames)[4])
    {
        switch (SensorType)
        {
        case EVoxelSensorType::Satellite:
            OutNames[0] = TEXT("Blue");
            OutNames[1] = TEXT("Green");
            OutNames[2] = TEXT("Red");
            OutNames[3] = TEXT("NearInfrared");
            break;
        case EVoxelSensorType::Radar:
            OutNames[0] = TEXT("LowBackscatter");
            OutNames[1] = TEXT("MidBackscatter");
            OutNames[2] = TEXT("HighBackscatter");
            OutNames[3] = TEXT("Specular");
            break;
        case EVoxelSensorType::LiDAR:
            OutNames[0] = TEXT("Ground");
            OutNames[1] = TEXT("LowVegetation");
            OutNames[2] = TEXT("HighVegetation");
            OutNames[3] = TEXT("Structure");
            break;
        case EVoxelSensorType::Infrared:
            OutNames[0] = TEXT("Cold");
            OutNames[1] = TEXT("Cool");
            OutNames[2] = TEXT("Warm");
            OutNames[3] = TEXT("Hot");
            break;
        default:
            OutNames[0] = TEXT("Band0");
            OutNames[1] = TEXT("Band1");
            OutNames[2] = TEXT("Band2");
            OutNames[3] = TEXT("Band3");
            break;
        }
    }
}

TArray<FVoxelMaterialLayer> UVoxelTextureAssembler::AssembleLayers(const UVoxelDataPacket* Packet) const
{
    TArray<FVoxelMaterialLayer> Layers;
    TArray<float> Values;
    CollectValues(Packet, Values);
    if (Values.Num() == 0)
    {
        return Layers;
    }

    float MinValue = TNumericLimits<float>::Max();
    float MaxValue = TNumericLimits<float>::Lowest();
    for (const float Value : Values)
    {
        MinValue = FMath::Min(MinValue, Value);
        MaxValue = FMath::Max(MaxValue, Value);
    }

    const float Span = FMath::Max(MaxValue - MinValue, 0.001f);
    FString Names[4];
    LayerNamesForSensor(Packet ? Packet->SourceType : EVoxelSensorType::Custom, Names);
    const FLinearColor Tints[4] = {
        FLinearColor(0.15f, 0.25f, 0.55f),
        FLinearColor(0.20f, 0.55f, 0.30f),
        FLinearColor(0.72f, 0.55f, 0.20f),
        FLinearColor(0.70f, 0.22f, 0.18f)
    };

    int32 Counts[4] = { 0, 0, 0, 0 };
    for (const float Value : Values)
    {
        const int32 Bin = FMath::Clamp(FMath::FloorToInt(((Value - MinValue) / Span) * 4.0f), 0, 3);
        ++Counts[Bin];
    }

    Layers.Reserve(4);
    for (int32 Index = 0; Index < 4; ++Index)
    {
        FVoxelMaterialLayer Layer;
        Layer.Name = Names[Index];
        Layer.Tint = Tints[Index];
        Layer.MinValue = MinValue + (Span * (static_cast<float>(Index) / 4.0f));
        Layer.MaxValue = MinValue + (Span * (static_cast<float>(Index + 1) / 4.0f));
        Layer.Coverage = static_cast<float>(Counts[Index]) / static_cast<float>(Values.Num());
        Layers.Add(Layer);
    }
    return Layers;
}

FVoxelExtractedMesh UVoxelTextureAssembler::ApplyLayers(const UVoxelDataPacket* Packet, FVoxelExtractedMesh Mesh) const
{
    FVoxelExtractedMesh Colored = Mesh;
    const TArray<FVoxelMaterialLayer> Layers = AssembleLayers(Packet);
    if (Layers.Num() == 0 || Colored.Vertices.Num() == 0)
    {
        return Colored;
    }

    float MinZ = TNumericLimits<float>::Max();
    float MaxZ = TNumericLimits<float>::Lowest();
    for (const FVector& Vertex : Colored.Vertices)
    {
        MinZ = FMath::Min(MinZ, Vertex.Z);
        MaxZ = FMath::Max(MaxZ, Vertex.Z);
    }
    const float SpanZ = FMath::Max(MaxZ - MinZ, 0.001f);

    Colored.VertexColors.SetNum(Colored.Vertices.Num());
    for (int32 Index = 0; Index < Colored.Vertices.Num(); ++Index)
    {
        const float Alpha = FMath::Clamp((Colored.Vertices[Index].Z - MinZ) / SpanZ, 0.0f, 1.0f);
        const int32 Bin = FMath::Clamp(FMath::FloorToInt(Alpha * static_cast<float>(Layers.Num())), 0, Layers.Num() - 1);
        const int32 NextBin = FMath::Min(Bin + 1, Layers.Num() - 1);
        const float BinStart = static_cast<float>(Bin) / static_cast<float>(Layers.Num());
        const float LocalAlpha = FMath::Clamp((Alpha - BinStart) * static_cast<float>(Layers.Num()), 0.0f, 1.0f);
        Colored.VertexColors[Index] = FMath::Lerp(Layers[Bin].Tint, Layers[NextBin].Tint, LocalAlpha);
    }
    return Colored;
}
