#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OUSurveyTypes.h"
#include "TileMapGenerator.h"
#include "OUSurveyWorld.generated.h"

class UProceduralMeshComponent;
class UVoxelVolumeComponent;
class UElevationDataSource;
class USatelliteDataSource;
class USoilDataSource;
class UWeatherDataSource;
class UStaticMesh;
class UStaticMeshComponent;
class AOUPhysicsProbe;
struct FOUWorldTwinState;

UCLASS()
class OPEN_UNIVERSE_API AOUSurveyWorld : public AActor
{
    GENERATED_BODY()

public:
    AOUSurveyWorld();
    virtual ~AOUSurveyWorld() override;

    virtual void BeginPlay() override;
    void EnsureBuilt();

    AActor* GetPlayerStartAnchor() const { return PlayerStartAnchor; }
    FVector GetSpawnLocationCm() const { return SpawnLocationCm; }
    /** World-space center of a survey tile (cm), with optional vertical lift. */
    FVector GetTileCenterCm(int32 X, int32 Y, float ExtraZ = 120.f) const { return TileCenterCm(X, Y, ExtraZ); }

    bool GetTileIndex(const FVector& WorldCm, int32& OutX, int32& OutY) const;
    bool GetTilePair(int32 X, int32 Y, FGeneratedTile& OutElevation, bool& bHasSatellite, FGeneratedTile& OutSatellite) const;
    bool IsCalibrationTile(int32 X, int32 Y) const;
    bool LoadTileIntoVolume(int32 X, int32 Y, FString& OutResult);
    /**
     * STEP 3: RequestRegion at an interest-scaled target resolution (streaming policy label).
     * Forces reload when this tile was never streamed or its scale changed. A force clears the
     * shared chunk (keyed by bounds center), so sibling tiles that map to the same chunk have
     * their cached scales invalidated; scale is only recorded when a load is queued or the
     * non-force path skips because the chunk is already loaded/pending.
     */
    bool StreamTileForInterest(int32 X, int32 Y, float ResolutionScale, bool bForce, FString& OutResult);
    bool ExportTile(int32 X, int32 Y, FString& OutMeshPath, FString& OutResult) const;
    FString RebuildVolume();
    bool DeployPhysicsProbe(int32 X, int32 Y, FString& OutResult);
    bool EstablishFieldFacility(int32 X, int32 Y, FString& OutResult);
    bool PlaceResearchHypothesisMarker(int32 X, int32 Y, FString& OutResult);
    bool PlaceModularPartMarker(int32 X, int32 Y, FString& OutResult);
    bool EstablishModularPartMarker(int32 X, int32 Y, FString& OutResult);
    bool PlaceReplicationNoteMarker(int32 X, int32 Y, FString& OutResult);
    bool PlacePartMountMarker(int32 X, int32 Y, FString& OutResult);
    bool PlaceExperimentRecipeMarker(int32 X, int32 Y, FString& OutResult);
    bool PlaceScanDetailMarker(int32 X, int32 Y, FString& OutResult);
    bool PlaceCommunityPackMergeMarker(int32 X, int32 Y, FString& OutResult);
    FString GetWorldTwinStatusText() const;
    FString GetIngestStatusText() const;
    bool HasSoilFileSample() const { return bHasSoilFileSample; }
    bool HasWeatherFileSample() const { return bHasWeatherFileSample; }
    float SoilYoungsPa() const { return SoilYoungsPaValue; }
    float SoilPoisson() const { return SoilPoissonValue; }
    float SoilBulkDensity() const { return SoilBulkDensityValue; }
    float SoilMoisture() const { return SoilMoistureValue; }
    float WeatherTemperatureK() const { return WeatherTemperatureKValue; }
    float WeatherPressurePa() const { return WeatherPressurePaValue; }
    float WeatherDensityKgPerM3() const { return WeatherDensityValue; }
    float WeatherWindMps() const { return WeatherWindMpsValue; }
    FString WeatherLabel() const { return WeatherLabelValue; }
    bool GetTwinContactPrediction(int32 X, int32 Y, float& OutSimulatedContactZCm, FString& OutObservation, FString& OutSimulation, FString& OutLimit) const;
    AOUPhysicsProbe* GetActivePhysicsProbe() const { return ActiveProbe; }

    void NotifyTileObserved(int32 X, int32 Y, bool bMeasured, bool bAnomaly, bool bHarness);
    void NotifyTileLoaded(int32 X, int32 Y);
    void NotifyAnomalyPreserved(int32 X, int32 Y);
    void SetCurrentTile(int32 X, int32 Y);
    void GetMinimapTiles(TArray<FOUMinimapTile>& OutTiles) const;
    int32 GetGridDim() const { return GridDim; }

protected:
    UPROPERTY(EditAnywhere, Category = "Survey", meta = (ClampMin = "1", ClampMax = "6"))
    // Default play grid is 3×3. STEP 6 stress envelopes cover 5×5 and 7×7 under soft budget.
    int32 GridDim = 3;

    UPROPERTY(EditAnywhere, Category = "Survey", meta = (ClampMin = "8", ClampMax = "64"))
    int32 TileResolution = 16;

    UPROPERTY(EditAnywhere, Category = "Survey", meta = (ClampMin = "1.0"))
    float MetersPerVoxel = 6.f;

    UPROPERTY(EditAnywhere, Category = "Survey", meta = (ClampMin = "0.05"))
    float ElevationVerticalScale = 0.25f;

private:
    UPROPERTY()
    TObjectPtr<USceneComponent> Root;

    UPROPERTY()
    TObjectPtr<UProceduralMeshComponent> Terrain;

    UPROPERTY()
    TObjectPtr<UVoxelVolumeComponent> Volume;

    UPROPERTY()
    TObjectPtr<UElevationDataSource> ElevationSource;

    UPROPERTY()
    TObjectPtr<USatelliteDataSource> SatelliteSource;

    UPROPERTY()
    TObjectPtr<USoilDataSource> SoilSource;

    UPROPERTY()
    TObjectPtr<UWeatherDataSource> WeatherSource;

    UPROPERTY()
    TObjectPtr<AActor> PlayerStartAnchor;

    UPROPERTY()
    TArray<FGeneratedTile> ElevationTiles;

    UPROPERTY()
    TArray<FGeneratedTile> SatelliteTiles;

    UPROPERTY()
    TArray<FOUMinimapTile> MinimapTiles;

    UPROPERTY()
    TObjectPtr<AOUPhysicsProbe> ActiveProbe;

    FVector SpawnLocationCm = FVector(0.f, 0.f, 400.f);
    float DisplayLiftMeters = 0.f;
    bool bBuilt = false;
    bool bTerrainCollisionReady = false;
    bool bElevationFromFile = false;
    bool bSatelliteFromFile = false;
    bool bHasSoilFileSample = false;
    bool bHasWeatherFileSample = false;
    float SoilYoungsPaValue = 0.f;
    float SoilPoissonValue = 0.f;
    float SoilBulkDensityValue = 0.f;
    float SoilMoistureValue = 0.f;
    float WeatherTemperatureKValue = 0.f;
    float WeatherPressurePaValue = 0.f;
    float WeatherDensityValue = 0.f;
    float WeatherWindMpsValue = 0.f;
    FString WeatherLabelValue;
    FString ElevationIngestNote;
    FString SatelliteIngestNote;
    FString LastExtractGenerator;
    TUniquePtr<FOUWorldTwinState> TwinState;
    // Last interest ResolutionScale streamed per tile (0 = never). Drives force-reload.
    TArray<float> InterestStreamScales;

    float TileSizeCm() const;
    int32 TileKey(int32 X, int32 Y) const;
    bool IsInside(int32 X, int32 Y) const;
    void BuildTerrain();
    void RebuildWorldTwin();
    void FinalizeTerrainCollision();
    void AppendTileMesh(const FGeneratedTile& Tile, int32 SectionIndex);
    bool ExtractTileSurface(const FGeneratedTile& Tile, TArray<FVector>& OutVerticesMeters, TArray<int32>& OutTriangles, FString& OutGenerator);
    FString FindSurveyDropIn(const TCHAR* Stem) const;
    void LoadLocalSurveySamples();
    void SpawnSupports();
    void SpawnMarker(const FVector& LocationCm, const FString& Label, UStaticMesh* Mesh, const FVector& Scale);
    FVector TileCenterCm(int32 X, int32 Y, float ExtraZ) const;
    float SurfaceZCm(int32 X, int32 Y, float ExtraZ) const;
};
