// VoxelDataSourceUtils.cpp
#include "VoxelDataSourceUtils.h"

#include "Async/Async.h"
#include "Async/Future.h"
#include "VoxelDataPacket.h"

TFuture<UVoxelDataPacket*> RunLoadAsync(TFunction<UVoxelDataPacket*()> LoadFunc)
{
    // Procedural packets allocate UObjects. Keep that allocation on the game thread.
    // A game-thread caller must run inline: GenerateTile blocks on this future, so a hop back to the game thread would deadlock.
    if (IsInGameThread())
    {
        TPromise<UVoxelDataPacket*> Promise;
        TFuture<UVoxelDataPacket*> Future = Promise.GetFuture();
        Promise.SetValue(LoadFunc ? LoadFunc() : nullptr);
        return Future;
    }

    return Async(EAsyncExecution::TaskGraphMainThread, [LoadFunc]() -> UVoxelDataPacket*
    {
        return LoadFunc ? LoadFunc() : nullptr;
    });
}

UVoxelDataPacket* BuildProceduralPacket(
    const FBox& Bounds,
    float Resolution,
    EVoxelSensorType SensorType,
    const FString& SeedKey,
    float Amplitude,
    bool bInvertValues)
{
    UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>();
    Packet->Bounds = Bounds;
    Packet->Resolution = FMath::Max(Resolution, 0.1f);
    Packet->SourceType = SensorType;

    const FVector Extent = Bounds.GetSize();
    const float LongestSide = FMath::Max3(Extent.X, Extent.Y, Extent.Z);
    const int32 GridSize = FMath::Clamp(FMath::RoundToInt(LongestSide / Packet->Resolution), 16, 128);
    const int32 SampleCount = GridSize * GridSize;

    Packet->HeightData.SetNumUninitialized(SampleCount);
    Packet->RawData.SetNumUninitialized(SampleCount);
    Packet->Samples.Reserve(FMath::Min(SampleCount / 16, 1024));

    const int32 Seed = HashCombine(GetTypeHash(SeedKey), HashCombine(GetTypeHash(Bounds.Min), GetTypeHash(Bounds.Max)));
    FRandomStream Random(Seed);

    float MinValue = TNumericLimits<float>::Max();
    float MaxValue = TNumericLimits<float>::Lowest();

    for (int32 Y = 0; Y < GridSize; ++Y)
    {
        for (int32 X = 0; X < GridSize; ++X)
        {
            const int32 Index = Y * GridSize + X;
            const float U = static_cast<float>(X) / static_cast<float>(GridSize - 1);
            const float V = static_cast<float>(Y) / static_cast<float>(GridSize - 1);

            const float NoiseA = FMath::PerlinNoise2D(FVector2D(U * 8.0f + Random.FRand(), V * 8.0f + Random.FRand()));
            const float NoiseB = FMath::PerlinNoise2D(FVector2D(U * 2.0f + 13.0f, V * 2.0f + 29.0f));
            float Value = ((NoiseA * 0.7f) + (NoiseB * 0.3f)) * Amplitude;
            if (bInvertValues)
            {
                Value *= -1.0f;
            }

            Packet->HeightData[Index] = Value;
            MinValue = FMath::Min(MinValue, Value);
            MaxValue = FMath::Max(MaxValue, Value);

            if ((X % 4 == 0) && (Y % 4 == 0))
            {
                FVoxelSample Sample;
                Sample.Position = FVector(
                    FMath::Lerp(Bounds.Min.X, Bounds.Max.X, U),
                    FMath::Lerp(Bounds.Min.Y, Bounds.Max.Y, V),
                    FMath::Lerp(Bounds.Min.Z, Bounds.Max.Z, 0.5f));
                Sample.Density = 1.0f;
                Sample.Value = Value;
                Packet->Samples.Add(Sample);
            }
        }
    }

    const float Range = FMath::Max(0.001f, MaxValue - MinValue);
    for (int32 Index = 0; Index < SampleCount; ++Index)
    {
        const float Normalized = (Packet->HeightData[Index] - MinValue) / Range;
        Packet->RawData[Index] = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Normalized * 255.0f), 0, 255));
    }

    return Packet;
}