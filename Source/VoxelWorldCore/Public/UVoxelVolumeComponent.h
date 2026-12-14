// VoxelVolumeComponent.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VoxelDataSource.h"
#include "VoxelChunk.h"
#include "VoxelFusionProcessor.h"
#include "VoxelMeshGenerator.h"
#include "UVoxelVolumeComponent.generated.h"

class UVoxelDataPacket;

USTRUCT()
struct FVoxelChunkKey
{
    GENERATED_BODY()

    UPROPERTY()
    FIntVector Coord = FIntVector::ZeroValue;

    UPROPERTY()
    int32 LOD = 0;

    bool operator==(const FVoxelChunkKey& Other) const
    {
        return Coord == Other.Coord && LOD == Other.LOD;
    }

    friend uint32 GetTypeHash(const FVoxelChunkKey& Key)
    {
        return HashCombine(GetTypeHash(Key.Coord), GetTypeHash(Key.LOD));
    }
};

struct FVoxelActiveLoad
{
    FVoxelActiveLoad(FVoxelChunkKey InKey, uint64 InRequestId, TFuture<UVoxelDataPacket*>&& InFuture)
        : Key(InKey)
        , RequestId(InRequestId)
        , Future(MoveTemp(InFuture))
    {
    }

    FVoxelActiveLoad(FVoxelActiveLoad&&) = default;
    FVoxelActiveLoad& operator=(FVoxelActiveLoad&&) = default;

    FVoxelChunkKey Key;
    uint64 RequestId;
    TFuture<UVoxelDataPacket*> Future;
};

USTRUCT()
struct FVoxelChunkPacketSet
{
    GENERATED_BODY()

    UPROPERTY()
    uint64 RequestId = 0;

    UPROPERTY()
    TArray<TObjectPtr<UVoxelDataPacket>> Packets;
};

/**
 * Core component that owns the sparse hierarchical voxel volume.
 * Handles streaming, LODs, dirty tracking and mesh generation triggers.
 */
UCLASS(ClassGroup = (Voxel), meta = (BlueprintSpawnableComponent))
class VOXELWORLDCORE_API UVoxelVolumeComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UVoxelVolumeComponent();

    // ---------------------------------------------------------------------
    // Configuration
    // ---------------------------------------------------------------------

    /** Size of one chunk edge in voxels (power of two recommended: 64, 128, 256) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volume|Config")
    int32 ChunkSize = 128;

    /** World size of one voxel at LOD 0 (meters) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volume|Config")
    float VoxelSize = 1.0f;

    /** Maximum LOD depth (0 = highest detail) */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Volume|Config")
    int32 MaxLOD = 6;

    /** Mesh generator used for surface extraction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Volume|Meshing")
    TSubclassOf<UVoxelMeshGenerator> MeshGeneratorClass;

    /** Optional fusion processor (if null, a default one is created) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Volume|Fusion")
    TObjectPtr<UVoxelFusionProcessor> FusionProcessor;

    // ---------------------------------------------------------------------
    // Runtime API
    // ---------------------------------------------------------------------

    /** Register a data source (sensor) */
    UFUNCTION(BlueprintCallable, Category = "Voxel Volume")
    void RegisterDataSource(TScriptInterface<IVoxelDataSource> Source);

    /** Unregister a data source */
    UFUNCTION(BlueprintCallable, Category = "Voxel Volume")
    void UnregisterDataSource(TScriptInterface<IVoxelDataSource> Source);

    /** Request loading / updating of a world region */
    UFUNCTION(BlueprintCallable, Category = "Voxel Volume")
    void RequestRegion(const FBox& WorldBounds, float TargetResolution = 1.0f, bool bForce = false);

    /** Force rebuild of all currently loaded chunks */
    UFUNCTION(BlueprintCallable, Category = "Voxel Volume")
    void ForceRebuildAll();

    /** Returns the voxel size at a given LOD */
    UFUNCTION(BlueprintPure, Category = "Voxel Volume")
    float GetVoxelSizeAtLOD(int32 LOD) const;

    /** Convert world position to chunk key at a given LOD */
    UFUNCTION(BlueprintPure, Category = "Voxel Volume")
    FVoxelChunkKey WorldToChunkKey(const FVector& WorldPos, int32 LOD) const;

    // ---------------------------------------------------------------------
    // Internal access (C++ only)
    // ---------------------------------------------------------------------

    UVoxelChunk* FindChunk(const FVoxelChunkKey& Key) const;
    UVoxelChunk* GetOrCreateChunk(const FVoxelChunkKey& Key);

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    /** All registered sensor sources */
    UPROPERTY()
    TArray<TScriptInterface<IVoxelDataSource>> DataSources;

    /** Currently loaded chunks */
    UPROPERTY()
    TMap<FVoxelChunkKey, TObjectPtr<UVoxelChunk>> LoadedChunks;

    /** Chunks waiting for mesh generation */
    TSet<FVoxelChunkKey> DirtyChunks;

    /** Active async load futures */
    TArray<FVoxelActiveLoad> ActiveLoads;

    /** Keeps data sources alive while their async loads are using them */
    UPROPERTY()
    TArray<TObjectPtr<UObject>> ActiveLoadSources;

    TMap<FVoxelChunkKey, uint64> LatestLoadRequestIds;
    uint64 NextLoadRequestId = 0;

    /** Packets for the most recently accepted load request for each chunk */
    UPROPERTY()
    TMap<FVoxelChunkKey, FVoxelChunkPacketSet> LoadedPackets;

    UPROPERTY()
    TObjectPtr<UVoxelMeshGenerator> MeshGenerator;

    // Internal helpers
    void ProcessCompletedLoads();
    void ProcessDirtyChunks();
    void OnDataPacketReceived(const FVoxelChunkKey& Key, uint64 RequestId, UVoxelDataPacket* Packet);
    void StreamChunksAroundView();
};
