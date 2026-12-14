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
    const FVoxelChunkKey Key = WorldToChunkKey(WorldBounds.GetCenter(), 0);
    const uint64 RequestId = ++NextLoadRequestId;
    LatestLoadRequestIds.Add(Key, RequestId);
    bool bHasActiveFuture = false;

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
        TFuture<UVoxelDataPacket*> Future = Source->LoadRegionAsync(Request);
        if (Future.IsValid())
        {
            ActiveLoads.Emplace(Key, RequestId, MoveTemp(Future));
            ActiveLoadSources.Add(Source.GetObject());
            bHasActiveFuture = true;
        }
    }

    if (!bHasActiveFuture)
    {
        LatestLoadRequestIds.Remove(Key);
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

    UVoxelChunk* Chunk = NewObject<UVoxelChunk>(this);
    Chunk->ChunkCoord = Key.Coord;
    Chunk->LOD = Key.LOD;
    LoadedChunks.Add(Key, Chunk);
    return Chunk;
}

void UVoxelVolumeComponent::BeginPlay()
{
    Super::BeginPlay();
    if (MeshGeneratorClass)
    {
        MeshGenerator = NewObject<UVoxelMeshGenerator>(this, MeshGeneratorClass);
    }
}

void UVoxelVolumeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    LatestLoadRequestIds.Reset();
    LoadedPackets.Reset();
    DirtyChunks.Reset();
    LoadedChunks.Reset();
    Super::EndPlay(EndPlayReason);
}

void UVoxelVolumeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    ProcessCompletedLoads();
    ProcessDirtyChunks();
}

void UVoxelVolumeComponent::ProcessCompletedLoads()
{
    for (int32 Index = ActiveLoads.Num() - 1; Index >= 0; --Index)
    {
        FVoxelActiveLoad& Load = ActiveLoads[Index];
        if (!Load.Future.IsReady())
        {
            continue;
        }

        const FVoxelChunkKey Key = Load.Key;
        const uint64 RequestId = Load.RequestId;
        UVoxelDataPacket* Packet = Load.Future.Get();
        if (const uint64* LatestRequestId = LatestLoadRequestIds.Find(Key);
            Packet && LatestRequestId && *LatestRequestId == RequestId)
        {
            OnDataPacketReceived(Key, RequestId, Packet);
        }

        ActiveLoads.RemoveAtSwap(Index);
        ActiveLoadSources.RemoveAtSwap(Index);

        const bool bHasMoreLoadsForRequest = ActiveLoads.ContainsByPredicate(
            [Key, RequestId](const FVoxelActiveLoad& OtherLoad)
            {
                return OtherLoad.Key == Key && OtherLoad.RequestId == RequestId;
            });
        const uint64* LatestRequestId = LatestLoadRequestIds.Find(Key);
        if (!bHasMoreLoadsForRequest && LatestRequestId && *LatestRequestId == RequestId)
        {
            LatestLoadRequestIds.Remove(Key);
        }
    }
}

void UVoxelVolumeComponent::ProcessDirtyChunks()
{
    if (!MeshGenerator)
    {
        return;
    }

    TArray<FVoxelChunkKey> PendingChunks = DirtyChunks.Array();
    DirtyChunks.Reset();

    for (const FVoxelChunkKey& Key : PendingChunks)
    {
        UVoxelChunk* Chunk = FindChunk(Key);
        const FVoxelChunkPacketSet* PacketSet = LoadedPackets.Find(Key);
        if (!Chunk || !PacketSet || PacketSet->Packets.IsEmpty())
        {
            DirtyChunks.Add(Key);
            continue;
        }

        for (const TObjectPtr<UVoxelDataPacket>& Packet : PacketSet->Packets)
        {
            if (Packet)
            {
                MeshGenerator->BuildMeshFromPacket(Packet.Get());
            }
        }
    }
}

void UVoxelVolumeComponent::OnDataPacketReceived(const FVoxelChunkKey& Key, uint64 RequestId, UVoxelDataPacket* Packet)
{
    if (Packet)
    {
        GetOrCreateChunk(Key);
        FVoxelChunkPacketSet& PacketSet = LoadedPackets.FindOrAdd(Key);
        if (PacketSet.RequestId != RequestId)
        {
            PacketSet.RequestId = RequestId;
            PacketSet.Packets.Reset();
        }
        PacketSet.Packets.Add(Packet);
        DirtyChunks.Add(Key);
    }
}

void UVoxelVolumeComponent::StreamChunksAroundView()
{
}
