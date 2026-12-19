#include "UVoxelVolumeComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HeightfieldMeshGenerator.h"
#include "VoxelDataPacket.h"

UVoxelVolumeComponent::UVoxelVolumeComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    MeshGeneratorClass = UHeightfieldMeshGenerator::StaticClass();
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

bool UVoxelVolumeComponent::RequestRegion(const FBox& WorldBounds, float TargetResolution, bool bForce)
{
    if (!WorldBounds.IsValid)
    {
        return false;
    }

    const FVoxelChunkKey Key = WorldToChunkKey(WorldBounds.GetCenter(), 0);
    UVoxelChunk* Chunk = GetOrCreateChunk(Key);
    if (bForce)
    {
        for (int32 Index = PendingLoadKeys.Num() - 1; Index >= 0; --Index)
        {
            if (PendingLoadKeys[Index] == Key)
            {
                PendingLoadKeys.RemoveAt(Index);
                PendingLoadFutures.RemoveAt(Index);
            }
        }
        Chunk->SourcePackets.Reset();
        Chunk->LastPacket = nullptr;
        Chunk->ExtractedMesh = FVoxelExtractedMesh();
    }
    else if (Chunk->LastPacket || PendingLoadKeys.Contains(Key))
    {
        return false;
    }
    if (PendingLoadFutures.Num() >= 8)
    {
        return false;
    }

    bool bQueued = false;
    for (const TScriptInterface<IVoxelDataSource>& Source : DataSources)
    {
        if (!Source || !Source->CanProvideData(WorldBounds))
        {
            continue;
        }
        if (PendingLoadFutures.Num() >= 8)
        {
            break;
        }

        FVoxelLoadRequest Request;
        Request.WorldBounds = WorldBounds;
        Request.TargetResolution = TargetResolution;
        Request.bForceReload = bForce;
        PendingLoadKeys.Add(Key);
        PendingLoadFutures.Add(Source->LoadRegionAsync(Request));
        bQueued = true;
    }
    return bQueued;
}

void UVoxelVolumeComponent::ForceRebuildAll()
{
    DirtyChunks.Reset();
    for (const TPair<FVoxelChunkKey, TObjectPtr<UVoxelChunk>>& Pair : LoadedChunks)
    {
        DirtyChunks.Add(Pair.Key);
    }
}

int32 UVoxelVolumeComponent::CountExtractedMeshes() const
{
    int32 Count = 0;
    for (const TPair<FVoxelChunkKey, TObjectPtr<UVoxelChunk>>& Pair : LoadedChunks)
    {
        if (Pair.Value && Pair.Value->ExtractedMesh.HasTriangles())
        {
            ++Count;
        }
    }
    return Count;
}

int32 UVoxelVolumeComponent::FlushExtractNow()
{
    for (int32 Index = PendingLoadFutures.Num() - 1; Index >= 0; --Index)
    {
        if (!PendingLoadFutures[Index].IsReady())
        {
            continue;
        }
        UVoxelDataPacket* Packet = PendingLoadFutures[Index].Get();
        const FVoxelChunkKey Key = PendingLoadKeys[Index];
        PendingLoadFutures.RemoveAt(Index);
        PendingLoadKeys.RemoveAt(Index);
        OnDataPacketReceived(Key, Packet);
    }

    EnsureRuntimeObjects();
    TArray<FVoxelChunkKey> Keys = DirtyChunks.Array();
    DirtyChunks.Reset();
    for (const FVoxelChunkKey& Key : Keys)
    {
        UVoxelChunk* Chunk = FindChunk(Key);
        if (!Chunk)
        {
            continue;
        }

        TArray<UVoxelDataPacket*> ToFuse;
        ToFuse.Reserve(Chunk->SourcePackets.Num());
        for (UVoxelDataPacket* Packet : Chunk->SourcePackets)
        {
            ToFuse.Add(Packet);
        }
        if (ToFuse.Num() > 0)
        {
            Chunk->LastPacket = FusionProcessor->FusePackets(ToFuse);
        }
        if (MeshGenerator && Chunk->LastPacket)
        {
            Chunk->ExtractedMesh = MeshGenerator->BuildMeshFromPacket(Chunk->LastPacket);
        }
    }
    return CountExtractedMeshes();
}

float UVoxelVolumeComponent::GetVoxelSizeAtLOD(int32 LOD) const
{
    return VoxelSize * FMath::Pow(2.0f, static_cast<float>(FMath::Max(0, LOD)));
}

FVoxelChunkKey UVoxelVolumeComponent::WorldToChunkKey(const FVector& WorldPos, int32 LOD) const
{
    const float ChunkWorldSize = FMath::Max(GetVoxelSizeAtLOD(LOD) * FMath::Max(ChunkSize, 1), KINDA_SMALL_NUMBER);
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

void UVoxelVolumeComponent::EnsureRuntimeObjects()
{
    if (!FusionProcessor)
    {
        FusionProcessor = NewObject<UVoxelFusionProcessor>(this);
    }

    if (!MeshGenerator)
    {
        UClass* GeneratorClass = MeshGeneratorClass;
        if (!GeneratorClass || GeneratorClass->HasAnyClassFlags(CLASS_Abstract))
        {
            GeneratorClass = UHeightfieldMeshGenerator::StaticClass();
        }
        MeshGenerator = NewObject<UVoxelMeshGenerator>(this, GeneratorClass);
    }
}

void UVoxelVolumeComponent::BeginPlay()
{
    Super::BeginPlay();
    EnsureRuntimeObjects();
}

void UVoxelVolumeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    PendingLoadFutures.Reset();
    PendingLoadKeys.Reset();
    DirtyChunks.Reset();
    LoadedChunks.Reset();
    bHasStreamedView = false;
    Super::EndPlay(EndPlayReason);
}

void UVoxelVolumeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    for (int32 Index = PendingLoadFutures.Num() - 1; Index >= 0; --Index)
    {
        if (!PendingLoadFutures[Index].IsReady())
        {
            continue;
        }

        UVoxelDataPacket* Packet = PendingLoadFutures[Index].Get();
        const FVoxelChunkKey Key = PendingLoadKeys[Index];
        PendingLoadFutures.RemoveAt(Index);
        PendingLoadKeys.RemoveAt(Index);
        OnDataPacketReceived(Key, Packet);
    }

    ProcessDirtyChunks();
    StreamChunksAroundView();
}

void UVoxelVolumeComponent::ProcessDirtyChunks()
{
    EnsureRuntimeObjects();

    TArray<FVoxelChunkKey> Remaining;
    int32 Processed = 0;
    for (const FVoxelChunkKey& Key : DirtyChunks)
    {
        if (Processed >= 2)
        {
            Remaining.Add(Key);
            continue;
        }

        UVoxelChunk* Chunk = FindChunk(Key);
        if (!Chunk)
        {
            continue;
        }

        TArray<UVoxelDataPacket*> ToFuse;
        ToFuse.Reserve(Chunk->SourcePackets.Num());
        for (UVoxelDataPacket* Packet : Chunk->SourcePackets)
        {
            ToFuse.Add(Packet);
        }

        if (ToFuse.Num() > 0)
        {
            Chunk->LastPacket = FusionProcessor->FusePackets(ToFuse);
        }

        if (MeshGenerator && Chunk->LastPacket)
        {
            Chunk->ExtractedMesh = MeshGenerator->BuildMeshFromPacket(Chunk->LastPacket);
        }
        ++Processed;
    }

    DirtyChunks.Reset();
    for (const FVoxelChunkKey& Key : Remaining)
    {
        DirtyChunks.Add(Key);
    }
}

void UVoxelVolumeComponent::OnDataPacketReceived(const FVoxelChunkKey& Key, UVoxelDataPacket* Packet)
{
    if (!Packet)
    {
        return;
    }

    UVoxelChunk* Chunk = GetOrCreateChunk(Key);
    if (Chunk->SourcePackets.Num() < 16)
    {
        Chunk->SourcePackets.Add(Packet);
    }
    DirtyChunks.Add(Key);
}

void UVoxelVolumeComponent::StreamChunksAroundView()
{
    if (DataSources.Num() == 0)
    {
        return;
    }

    const UWorld* World = GetWorld();
    const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
    if (!PlayerController || !PlayerController->PlayerCameraManager)
    {
        return;
    }

    const FVector ViewLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
    const FVoxelChunkKey ViewKey = WorldToChunkKey(ViewLocation, 0);
    if (bHasStreamedView && ViewKey == LastStreamedKey)
    {
        return;
    }

    bHasStreamedView = true;
    LastStreamedKey = ViewKey;
    const float Radius = GetVoxelSizeAtLOD(0) * FMath::Max(ChunkSize, 1) * 2.0f;
    RequestRegion(FBox::BuildAABB(ViewLocation, FVector(Radius)), VoxelSize, false);
}
