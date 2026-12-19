#pragma once

// Portable local-file ingest for survey rasters, soil samples, and weather samples.
// Parses formats that do not need GDAL, NetCDF, GRIB, or HDF5:
//   ESRI ASCII Grid (.asc), simple CSV rasters, uncompressed grayscale TIFF/GeoTIFF,
//   soil CSV, weather CSV.
// Unreal-free so tools/test_survey_session.cpp exercises the same readers.
// This is labeled local-file ingest — not a validated sensor product, not GIS
// ground truth, not laboratory soil cores, not a certified weather product,
// and not a physical experiment.

#include <string>
#include <vector>

namespace OULocalIngest
{

enum class Kind
{
    Unknown,
    ProceduralUri,
    AsciiGrid,
    CsvRaster,
    UncompressedTiff,
    SoilCsv,
    WeatherCsv,
    Unsupported
};

struct RasterGrid
{
    int Cols = 0;
    int Rows = 0;
    std::vector<float> Values;
    float NoData = -9999.f;
    bool bHasNoData = false;
    std::string FormatName;
    std::string Notes;
    bool bValid = false;
};

struct SoilSample
{
    bool bValid = false;
    float YoungsModulusPa = 0.f;
    float PoissonRatio = 0.f;
    float BulkDensityKgPerM3 = 0.f;
    float Moisture = 0.f;
    std::string SourcePath;
    std::string Notes;
};

struct WeatherSample
{
    bool bValid = false;
    float TemperatureK = 0.f;
    float PressurePa = 0.f;
    float DensityKgPerM3 = 0.f;
    float WindMps = 0.f;
    bool bHasDensity = false;
    bool bHasWind = false;
    std::string Label;
    std::string SourcePath;
    std::string Notes;
};

bool IsProceduralUri(const std::string& Path);
bool FileExists(const std::string& Path);
Kind DetectKind(const std::string& Path);
const char* ToString(Kind Value);

bool LoadRasterFile(const std::string& Path, RasterGrid& Out, std::string& Error);
bool LoadSoilFile(const std::string& Path, SoilSample& Out, std::string& Error);
bool LoadWeatherFile(const std::string& Path, WeatherSample& Out, std::string& Error);

// Bilinear resample onto a square survey tile grid.
bool ResampleToSquare(const RasterGrid& Grid, int Resolution, std::vector<float>& OutHeights);

std::string FirstExisting(const std::vector<std::string>& Candidates);
std::string ClaimLimit();

} // namespace OULocalIngest
