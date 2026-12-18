#pragma once

// Portable base-layer vs scan-detail records for the survey twin.
// The base layer is the coarse foundation map. Detail contributions are higher-quality
// overlays for specific tiles — not a replacement of the base, not GIS ground truth,
// and not independent physical validation.
// Unreal-free so rules tests exercise the same records without the engine.

#include <string>
#include <vector>

namespace OUScanLayers
{

enum class LayerKind
{
    Base,
    Detail
};

const char* ToString(LayerKind Kind);

struct LayerRecord
{
    std::string Id;
    LayerKind Kind = LayerKind::Base;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    int Resolution = 0;
    int SampleCount = 0;
    std::string SourceLabel;
    std::string ObservationNotes;
    std::string InterpretationNotes;
    bool bAuthorized = false;
    bool bExecuted = false;
};

struct Coverage
{
    int BaseTiles = 0;
    int DetailTiles = 0;
    int TilesWithBoth = 0;
};

// Register a coarse base observation for a tile. Idempotent per tile key.
bool EnsureBaseLayer(
    std::vector<LayerRecord>& Layers,
    int TileX,
    int TileY,
    int Zoom,
    int Resolution,
    int SampleCount,
    const std::string& SourceLabel,
    std::string& OutLimit);

// Authorize a higher-quality detail overlay. Requires an existing base layer on the tile
// and a detail resolution strictly greater than the base resolution.
bool ContributeDetail(
    std::vector<LayerRecord>& Layers,
    int TileX,
    int TileY,
    int Zoom,
    int DetailResolution,
    int SampleCount,
    const std::string& SourceLabel,
    LayerRecord& OutDetail,
    std::string& OutLimit);

const LayerRecord* FindBase(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom);
const LayerRecord* FindDetail(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom);
bool HasDetail(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom);
Coverage Summarize(const std::vector<LayerRecord>& Layers);
std::string DescribeLayer(const LayerRecord& Layer);
std::string DescribeCoverage(const Coverage& Item);
std::string ClaimLimit();

} // namespace OUScanLayers
