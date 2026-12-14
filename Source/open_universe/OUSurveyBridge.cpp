#include "OUSurveyBridge.h"

namespace
{

std::string ToUtf8(const FString& Text)
{
    return std::string(TCHAR_TO_UTF8(*Text));
}

void CopyHeights(const TArray<float>& Source, std::vector<float>& Out)
{
    Out.resize(static_cast<std::size_t>(Source.Num()));
    for (int32 Index = 0; Index < Source.Num(); ++Index)
    {
        Out[static_cast<std::size_t>(Index)] = Source[Index];
    }
}

} // namespace

OULogic::Observation OUSurveyBridge::BuildObservationFromTiles(const FGeneratedTile& Elevation, const FGeneratedTile* Satellite, bool bCalibration)
{
    OULogic::Observation Obs;
    Obs.TileX = Elevation.Coordinate.X;
    Obs.TileY = Elevation.Coordinate.Y;
    Obs.Zoom = Elevation.Coordinate.Zoom;
    Obs.Crs = ToUtf8(Elevation.CoordinateReferenceSystem);
    if (Obs.Crs.empty())
    {
        Obs.Crs = "EPSG:3857";
    }
    Obs.LoadSeconds = Elevation.DataLoadSeconds;
    if (Satellite != nullptr)
    {
        Obs.LoadSeconds += Satellite->DataLoadSeconds;
    }
    for (const FString& Label : Elevation.SourceLabels)
    {
        Obs.SourceLabels.push_back(ToUtf8(Label));
    }
    if (Satellite != nullptr)
    {
        for (const FString& Label : Satellite->SourceLabels)
        {
            const std::string Converted = ToUtf8(Label);
            bool bAlready = false;
            for (const std::string& Existing : Obs.SourceLabels)
            {
                if (Existing == Converted)
                {
                    bAlready = true;
                    break;
                }
            }
            if (!bAlready)
            {
                Obs.SourceLabels.push_back(Converted);
            }
        }
    }

    std::vector<float> Heights;
    CopyHeights(Elevation.HeightValues, Heights);
    const OULogic::HeightStats Stats = OULogic::ComputeHeightStats(Heights);
    Obs.SampleCount = Stats.Count;
    Obs.MinHeight = Stats.MinHeight;
    Obs.MaxHeight = Stats.MaxHeight;
    Obs.MeanHeight = Stats.MeanHeight;
    Obs.StdDev = Stats.StdDev;
    Obs.bValidatedSensor = false;
    Obs.bHarnessArtifact = bCalibration;

    std::string Notes = "Procedural ingest fallback from the survey game. Not a validated sensor read.";
    if (Stats.NonFinite > 0)
    {
        Notes += " Non-finite samples were excluded from the stats.";
    }
    if (bCalibration)
    {
        Notes += " Labeled calibration spike added by the survey harness. Not a field measurement.";
    }
    if (Satellite != nullptr)
    {
        std::vector<float> SatelliteHeights;
        CopyHeights(Satellite->HeightValues, SatelliteHeights);
        Obs.SourceDisagreement = OULogic::NormalizedMeanAbsoluteDifference(Heights, SatelliteHeights);
        if (Obs.SourceDisagreement < 0.f)
        {
            Notes += " Source disagreement was not computed because the height grids did not match.";
        }
    }
    else
    {
        Notes += " No satellite tile was available for disagreement.";
    }
    Obs.MeasurementNotes = Notes;
    return Obs;
}
