#include "OUSurveyWorld.h"

#include "DualContouringGenerator.h"
#include "ElevationDataSource.h"
#include "HeightfieldMeshGenerator.h"
#include "Logic/OUFieldModel.h"
#include "Logic/OULocalIngest.h"
#include "Logic/OUPhysics.h"
#include "Logic/OUSampling.h"
#include "Logic/OUWorldTwin.h"
#include "OUPhysicsProbe.h"
#include "SatelliteDataSource.h"
#include "SoilDataSource.h"
#include "WeatherDataSource.h"
#include "RealityScanMeshExporter.h"
#include "UVoxelVolumeComponent.h"
#include "VoxelDataPacket.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/Material.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

struct FOUWorldTwinState
{
    TArray<OUWorldTwin::Heightfield> Fields;
    OUWorldTwin::TwinStatus Status;
};

namespace
{

TScriptInterface<IVoxelDataSource> AsSource(UObject* SourceObject)
{
    TScriptInterface<IVoxelDataSource> Interface;
    Interface.SetObject(SourceObject);
    Interface.SetInterface(Cast<IVoxelDataSource>(SourceObject));
    return Interface;
}

UStaticMesh* LoadBasicMesh(const TCHAR* Path)
{
    return LoadObject<UStaticMesh>(nullptr, Path);
}

FString Utf8Field(const std::string& Text)
{
    return FString(UTF8_TO_TCHAR(Text.c_str()));
}

} // namespace

AOUSurveyWorld::AOUSurveyWorld()
{
    PrimaryActorTick.bCanEverTick = false;
    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);

    Terrain = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Terrain"));
    Terrain->SetupAttachment(Root);
    Terrain->bUseComplexAsSimpleCollision = true;
    Terrain->bUseAsyncCooking = true;
    Terrain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Terrain->SetCollisionObjectType(ECC_WorldStatic);
    Terrain->SetCollisionResponseToAllChannels(ECR_Block);
    Terrain->SetCastShadow(true);
    Terrain->SetMobility(EComponentMobility::Static);

    Volume = CreateDefaultSubobject<UVoxelVolumeComponent>(TEXT("Volume"));
    TwinState = MakeUnique<FOUWorldTwinState>();
}

AOUSurveyWorld::~AOUSurveyWorld() = default;

void AOUSurveyWorld::BeginPlay()
{
    Super::BeginPlay();
    EnsureBuilt();
}

void AOUSurveyWorld::EnsureBuilt()
{
    if (bBuilt || !GetWorld())
    {
        return;
    }
    bBuilt = true;
    GridDim = FMath::Clamp(GridDim, 1, 7); // STEP 6: allow stress grids up to 7×7
    TileResolution = FMath::Clamp(TileResolution, 8, 64);
    MetersPerVoxel = FMath::Max(1.f, MetersPerVoxel);

    LoadLocalSurveySamples();

    ElevationSource = NewObject<UElevationDataSource>(this);
    const FString ElevationFile = FindSurveyDropIn(TEXT("elevation"));
    bElevationFromFile = !ElevationFile.IsEmpty();
    ElevationSource->DataPath = bElevationFromFile ? ElevationFile : TEXT("procedural://survey/elevation");
    ElevationIngestNote = bElevationFromFile
        ? FString::Printf(TEXT("elevation file %s"), *ElevationFile)
        : TEXT("procedural://survey/elevation");
    ElevationSource->VerticalScale = ElevationVerticalScale;
    ElevationSource->TargetCRS = TEXT("EPSG:3857");

    SatelliteSource = NewObject<USatelliteDataSource>(this);
    const FString SatelliteFile = FindSurveyDropIn(TEXT("satellite"));
    bSatelliteFromFile = !SatelliteFile.IsEmpty();
    SatelliteSource->DataPath = bSatelliteFromFile ? SatelliteFile : TEXT("procedural://survey/satellite");
    SatelliteIngestNote = bSatelliteFromFile
        ? FString::Printf(TEXT("satellite file %s"), *SatelliteFile)
        : TEXT("procedural://survey/satellite");
    SatelliteSource->BandMapping = TEXT("B4,B3,B2");
    SatelliteSource->TargetCRS = TEXT("EPSG:3857");

    SoilSource = NewObject<USoilDataSource>(this);
    SoilSource->DataPath = bHasSoilFileSample
        ? FindSurveyDropIn(TEXT("soil"))
        : TEXT("procedural://survey/soil");

    WeatherSource = NewObject<UWeatherDataSource>(this);
    WeatherSource->DataPath = bHasWeatherFileSample
        ? FindSurveyDropIn(TEXT("weather"))
        : TEXT("procedural://survey/weather");
    WeatherSource->Format = EWeatherDataFormat::CustomBinary;

    if (Volume)
    {
        Volume->RegisterDataSource(AsSource(ElevationSource));
        Volume->RegisterDataSource(AsSource(SatelliteSource));
        Volume->RegisterDataSource(AsSource(SoilSource));
        Volume->RegisterDataSource(AsSource(WeatherSource));
        Volume->MeshGeneratorClass = UHeightfieldMeshGenerator::StaticClass();
    }

    BuildTerrain();
    SpawnSupports();

    if (AWorldSettings* Settings = GetWorld()->GetWorldSettings())
    {
        Settings->KillZ = -100000.f;
        Settings->bEnableWorldBoundsChecks = false;
    }

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    PlayerStartAnchor = GetWorld()->SpawnActor<APlayerStart>(SpawnLocationCm, FRotator(0.f, 45.f, 0.f), Params);
    SpawnMarker(SpawnLocationCm + FVector(180.f, 0.f, 40.f), TEXT("Survey start"), nullptr, FVector::OneVector);
}

float AOUSurveyWorld::TileSizeCm() const
{
    return static_cast<float>(TileResolution) * MetersPerVoxel * 100.f;
}

int32 AOUSurveyWorld::TileKey(int32 X, int32 Y) const
{
    return X + Y * GridDim;
}

bool AOUSurveyWorld::IsInside(int32 X, int32 Y) const
{
    return X >= 0 && Y >= 0 && X < GridDim && Y < GridDim;
}

bool AOUSurveyWorld::IsCalibrationTile(int32 X, int32 Y) const
{
    return IsInside(X, Y) && X == GridDim - 1 && Y == GridDim - 1;
}

bool AOUSurveyWorld::GetTileIndex(const FVector& WorldCm, int32& OutX, int32& OutY) const
{
    if (WorldCm.X < 0.f || WorldCm.Y < 0.f)
    {
        return false;
    }
    const float Size = TileSizeCm();
    if (Size <= 1.f)
    {
        return false;
    }
    OutX = FMath::FloorToInt(WorldCm.X / Size);
    OutY = FMath::FloorToInt(WorldCm.Y / Size);
    return IsInside(OutX, OutY);
}

bool AOUSurveyWorld::GetTilePair(int32 X, int32 Y, FGeneratedTile& OutElevation, bool& bHasSatellite, FGeneratedTile& OutSatellite) const
{
    bHasSatellite = false;
    if (!IsInside(X, Y))
    {
        return false;
    }
    const int32 Key = TileKey(X, Y);
    if (!ElevationTiles.IsValidIndex(Key))
    {
        return false;
    }
    OutElevation = ElevationTiles[Key];
    if (SatelliteTiles.IsValidIndex(Key))
    {
        OutSatellite = SatelliteTiles[Key];
        bHasSatellite = true;
    }
    return true;
}

void AOUSurveyWorld::BuildTerrain()
{
    ElevationTiles.Reset();
    SatelliteTiles.Reset();
    MinimapTiles.Reset();
    ElevationTiles.SetNum(GridDim * GridDim);
    SatelliteTiles.SetNum(GridDim * GridDim);
    MinimapTiles.SetNum(GridDim * GridDim);

    UTileMapGenerator* Generator = NewObject<UTileMapGenerator>(this);
    TArray<TScriptInterface<IVoxelDataSource>> ElevationSources;
    TArray<TScriptInterface<IVoxelDataSource>> SatelliteOnly;
    ElevationSources.Add(AsSource(ElevationSource));
    SatelliteOnly.Add(AsSource(SatelliteSource));

    float CenterMaxHeight = 2.f;
    const int32 Center = GridDim / 2;
    TArray<FGeneratedTile> MeshTiles;
    MeshTiles.Reserve(GridDim * GridDim);

    for (int32 Y = 0; Y < GridDim; ++Y)
    {
        for (int32 X = 0; X < GridDim; ++X)
        {
            FTileGenerationRequest Request;
            Request.Coordinate.X = X;
            Request.Coordinate.Y = Y;
            Request.Coordinate.Zoom = 0;
            Request.CoordinateReferenceSystem = TEXT("EPSG:3857");
            Request.MetersPerVoxel = MetersPerVoxel;
            Request.TileResolution = TileResolution;

            FGeneratedTile ElevationTile = Generator->GenerateTile(Request, ElevationSources);
            FGeneratedTile SatelliteTile = Generator->GenerateTile(Request, SatelliteOnly);
            const bool bElevationMeasured = ElevationTile.SourceLabels.Num() > 0 && ElevationTile.HeightValues.Num() > 0;
            const bool bSatelliteMeasured = SatelliteTile.SourceLabels.Num() > 0 && SatelliteTile.HeightValues.Num() > 0;
            FGeneratedTile MeshTile = ElevationTile;
            if (!bElevationMeasured)
            {
                ElevationTile.HeightValues.Reset();
            }
            else if (IsCalibrationTile(X, Y))
            {
                const int32 Resolution = FMath::Max(1, FMath::RoundToInt(FMath::Sqrt(static_cast<double>(ElevationTile.HeightValues.Num()))));
                const int32 Spike = (Resolution / 2) * Resolution + (Resolution / 2);
                for (int32 OffsetY = -1; OffsetY <= 1; ++OffsetY)
                {
                    for (int32 OffsetX = -1; OffsetX <= 1; ++OffsetX)
                    {
                        const int32 Index = Spike + OffsetY * Resolution + OffsetX;
                        if (ElevationTile.HeightValues.IsValidIndex(Index))
                        {
                            ElevationTile.HeightValues[Index] += 40.f;
                        }
                    }
                }
                MeshTile = ElevationTile;
            }
            if (!bSatelliteMeasured)
            {
                SatelliteTile.HeightValues.Reset();
            }

            const int32 Key = TileKey(X, Y);
            ElevationTiles[Key] = ElevationTile;
            SatelliteTiles[Key] = SatelliteTile;

            FOUMinimapTile Marker;
            Marker.X = X;
            Marker.Y = Y;
            Marker.bHarnessArtifact = IsCalibrationTile(X, Y);
            MinimapTiles[Key] = Marker;
            MeshTiles.Add(MeshTile);

            if (X == Center && Y == Center)
            {
                const TArray<float>& Heights = bElevationMeasured ? ElevationTile.HeightValues : MeshTile.HeightValues;
                for (const float Height : Heights)
                {
                    if (FMath::IsFinite(Height))
                    {
                        CenterMaxHeight = FMath::Max(CenterMaxHeight, Height);
                    }
                }
            }
        }
    }

    float MinHeight = 0.f;
    bool bHaveHeight = false;
    for (const FGeneratedTile& Tile : ElevationTiles)
    {
        for (const float Height : Tile.HeightValues)
        {
            if (!FMath::IsFinite(Height))
            {
                continue;
            }
            if (!bHaveHeight || Height < MinHeight)
            {
                MinHeight = Height;
                bHaveHeight = true;
            }
        }
    }
    DisplayLiftMeters = bHaveHeight ? (2.f - MinHeight) : 0.f;

    for (int32 Index = 0; Index < MeshTiles.Num(); ++Index)
    {
        AppendTileMesh(MeshTiles[Index], Index);
    }

    RebuildWorldTwin();
    FinalizeTerrainCollision();

    const float TileMeters = static_cast<float>(TileResolution) * MetersPerVoxel;
    SpawnLocationCm = FVector(
        (static_cast<float>(Center) + 0.5f) * TileMeters * 100.f,
        (static_cast<float>(Center) + 0.5f) * TileMeters * 100.f,
        (CenterMaxHeight + DisplayLiftMeters) * 100.f + 320.f);

    if (IsCalibrationTile(GridDim - 1, GridDim - 1))
    {
        SpawnMarker(SurfaceZCm(GridDim - 1, GridDim - 1, 220.f), TEXT("Calibration spike\nLabeled harness artifact\nNot a field measurement"), LoadBasicMesh(TEXT("/Engine/BasicShapes/Cone.Cone")), FVector(0.45f, 0.45f, 1.4f));
    }

    SpawnMarker(
        SpawnLocationCm + FVector(-220.f, 180.f, 0.f),
        TEXT("World twin ground\nObserved mesh + Chaos collision\nSimulation, not a physical experiment"),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")),
        FVector(0.35f, 0.35f, 0.2f));
}

FString AOUSurveyWorld::FindSurveyDropIn(const TCHAR* Stem) const
{
    const TCHAR* Extensions[] = {TEXT("asc"), TEXT("csv"), TEXT("tif"), TEXT("tiff")};
    const FString Roots[] = {
        FPaths::ProjectDir() / TEXT("Data/survey"),
        FPaths::ProjectSavedDir() / TEXT("SurveyIngest")};
    for (const FString& Root : Roots)
    {
        for (const TCHAR* Ext : Extensions)
        {
            const FString Path = Root / FString::Printf(TEXT("%s.%s"), Stem, Ext);
            if (FPaths::FileExists(Path))
            {
                return Path;
            }
        }
    }
    return FString();
}

void AOUSurveyWorld::LoadLocalSurveySamples()
{
    bHasSoilFileSample = false;
    bHasWeatherFileSample = false;
    const FString SoilPath = FindSurveyDropIn(TEXT("soil"));
    if (!SoilPath.IsEmpty())
    {
        OULocalIngest::SoilSample Sample;
        std::string Error;
        if (OULocalIngest::LoadSoilFile(TCHAR_TO_UTF8(*SoilPath), Sample, Error) && Sample.bValid)
        {
            bHasSoilFileSample = true;
            SoilYoungsPaValue = Sample.YoungsModulusPa;
            SoilPoissonValue = Sample.PoissonRatio;
            SoilBulkDensityValue = Sample.BulkDensityKgPerM3;
            SoilMoistureValue = Sample.Moisture;
        }
    }
    const FString WeatherPath = FindSurveyDropIn(TEXT("weather"));
    if (!WeatherPath.IsEmpty())
    {
        OULocalIngest::WeatherSample Sample;
        std::string Error;
        if (OULocalIngest::LoadWeatherFile(TCHAR_TO_UTF8(*WeatherPath), Sample, Error) && Sample.bValid)
        {
            bHasWeatherFileSample = true;
            WeatherTemperatureKValue = Sample.TemperatureK;
            WeatherPressurePaValue = Sample.PressurePa;
            WeatherDensityValue = Sample.bHasDensity ? Sample.DensityKgPerM3 : 0.f;
            WeatherWindMpsValue = Sample.WindMps;
            WeatherLabelValue = UTF8_TO_TCHAR(Sample.Label.c_str());
        }
    }
}

FString AOUSurveyWorld::GetIngestStatusText() const
{
    return FString::Printf(
        TEXT("Ingest: %s; %s; soil %s; weather %s. %s"),
        *ElevationIngestNote,
        *SatelliteIngestNote,
        bHasSoilFileSample ? TEXT("local CSV sample") : TEXT("fixture moduli"),
        bHasWeatherFileSample ? TEXT("local CSV sample") : TEXT("procedural labels / ISA formula"),
        UTF8_TO_TCHAR(OULocalIngest::ClaimLimit().c_str()));
}

bool AOUSurveyWorld::ExtractTileSurface(const FGeneratedTile& Tile, TArray<FVector>& OutVerticesMeters, TArray<int32>& OutTriangles, FString& OutGenerator)
{
    OutVerticesMeters.Reset();
    OutTriangles.Reset();
    OutGenerator.Reset();
    if (Tile.HeightValues.Num() < 4)
    {
        return false;
    }

    UVoxelDataPacket* Packet = NewObject<UVoxelDataPacket>(this);
    Packet->Bounds = Tile.Bounds;
    Packet->Resolution = MetersPerVoxel;
    Packet->HeightData = Tile.HeightValues;

    UDualContouringGenerator* Dual = NewObject<UDualContouringGenerator>(this);
    const FVoxelExtractedMesh DualMesh = Dual->BuildMeshFromPacket(Packet);
    UHeightfieldMeshGenerator* Heightfield = NewObject<UHeightfieldMeshGenerator>(this);
    const FVoxelExtractedMesh HeightMesh = Heightfield->BuildMeshFromPacket(Packet);

    const FVoxelExtractedMesh& Chosen = HeightMesh.HasTriangles() ? HeightMesh : DualMesh;
    if (!Chosen.HasTriangles())
    {
        return false;
    }
    OutVerticesMeters = Chosen.Vertices;
    OutTriangles = Chosen.Triangles;
    OutGenerator = Chosen.GeneratorName;
    if (DualMesh.HasTriangles())
    {
        OutGenerator += TEXT("+DualContouring");
    }
    LastExtractGenerator = OutGenerator;
    return true;
}

void AOUSurveyWorld::AppendTileMesh(const FGeneratedTile& Tile, int32 SectionIndex)
{
    if (!Terrain)
    {
        return;
    }
    const int32 Count = Tile.HeightValues.Num();
    const int32 Resolution = FMath::Max(2, FMath::RoundToInt(FMath::Sqrt(static_cast<double>(FMath::Max(Count, 1)))));
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FLinearColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    Vertices.Reserve(Resolution * Resolution);
    const FVector Size = Tile.Bounds.GetSize();
    const bool bCalibration = IsCalibrationTile(Tile.Coordinate.X, Tile.Coordinate.Y);

    TArray<FVector> ExtractedMeters;
    TArray<int32> ExtractedTriangles;
    FString GeneratorName;
    const bool bExtracted = ExtractTileSurface(Tile, ExtractedMeters, ExtractedTriangles, GeneratorName);
    const bool bRegularGrid = bExtracted && ExtractedMeters.Num() == Resolution * Resolution;

    if (bRegularGrid)
    {
        for (int32 Y = 0; Y < Resolution; ++Y)
        {
            for (int32 X = 0; X < Resolution; ++X)
            {
                const int32 Index = Y * Resolution + X;
                const FVector Meters = ExtractedMeters[Index];
                const float U = (Resolution <= 1) ? 0.f : static_cast<float>(X) / static_cast<float>(Resolution - 1);
                const float V = (Resolution <= 1) ? 0.f : static_cast<float>(Y) / static_cast<float>(Resolution - 1);
                Vertices.Add(FVector(Meters.X * 100.f, Meters.Y * 100.f, (Meters.Z + DisplayLiftMeters) * 100.f));
                Normals.Add(FVector::UpVector);
                UVs.Add(FVector2D(U, V));
                Colors.Add(bCalibration ? FLinearColor(0.72f, 0.48f, 0.18f) : FLinearColor(0.42f, 0.50f, 0.36f));
            }
        }
        Triangles = ExtractedTriangles;
    }
    else
    {
        for (int32 Y = 0; Y < Resolution; ++Y)
        {
            for (int32 X = 0; X < Resolution; ++X)
            {
                const int32 Index = Y * Resolution + X;
                const float HeightMeters = Tile.HeightValues.IsValidIndex(Index) ? Tile.HeightValues[Index] : 0.f;
                const float U = (Resolution <= 1) ? 0.f : static_cast<float>(X) / static_cast<float>(Resolution - 1);
                const float V = (Resolution <= 1) ? 0.f : static_cast<float>(Y) / static_cast<float>(Resolution - 1);
                Vertices.Add(FVector((Tile.Bounds.Min.X + Size.X * U) * 100.f, (Tile.Bounds.Min.Y + Size.Y * V) * 100.f, (HeightMeters + DisplayLiftMeters) * 100.f));
                Normals.Add(FVector::UpVector);
                UVs.Add(FVector2D(U, V));
                Colors.Add(bCalibration ? FLinearColor(0.72f, 0.48f, 0.18f) : FLinearColor(0.42f, 0.50f, 0.36f));
            }
        }

        for (int32 Y = 0; Y < Resolution - 1; ++Y)
        {
            for (int32 X = 0; X < Resolution - 1; ++X)
            {
                const int32 A = Y * Resolution + X;
                const int32 B = A + 1;
                const int32 C = A + Resolution;
                const int32 D = C + 1;
                Triangles.Append({A, C, B, B, C, D});
            }
        }
    }

    const int32 TopCount = Vertices.Num();
    for (int32 Index = 0; Index < TopCount; ++Index)
    {
        Vertices.Add(Vertices[Index] - FVector(0.f, 0.f, 2.f));
        Normals.Add(FVector::DownVector);
        UVs.Add(UVs[Index]);
        Colors.Add(Colors[Index]);
    }
    const int32 TopIndexCount = Triangles.Num();
    for (int32 Index = 0; Index + 2 < TopIndexCount; Index += 3)
    {
        Triangles.Add(Triangles[Index] + TopCount);
        Triangles.Add(Triangles[Index + 2] + TopCount);
        Triangles.Add(Triangles[Index + 1] + TopCount);
    }

    Tangents.Init(FProcMeshTangent(FVector(1.f, 0.f, 0.f), false), Vertices.Num());
    // Last argument cooks complex collision from the same triangles the player sees.
    Terrain->CreateMeshSection_LinearColor(SectionIndex, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);
    Terrain->SetMeshSectionVisible(SectionIndex, true);
    UMaterialInterface* Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial"));
    if (!Surface)
    {
        Surface = UMaterial::GetDefaultMaterial(MD_Surface);
    }
    if (Surface)
    {
        Terrain->SetMaterial(SectionIndex, Surface);
    }
}

void AOUSurveyWorld::RebuildWorldTwin()
{
    if (!TwinState)
    {
        TwinState = MakeUnique<FOUWorldTwinState>();
    }
    TwinState->Fields.Reset();
    TwinState->Fields.Reserve(ElevationTiles.Num());
    const float TileMeters = static_cast<float>(TileResolution) * MetersPerVoxel;
    for (const FGeneratedTile& Tile : ElevationTiles)
    {
        const int32 Count = Tile.HeightValues.Num();
        const int32 Resolution = FMath::Max(1, FMath::RoundToInt(FMath::Sqrt(static_cast<double>(FMath::Max(Count, 1)))));
        std::vector<float> Heights;
        Heights.reserve(static_cast<std::size_t>(Count));
        for (const float Height : Tile.HeightValues)
        {
            Heights.push_back(Height);
        }
        TwinState->Fields.Add(OUWorldTwin::MakeHeightfield(
            Tile.Coordinate.X,
            Tile.Coordinate.Y,
            Resolution,
            static_cast<float>(Tile.Coordinate.X) * TileMeters,
            static_cast<float>(Tile.Coordinate.Y) * TileMeters,
            TileMeters,
            TileMeters,
            DisplayLiftMeters,
            Heights));
    }
    std::vector<OUWorldTwin::Heightfield> Portable;
    Portable.reserve(static_cast<std::size_t>(TwinState->Fields.Num()));
    for (const OUWorldTwin::Heightfield& Field : TwinState->Fields)
    {
        Portable.push_back(Field);
    }
    TwinState->Status = OUWorldTwin::Summarize(Portable, DisplayLiftMeters);
}

void AOUSurveyWorld::FinalizeTerrainCollision()
{
    if (!Terrain)
    {
        bTerrainCollisionReady = false;
        return;
    }
    Terrain->bUseComplexAsSimpleCollision = true;
    Terrain->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Terrain->SetCollisionObjectType(ECC_WorldStatic);
    Terrain->SetCollisionResponseToAllChannels(ECR_Block);
    Terrain->SetGenerateOverlapEvents(false);
    // Keep the surveyed mesh as a static collider for Chaos walking and probe drops.
    Terrain->SetSimulatePhysics(false);
    Terrain->SetEnableGravity(false);
    bTerrainCollisionReady = true;
}

void AOUSurveyWorld::SpawnSupports()
{
    UStaticMesh* Cube = LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Cylinder = LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    const float TileMeters = static_cast<float>(TileResolution) * MetersPerVoxel;
    const float SpanCm = static_cast<float>(GridDim) * TileMeters * 100.f;
    const FVector Center(SpanCm * 0.5f, SpanCm * 0.5f, -80.f);
    if (Cube)
    {
        UStaticMeshComponent* Pad = NewObject<UStaticMeshComponent>(this);
        Pad->SetStaticMesh(Cube);
        Pad->SetupAttachment(Root);
        Pad->RegisterComponent();
        Pad->SetWorldLocation(Center);
        Pad->SetWorldScale3D(FVector(SpanCm / 100.f + 4.f, SpanCm / 100.f + 4.f, 0.4f));
        Pad->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Pad->SetCollisionResponseToAllChannels(ECR_Block);
    }

    if (Cylinder)
    {
        const FVector Corners[4] = {
            FVector(80.f, 80.f, 0.f),
            FVector(SpanCm - 80.f, 80.f, 0.f),
            FVector(80.f, SpanCm - 80.f, 0.f),
            FVector(SpanCm - 80.f, SpanCm - 80.f, 0.f)
        };
        for (const FVector& Corner : Corners)
        {
            SpawnMarker(Corner + FVector(0.f, 0.f, 400.f), TEXT("Survey boundary"), Cylinder, FVector(0.35f, 0.35f, 3.2f));
        }
    }

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    if (ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 8000.f), FRotator(-48.f, 32.f, 0.f), Params))
    {
        if (UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
        {
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(10.f);
            Light->SetAtmosphereSunLight(true);
            Light->SetLightColor(FLinearColor(1.f, 0.96f, 0.88f));
        }
    }
    if (ADirectionalLight* Fill = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0.f, 0.f, 8000.f), FRotator(-18.f, 210.f, 0.f), Params))
    {
        if (ULightComponent* Light = Fill->GetLightComponent())
        {
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(3.f);
            Light->SetCastShadows(false);
        }
    }
    if (ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
    {
        if (USkyLightComponent* Light = Sky->GetLightComponent())
        {
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(1.4f);
            Light->bLowerHemisphereIsBlack = false;
            Light->LowerHemisphereColor = FLinearColor(0.16f, 0.18f, 0.15f);
        }
    }
    if (APointLight* Camp = GetWorld()->SpawnActor<APointLight>(SpawnLocationCm + FVector(0.f, 0.f, 220.f), FRotator::ZeroRotator, Params))
    {
        if (UPointLightComponent* Light = Cast<UPointLightComponent>(Camp->GetLightComponent()))
        {
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensity(30000.f);
            Light->SetAttenuationRadius(7000.f);
            Light->SetCastShadows(false);
            Light->SetLightColor(FLinearColor(1.f, 0.94f, 0.8f));
        }
    }
}

void AOUSurveyWorld::SpawnMarker(const FVector& LocationCm, const FString& Label, UStaticMesh* Mesh, const FVector& Scale)
{
    if (Mesh)
    {
        UStaticMeshComponent* Marker = NewObject<UStaticMeshComponent>(this);
        Marker->SetStaticMesh(Mesh);
        Marker->SetupAttachment(Root);
        Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Marker->RegisterComponent();
        Marker->SetWorldLocation(LocationCm);
        Marker->SetWorldScale3D(Scale);
    }
    if (!Label.IsEmpty())
    {
        UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
        Text->SetupAttachment(Root);
        Text->RegisterComponent();
        Text->SetWorldLocation(LocationCm + FVector(0.f, 0.f, 120.f));
        Text->SetText(FText::FromString(Label));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetWorldSize(28.f);
        Text->SetTextRenderColor(FColor(235, 230, 210));
    }
}

FVector AOUSurveyWorld::TileCenterCm(int32 X, int32 Y, float ExtraZ) const
{
    const float Size = TileSizeCm();
    return FVector((static_cast<float>(X) + 0.5f) * Size, (static_cast<float>(Y) + 0.5f) * Size, ExtraZ);
}

float AOUSurveyWorld::SurfaceZCm(int32 X, int32 Y, float ExtraZ) const
{
    float HeightM = 0.f;
    if (IsInside(X, Y) && ElevationTiles.IsValidIndex(TileKey(X, Y)))
    {
        const FGeneratedTile& Tile = ElevationTiles[TileKey(X, Y)];
        const int32 Count = Tile.HeightValues.Num();
        const int32 Resolution = FMath::Max(1, FMath::RoundToInt(FMath::Sqrt(static_cast<double>(FMath::Max(Count, 1)))));
        const int32 Index = (Resolution / 2) * Resolution + (Resolution / 2);
        if (Tile.HeightValues.IsValidIndex(Index) && FMath::IsFinite(Tile.HeightValues[Index]))
        {
            HeightM = Tile.HeightValues[Index];
        }
    }
    return (HeightM + DisplayLiftMeters) * 100.f + ExtraZ;
}

bool AOUSurveyWorld::LoadTileIntoVolume(int32 X, int32 Y, FString& OutResult)
{
    FGeneratedTile Elevation;
    FGeneratedTile Satellite;
    bool bHasSatellite = false;
    if (!GetTilePair(X, Y, Elevation, bHasSatellite, Satellite))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No volume load was requested.");
        return false;
    }
    if (!Volume)
    {
        OutResult = TEXT("Voxel volume component is missing. No load was requested.");
        return false;
    }
    Volume->RequestRegion(Elevation.Bounds, MetersPerVoxel, true);
    NotifyTileLoaded(X, Y);
    SpawnMarker(SurfaceZCm(X, Y, 160.f), FString::Printf(TEXT("Volume load requested\n%d,%d"), X, Y), LoadBasicMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")), FVector(0.28f));
    const int32 Extracted = Volume->FlushExtractNow();
    OutResult = FString::Printf(
        TEXT("Requested a voxel volume load in tile meters and flushed extract. Extracted chunk meshes: %d. The visible walk mesh is the heightfield extract of the same elevation samples."),
        Extracted);
    return true;
}

bool AOUSurveyWorld::StreamTileForInterest(int32 X, int32 Y, float ResolutionScale, bool bForce, FString& OutResult)
{
    FGeneratedTile Elevation;
    FGeneratedTile Satellite;
    bool bHasSatellite = false;
    if (!GetTilePair(X, Y, Elevation, bHasSatellite, Satellite))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No interest stream was requested.");
        return false;
    }
    if (!Volume)
    {
        OutResult = TEXT("Voxel volume component is missing. No interest stream was requested.");
        return false;
    }
    const float Scale = FMath::Max(1.f, ResolutionScale);
    const float TargetResolution = MetersPerVoxel * Scale;
    const int32 Index = TileKey(X, Y);
    if (InterestStreamScales.Num() != GridDim * GridDim)
    {
        InterestStreamScales.Init(0.f, GridDim * GridDim);
    }
    // RequestRegion keys chunks by bounds center and skips when LastPacket/pending exists.
    // Force when this tile was never streamed or its interest scale changed so Mid→Near
    // upgrades (and demotions) actually refresh. Force clears that shared chunk, so any
    // other tile whose center maps to the same key must drop its cached scale or it will
    // skip a needed reload later.
    const float LastScale = InterestStreamScales[Index];
    const bool bNeedsForce = bForce
        || LastScale <= 0.f
        || !FMath::IsNearlyEqual(LastScale, Scale, 0.01f);
    const bool bQueued = Volume->RequestRegion(Elevation.Bounds, TargetResolution, bNeedsForce);
    if (bNeedsForce)
    {
        const FVoxelChunkKey ForcedKey = Volume->WorldToChunkKey(Elevation.Bounds.GetCenter(), 0);
        for (int32 TY = 0; TY < GridDim; ++TY)
        {
            for (int32 TX = 0; TX < GridDim; ++TX)
            {
                FGeneratedTile SiblingElevation;
                FGeneratedTile SiblingSatellite;
                bool bSiblingSatellite = false;
                if (!GetTilePair(TX, TY, SiblingElevation, bSiblingSatellite, SiblingSatellite))
                {
                    continue;
                }
                if (Volume->WorldToChunkKey(SiblingElevation.Bounds.GetCenter(), 0) == ForcedKey)
                {
                    InterestStreamScales[TileKey(TX, TY)] = 0.f;
                }
            }
        }
    }
    // Only cache scale when a load was queued, or when the non-force path skipped because
    // the chunk is already loaded/pending (RequestRegion returned false without clearing).
    // Dropped forced requests (queue full / no sources) leave scale at 0 so the next tick retries.
    if (bQueued || !bNeedsForce)
    {
        InterestStreamScales[Index] = Scale;
    }
    OutResult = FString::Printf(
        TEXT("Interest stream RequestRegion tile %d,%d targetRes=%.2f m (scale ×%.1f)%s%s. Streaming policy label — not a completed mesh rebuild."),
        X,
        Y,
        TargetResolution,
        Scale,
        bNeedsForce ? TEXT(" force") : TEXT(""),
        bQueued ? TEXT(" queued") : TEXT(" dropped"));
    return true;
}

bool AOUSurveyWorld::ExportTile(int32 X, int32 Y, FString& OutMeshPath, FString& OutResult) const
{
    FGeneratedTile Elevation;
    FGeneratedTile Satellite;
    bool bHasSatellite = false;
    if (!GetTilePair(X, Y, Elevation, bHasSatellite, Satellite))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No mesh was written.");
        return false;
    }
    if (Elevation.HeightValues.Num() == 0)
    {
        OutResult = TEXT("Tile has no height samples. No mesh was written.");
        return false;
    }
    const FString Directory = FPaths::ProjectSavedDir() / TEXT("SurveyExports");
    URealityScanMeshExporter* Exporter = NewObject<URealityScanMeshExporter>();
    FString MetadataPath;
    if (!Exporter->ExportTileAsObj(Elevation, Directory, OutMeshPath, MetadataPath))
    {
        OutResult = TEXT("RealityScan export failed. No complete mesh pair was written.");
        return false;
    }
    if (IsCalibrationTile(X, Y))
    {
        const FString NotePath = OutMeshPath + TEXT(".harness.txt");
        const bool bNote = FFileHelper::SaveStringToFile(TEXT("This tile includes a labeled calibration spike added by the survey harness. It is not a field measurement and not a discovery.\n"), *NotePath);
        OutResult = bNote
            ? FString::Printf(TEXT("Wrote %s and %s. A harness note was written beside the mesh because this tile is a labeled calibration spike."), *OutMeshPath, *MetadataPath)
            : FString::Printf(TEXT("Wrote %s and %s. The harness note file failed. This tile is still a labeled calibration spike, not a field measurement."), *OutMeshPath, *MetadataPath);
        return true;
    }
    OutResult = FString::Printf(
        TEXT("Wrote %s and %s. The mesh is a surveyed heightfield extract (%s), not a validated sensor product."),
        *OutMeshPath,
        *MetadataPath,
        bElevationFromFile ? TEXT("local file ingest") : TEXT("procedural fallback"));
    return true;
}

FString AOUSurveyWorld::RebuildVolume()
{
    if (!Volume)
    {
        return TEXT("Voxel volume component is missing. Rebuild was not called.");
    }
    Volume->ForceRebuildAll();
    const int32 Extracted = Volume->FlushExtractNow();
    for (int32 Y = 0; Y < GridDim; ++Y)
    {
        for (int32 X = 0; X < GridDim; ++X)
        {
            const int32 Key = TileKey(X, Y);
            if (ElevationTiles.IsValidIndex(Key))
            {
                AppendTileMesh(ElevationTiles[Key], Key);
            }
        }
    }
    FinalizeTerrainCollision();
    return FString::Printf(
        TEXT("Rebuilt visible survey mesh from heightfield extract. Volume extracted %d chunk meshes. DualContouring is recorded when it produces triangles; the walk mesh stays the heightfield extract."),
        Extracted);
}

FString AOUSurveyWorld::GetWorldTwinStatusText() const
{
    if (!TwinState || !TwinState->Status.bBuilt)
    {
        return TEXT("World twin: no observed height samples yet. Chaos collision is not claimed without a surveyed mesh.");
    }
    return Utf8Field(TwinState->Status.Summary) + TEXT(" ") + Utf8Field(TwinState->Status.LimitText)
        + (bTerrainCollisionReady ? TEXT(" Terrain complex collision is enabled for walking and probe contact.")
                                  : TEXT(" Terrain collision is not marked ready."));
}

bool AOUSurveyWorld::GetTwinContactPrediction(int32 X, int32 Y, float& OutSimulatedContactZCm, FString& OutObservation, FString& OutSimulation, FString& OutLimit) const
{
    OutSimulatedContactZCm = 0.f;
    OutObservation.Reset();
    OutSimulation.Reset();
    OutLimit.Reset();
    if (!TwinState || !IsInside(X, Y))
    {
        OutLimit = TEXT("Tile is outside the surveyed twin.");
        return false;
    }
    const OUWorldTwin::Heightfield* Field = nullptr;
    for (const OUWorldTwin::Heightfield& Candidate : TwinState->Fields)
    {
        if (Candidate.TileX == X && Candidate.TileY == Y)
        {
            Field = &Candidate;
            break;
        }
    }
    if (Field == nullptr)
    {
        OutLimit = TEXT("No twin heightfield exists for this tile.");
        return false;
    }
    const float TileMeters = static_cast<float>(TileResolution) * MetersPerVoxel;
    const float QueryX = (static_cast<float>(X) + 0.5f) * TileMeters;
    const float QueryY = (static_cast<float>(Y) + 0.5f) * TileMeters;
    // Soft-ground settle stays a sampling label. FE soil uses the STEP 5 moisture/compliance fixtures.
    const float SoftSettle = OUSampling::SoftGroundSettleForTile(X, Y);
    const OUFieldModel::SoftGroundParams Soft = OUFieldModel::MakeSoftGroundParams(X, Y);
    const OUPhysics::SoilProfile Soil = OUPhysics::SoilProfileFromFileOrLabels(
        bHasSoilFileSample,
        SoilYoungsPaValue,
        SoilPoissonValue,
        SoilBulkDensityValue,
        SoilMoistureValue,
        Soft.MoistureLabel,
        Soft.ComplianceLabel);
    float ObservedHeightM = 0.f;
    float ObservedSlopeDeg = 0.f;
    if (!OUWorldTwin::SampleHeightMeters(*Field, QueryX, QueryY, ObservedHeightM, ObservedSlopeDeg))
    {
        ObservedHeightM = 0.f;
    }
    (void)ObservedSlopeDeg;
    const float ProbeWeightN = OUPhysics::ProbeMassKg * OUPhysics::LocalGravityMps2(0.f, ObservedHeightM);
    const OUPhysics::SoilFe3dResult Fe = OUPhysics::SolveSoilContact(
        Soil, ProbeWeightN, OUPhysics::SphereReferenceAreaM2(OUPhysics::ProbeRadiusM));
    const OUWorldTwin::ContactPrediction Contact = OUWorldTwin::PredictContact(
        *Field, QueryX, QueryY, OUPhysics::ProbeRadiusM, SoftSettle, Fe.SettlementM);
    OutObservation = Utf8Field(Contact.ObservationText);
    OutSimulation = Utf8Field(Contact.SimulationText);
    OutLimit = Utf8Field(Contact.LimitText);
    if (!Contact.bValid)
    {
        return false;
    }
    OutSimulatedContactZCm = Contact.SimulatedContactZCm;
    return true;
}

bool AOUSurveyWorld::EstablishFieldFacility(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No facility marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 140.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Field facility\nPrototype→Established\nTile %d,%d\nAuthorized lifecycle label\nNot a physical validation"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")),
        FVector(0.85f, 0.85f, 0.18f));
    SpawnMarker(
        LocationCm + FVector(0.f, 0.f, 70.f),
        TEXT("Facility pad marker\nEngine cylinder\nNot a cooked building"),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
        FVector(0.35f, 0.35f, 0.55f));
    OutResult = FString::Printf(
        TEXT("Placed a labeled survey staging pad marker at tile %d,%d. Lifecycle: Prototype promoted to Established by authorization. This is not engineering validation and not a physical experiment."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceResearchHypothesisMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No research marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 220.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Research hypothesis\nOpen claim filed\nTile %d,%d\nInterpretation ≠ observation\nNot a discovery"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cone.Cone")),
        FVector(0.35f, 0.35f, 0.55f));
    OutResult = FString::Printf(
        TEXT("Placed a research hypothesis marker at tile %d,%d. The hypothesis is an authorized interpretation linked to an observation fingerprint. It is not a discovery and not independent replication."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceModularPartMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No modular part marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 180.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Modular part\nInstrument mount\nPrototype commit\nTile %d,%d\nNot Established"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
        FVector(0.28f, 0.28f, 0.7f));
    OutResult = FString::Printf(
        TEXT("Placed a Prototype instrument-mount marker at tile %d,%d. Portable PartBuilder registry committed the part. This is not a cooked asset pack and not engineering validation."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::EstablishModularPartMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No established-part marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 200.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Modular part\nInstrument mount\nPrototype→Established\nTile %d,%d\nAuthorized lifecycle label"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),
        FVector(0.34f, 0.34f, 0.85f));
    OutResult = FString::Printf(
        TEXT("Promoted the instrument-mount marker at tile %d,%d to Established. This is an authorized lifecycle label, not engineering validation and not a physical experiment."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceReplicationNoteMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No replication marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 260.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Replication note\nSession re-inspect\nTile %d,%d\nNot independent lab replication"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere")),
        FVector(0.3f, 0.3f, 0.3f));
    OutResult = FString::Printf(
        TEXT("Placed a replication-note marker at tile %d,%d. This records a session re-inspection note on the filed hypothesis. It is not independent physical replication."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlacePartMountMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No part-mount marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 165.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Part mount\nSocket: mount\nOn field facility\nTile %d,%d\nNot engineering validation"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cone.Cone")),
        FVector(0.22f, 0.22f, 0.4f));
    OutResult = FString::Printf(
        TEXT("Placed a socket-mount marker at tile %d,%d linking the Established instrument mount to the Established staging pad. This is not a cooked asset pack and not engineering validation."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceExperimentRecipeMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No experiment-recipe marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 290.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Experiment recipe\nMethod run\nTile %d,%d\nNot a tech unlock\nNot a physical experiment"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")),
        FVector(0.28f, 0.28f, 0.28f));
    OutResult = FString::Printf(
        TEXT("Placed an experiment-recipe marker at tile %d,%d. This records an authorized method recipe run. It is not a tech-tree unlock and not a physical experiment."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceScanDetailMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. No scan-detail marker was placed.");
        return false;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 320.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Scan detail\nHigher-quality overlay\nOn base layer\nTile %d,%d\nNot GIS ground truth"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Plane.Plane")),
        FVector(0.45f, 0.45f, 0.45f));
    OutResult = FString::Printf(
        TEXT("Placed a scan-detail marker at tile %d,%d. This records a higher-quality overlay on the coarse base layer. The base stays on record. This is not GIS ground truth and not a physical experiment."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::PlaceCommunityPackMergeMarker(int32 X, int32 Y, FString& OutResult)
{
    if (!IsInside(X, Y))
    {
        // Pack merges are session-wide; still succeed with a labeled note when outside the grid.
        OutResult = TEXT("Community pack merge recorded in the session. No world marker was placed because the tile is outside the surveyed grid.");
        return true;
    }
    const FVector LocationCm = TileCenterCm(X, Y, SurfaceZCm(X, Y, 350.f));
    SpawnMarker(
        LocationCm,
        FString::Printf(TEXT("Community pack\nDetail merge\nTile %d,%d\nLocal authorize only\nNot online workshop"), X, Y),
        LoadBasicMesh(TEXT("/Engine/BasicShapes/Cube.Cube")),
        FVector(0.2f, 0.2f, 0.55f));
    OutResult = FString::Printf(
        TEXT("Placed a community-pack merge marker at tile %d,%d. Shareable detail overlays were authorize-merged locally. This is not an online workshop sync and not a physical experiment."),
        X,
        Y);
    return true;
}

bool AOUSurveyWorld::DeployPhysicsProbe(int32 X, int32 Y, FString& OutResult)
{
    if (!GetWorld())
    {
        OutResult = TEXT("No world is available. The physics probe was not spawned.");
        return false;
    }
    if (!IsInside(X, Y))
    {
        OutResult = TEXT("Tile is outside the surveyed grid. The physics probe was not spawned.");
        return false;
    }
    if (!bTerrainCollisionReady || !Terrain)
    {
        OutResult = TEXT("Surveyed terrain collision is not ready. The physics probe was not spawned.");
        return false;
    }

    float PredictedZCm = 0.f;
    FString Observation;
    FString Simulation;
    FString Limit;
    const bool bPredicted = GetTwinContactPrediction(X, Y, PredictedZCm, Observation, Simulation, Limit);

    const float DropZCm = SurfaceZCm(X, Y, 420.f);
    const FVector DropLocationCm = TileCenterCm(X, Y, DropZCm);
    if (ActiveProbe)
    {
        ActiveProbe->Destroy();
        ActiveProbe = nullptr;
    }

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    ActiveProbe = GetWorld()->SpawnActor<AOUPhysicsProbe>(AOUPhysicsProbe::StaticClass(), DropLocationCm, FRotator::ZeroRotator, Params);
    if (!ActiveProbe)
    {
        OutResult = TEXT("Failed to spawn the Chaos physics probe actor.");
        return false;
    }
    ActiveProbe->Configure(
        DropLocationCm,
        OUPhysics::MetersToCm(OUPhysics::ProbeRadiusM),
        OUPhysics::ProbeMassKg);

    OutResult = FString::Printf(
        TEXT("Deployed a Chaos physics probe above tile %d,%d. %s %s %s Terrain uses complex-as-simple collision cooked from the same surveyed mesh triangles. This is Unreal Chaos game physics on a surveyed twin, not a physical experiment."),
        X,
        Y,
        bPredicted ? *Observation : TEXT("Observed: twin contact could not be predicted for this tile."),
        bPredicted ? *Simulation : TEXT(""),
        *Limit);
    return true;
}

void AOUSurveyWorld::NotifyTileObserved(int32 X, int32 Y, bool bMeasured, bool bAnomaly, bool bHarness)
{
    if (!IsInside(X, Y))
    {
        return;
    }
    FOUMinimapTile& Marker = MinimapTiles[TileKey(X, Y)];
    Marker.bObserved = true;
    Marker.bMeasured = bMeasured;
    Marker.bAnomaly = bAnomaly;
    Marker.bHarnessArtifact = bHarness;
}

void AOUSurveyWorld::NotifyTileLoaded(int32 X, int32 Y)
{
    if (IsInside(X, Y))
    {
        MinimapTiles[TileKey(X, Y)].bLoaded = true;
    }
}

void AOUSurveyWorld::NotifyAnomalyPreserved(int32 X, int32 Y)
{
    if (!IsInside(X, Y) || MinimapTiles[TileKey(X, Y)].bPreserved)
    {
        return;
    }
    MinimapTiles[TileKey(X, Y)].bPreserved = true;
    SpawnMarker(SurfaceZCm(X, Y, 180.f), TEXT("Unresolved\nNot a discovery"), LoadBasicMesh(TEXT("/Engine/BasicShapes/Cone.Cone")), FVector(0.4f, 0.4f, 1.8f));
}

void AOUSurveyWorld::SetCurrentTile(int32 X, int32 Y)
{
    for (FOUMinimapTile& Marker : MinimapTiles)
    {
        Marker.bCurrent = Marker.X == X && Marker.Y == Y;
    }
}

void AOUSurveyWorld::GetMinimapTiles(TArray<FOUMinimapTile>& OutTiles) const
{
    OutTiles = MinimapTiles;
}
