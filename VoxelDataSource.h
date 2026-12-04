// VoxelDataSource.h
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Engine/DataAsset.h"
#include "VoxelDataSource.generated.h"

// Forward
class UVoxelDataPacket;

UENUM(BlueprintType)
enum class EVoxelSensorType : uint8
{
    Satellite,
    Radar,
    LiDAR,
    Infrared,
    Custom
};

USTRUCT(BlueprintType)
struct FVoxelLoadRequest
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FBox WorldBounds;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    float TargetResolution = 1.0f;          // meters per voxel

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 PreferredLOD = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    bool bForceReload = false;
};

/**
 * Interface that every sensor data source must implement.
 */
UINTERFACE(BlueprintType, MinimalAPI)
class UVoxelDataSource : public UInterface
{
    GENERATED_BODY()
};

class IVoxelDataSource
{
    GENERATED_BODY()

public:
    /** Async load of a spatial region. Returns a future to a data packet. */
    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) = 0;

    /** Sensor type identifier */
    virtual EVoxelSensorType GetSensorType() const = 0;

    /** Human readable name */
    virtual FText GetDisplayName() const = 0;

    /** Whether this source can provide data for the given bounds */
    virtual bool CanProvideData(const FBox& WorldBounds) const = 0;
};

/**
 * Abstract base class that most concrete sources will inherit from.
 * Gives common Blueprint/Editor functionality.
 */
UCLASS(Abstract, Blueprintable, EditInlineNew, DefaultToInstanced)
class VOXELWORLDCORE_API UVoxelDataSourceBase : public UDataAsset, public IVoxelDataSource
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    FText DisplayName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Source")
    EVoxelSensorType SensorType = EVoxelSensorType::Custom;

    // IVoxelDataSource
    virtual EVoxelSensorType GetSensorType() const override { return SensorType; }
    virtual FText GetDisplayName() const override { return DisplayName; }
    virtual bool CanProvideData(const FBox& WorldBounds) const override { return true; }

    // Must be implemented by children
    virtual TFuture<UVoxelDataPacket*> LoadRegionAsync(const FVoxelLoadRequest& Request) override PURE_VIRTUAL(UVoxelDataSourceBase::LoadRegionAsync, return TFuture<UVoxelDataPacket*>(););
};