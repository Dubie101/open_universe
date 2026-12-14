#include "VoxelFusionProcessor.h"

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

    float SampleHeight(const UVoxelDataPacket* Packet, int32 Size, float U, float V)
    {
        const float X = FMath::Clamp(U, 0.0f, 1.0f) * static_cast<float>(Size - 1);
        const float Y = FMath::Clamp(V, 0.0f, 1.0f) * static_cast<float>(Size - 1);
        const int32 X0 = FMath::Clamp(FMath::FloorToInt(X), 0, Size - 1);
        const int32 Y0 = FMath::Clamp(FMath::FloorToInt(Y), 0, Size - 1);
        const int32 X1 = FMath::Min(X0 + 1, Size - 1);
        const int32 Y1 = FMath::Min(Y0 + 1, Size - 1);
        const float Tx = X - static_cast<float>(X0);
        const float Ty = Y - static_cast<float>(Y0);

        auto At = [Packet](int32 SampleX, int32 SampleY, int32 GridSize) -> float
        {
            const int32 Index = SampleY * GridSize + SampleX;
            if (Packet->HeightData.IsValidIndex(Index))
            {
                return Packet->HeightData[Index];
            }
            if (Packet->RawData.IsValidIndex(Index))
            {
                return static_cast<float>(Packet->RawData[Index]);
            }
            return 0.0f;
        };

        const float H00 = At(X0, Y0, Size);
        const float H10 = At(X1, Y0, Size);
        const float H01 = At(X0, Y1, Size);
        const float H11 = At(X1, Y1, Size);
        return FMath::Lerp(FMath::Lerp(H00, H10, Tx), FMath::Lerp(H01, H11, Tx), Ty);
    }
}

UVoxelDataPacket* UVoxelFusionProcessor::FusePackets(const TArray<UVoxelDataPacket*>& Packets)
{
    TArray<UVoxelDataPacket*> ValidPackets;
    ValidPackets.Reserve(Packets.Num());
    for (UVoxelDataPacket* Packet : Packets)
    {
        if (Packet)
        {
            ValidPackets.Add(Packet);
        }
    }

    if (ValidPackets.Num() == 0)
    {
        return nullptr;
    }
    if (ValidPackets.Num() == 1)
    {
        return ValidPackets[0];
    }

    int32 OutputSize = 2;
    float Resolution = ValidPackets[0]->Resolution;
    FBox Bounds(EForceInit::ForceInit);
    bool bHasBounds = false;
    for (const UVoxelDataPacket* Packet : ValidPackets)
    {
        OutputSize = FMath::Max(OutputSize, InferGridSize(Packet));
        Resolution = FMath::Min(Resolution, Packet->Resolution);
        if (Packet->Bounds.IsValid)
        {
            if (!bHasBounds)
            {
                Bounds = Packet->Bounds;
                bHasBounds = true;
            }
            else
            {
                Bounds += Packet->Bounds;
            }
        }
    }
    OutputSize = FMath::Clamp(OutputSize, 2, 128);

    UVoxelDataPacket* Fused = NewObject<UVoxelDataPacket>(this);
    Fused->Bounds = bHasBounds ? Bounds : ValidPackets[0]->Bounds;
    Fused->Resolution = FMath::Max(Resolution, 0.1f);
    Fused->SourceType = ValidPackets[0]->SourceType;
    Fused->HeightData.SetNumUninitialized(OutputSize * OutputSize);

    float MinValue = TNumericLimits<float>::Max();
    float MaxValue = TNumericLimits<float>::Lowest();
    for (int32 Y = 0; Y < OutputSize; ++Y)
    {
        for (int32 X = 0; X < OutputSize; ++X)
        {
            const float U = OutputSize == 1 ? 0.0f : static_cast<float>(X) / static_cast<float>(OutputSize - 1);
            const float V = OutputSize == 1 ? 0.0f : static_cast<float>(Y) / static_cast<float>(OutputSize - 1);
            float Accumulated = 0.0f;
            int32 Contributors = 0;
            for (const UVoxelDataPacket* Packet : ValidPackets)
            {
                const int32 GridSize = InferGridSize(Packet);
                if (GridSize < 2)
                {
                    continue;
                }
                Accumulated += SampleHeight(Packet, GridSize, U, V);
                ++Contributors;
            }

            const float Value = Contributors > 0 ? Accumulated / static_cast<float>(Contributors) : 0.0f;
            Fused->HeightData[Y * OutputSize + X] = Value;
            MinValue = FMath::Min(MinValue, Value);
            MaxValue = FMath::Max(MaxValue, Value);
        }
    }

    const float Range = FMath::Max(0.001f, MaxValue - MinValue);
    Fused->RawData.SetNumUninitialized(Fused->HeightData.Num());
    for (int32 Index = 0; Index < Fused->HeightData.Num(); ++Index)
    {
        const float Normalized = (Fused->HeightData[Index] - MinValue) / Range;
        Fused->RawData[Index] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Normalized * 255.0f), 0, 255));
    }

    for (const UVoxelDataPacket* Packet : ValidPackets)
    {
        for (const FVoxelSample& Sample : Packet->Samples)
        {
            if (Fused->Samples.Num() >= 1024)
            {
                break;
            }
            Fused->Samples.Add(Sample);
        }
    }

    return Fused;
}
