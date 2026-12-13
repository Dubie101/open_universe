#include "UVoxelVolumeComponent.h"

UVoxelVolumeComponent::UVoxelVolumeComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UVoxelVolumeComponent::RegisterDataSource(TScriptInterface<IVoxelDataSource> Source)
{
    if (Source)
    {
        DataSources.AddUnique(Source);
    }
}

void UVoxelVolumeComponent::UnregisterDataSource(TScriptInterface<IVoxelDataSource> Source)
{
    DataSources.Remove(Source);
}

void UVoxelVolumeComponent::RequestRegion(const FBox& WorldBounds, float TargetResolution, bool bForce)
{
    for (const TScriptInterface<IVoxelDataSource>& Source : DataSources)
    {
        if (!Source || !Source->CanProvideData(WorldBounds))
        {
            continue;
        }

        FVoxelLoadRequest Request;
        Request.WorldBounds = WorldBounds;
        Request.TargetResolution = TargetResolution;
        Request.bForceReload = bForce;
        Source->LoadRegionAsync(Request);
    }
}

void UVoxelVolumeComponent::ForceRebuildAll()
{
    DirtyChunks.Reset();
    for (const TPair<FVoxelChunkKey, TObjectPtr<UVoxelChunk>>& Pair : LoadedChunks)
    {
        DirtyChunks.Add(Pair.Key);
    }
}

float UVoxelVolumeComponent::GetVoxelSizeAtLOD(int32 LOD) const
{
    return VoxelSize * FMath::Pow(2.0f, static_cast<float>(FMath::Max(0, LOD)));
}

FVoxelChunkKey UVoxelVolumeComponent::WorldToChunkKey(const FVector& WorldPos, int32 LOD) const
{
    const float ChunkWorldSize = GetVoxelSizeAtLOD(LOD) * ChunkSize;
    FVoxelChunkKey Key;
    Key.Coord = FIntVector(
        FMath::FloorToInt(WorldPos.X / ChunkWorldSize),
        FMath::FloorToInt(WorldPos.Y / ChunkWorldSize),
        FMath::FloorToInt(WorldPos.Z / ChunkWorldSize));
    Key.LOD = LOD;
    return Key;
}

UVoxelChunk* UVoxelVolumeComponent::FindChunk(const FVoxelChunkKey& Key) const
{
    if (const TObjectPtr<UVoxelChunk>* Found = LoadedChunks.Find(Key))
    {
        return Found->Get();
    }
    return nullptr;
}

UVoxelChunk* UVoxelVolumeComponent::GetOrCreateChunk(const FVoxelChunkKey& Key)
{
    if (UVoxelChunk* Existing = FindChunk(Key))
    {
        return Existing;
    }
    return nullptr;
}

void UVoxelVolumeComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UVoxelVolumeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    ActiveLoads.Reset();
    DirtyChunks.Reset();
    LoadedChunks.Reset();
    Super::EndPlay(EndPlayReason);
}

void UVoxelVolumeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    ProcessDirtyChunks();
}

void UVoxelVolumeComponent::ProcessDirtyChunks()
{
    DirtyChunks.Reset();
}

void UVoxelVolumeComponent::OnDataPacketReceived(const FVoxelChunkKey& Key, UVoxelDataPacket* Packet)
{
    if (Packet)
    {
        DirtyChunks.Add(Key);
    }
}

void UVoxelVolumeComponent::StreamChunksAroundView()
{
}
