#include "OUScanLayers.h"

#include <sstream>

namespace OUScanLayers
{

namespace
{

std::string TileKey(int TileX, int TileY, int Zoom)
{
    std::ostringstream Stream;
    Stream << "z" << Zoom << "/x" << TileX << "/y" << TileY;
    return Stream.str();
}

LayerRecord* FindMutable(
    std::vector<LayerRecord>& Layers,
    LayerKind Kind,
    int TileX,
    int TileY,
    int Zoom)
{
    for (LayerRecord& Layer : Layers)
    {
        if (Layer.Kind == Kind && Layer.TileX == TileX && Layer.TileY == TileY && Layer.Zoom == Zoom)
        {
            return &Layer;
        }
    }
    return nullptr;
}

} // namespace

const char* ToString(LayerKind Kind)
{
    switch (Kind)
    {
    case LayerKind::Base:
        return "Base";
    case LayerKind::Detail:
        return "Detail";
    }
    return "Base";
}

const LayerRecord* FindBase(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom)
{
    for (const LayerRecord& Layer : Layers)
    {
        if (Layer.Kind == LayerKind::Base && Layer.TileX == TileX && Layer.TileY == TileY && Layer.Zoom == Zoom)
        {
            return &Layer;
        }
    }
    return nullptr;
}

const LayerRecord* FindDetail(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom)
{
    for (const LayerRecord& Layer : Layers)
    {
        if (Layer.Kind == LayerKind::Detail && Layer.TileX == TileX && Layer.TileY == TileY && Layer.Zoom == Zoom)
        {
            return &Layer;
        }
    }
    return nullptr;
}

bool HasDetail(const std::vector<LayerRecord>& Layers, int TileX, int TileY, int Zoom)
{
    return FindDetail(Layers, TileX, TileY, Zoom) != nullptr;
}

bool EnsureBaseLayer(
    std::vector<LayerRecord>& Layers,
    int TileX,
    int TileY,
    int Zoom,
    int Resolution,
    int SampleCount,
    const std::string& SourceLabel,
    std::string& OutLimit)
{
    if (SampleCount <= 0)
    {
        OutLimit = "A base layer requires observed samples. Missing data stays missing.";
        return false;
    }
    if (LayerRecord* Existing = FindMutable(Layers, LayerKind::Base, TileX, TileY, Zoom))
    {
        if (SampleCount > Existing->SampleCount)
        {
            Existing->SampleCount = SampleCount;
        }
        if (Resolution > Existing->Resolution)
        {
            Existing->Resolution = Resolution;
        }
        OutLimit = ClaimLimit();
        return true;
    }

    LayerRecord Base;
    Base.Id = "base." + TileKey(TileX, TileY, Zoom);
    Base.Kind = LayerKind::Base;
    Base.TileX = TileX;
    Base.TileY = TileY;
    Base.Zoom = Zoom;
    Base.Resolution = Resolution > 0 ? Resolution : 16;
    Base.SampleCount = SampleCount;
    Base.SourceLabel = SourceLabel.empty() ? "survey.base" : SourceLabel;
    Base.ObservationNotes =
        "Coarse base-layer observation recorded for " + TileKey(TileX, TileY, Zoom)
        + " at resolution " + std::to_string(Base.Resolution) + ".";
    Base.InterpretationNotes =
        "Base layer is the foundation map for later higher-quality scan detail. It is not a validated sensor product.";
    Base.bAuthorized = true;
    Base.bExecuted = true;
    Layers.push_back(Base);
    OutLimit = ClaimLimit();
    return true;
}

bool ContributeDetail(
    std::vector<LayerRecord>& Layers,
    int TileX,
    int TileY,
    int Zoom,
    int DetailResolution,
    int SampleCount,
    const std::string& SourceLabel,
    LayerRecord& OutDetail,
    std::string& OutLimit)
{
    const LayerRecord* Base = FindBase(Layers, TileX, TileY, Zoom);
    if (Base == nullptr)
    {
        OutLimit = "Scan detail requires an existing base layer on this tile. " + ClaimLimit();
        return false;
    }
    if (HasDetail(Layers, TileX, TileY, Zoom))
    {
        OutLimit = "This tile already has an authorized detail overlay. " + ClaimLimit();
        return false;
    }
    if (SampleCount <= 0)
    {
        OutLimit = "A detail scan requires observed samples. Missing data stays missing.";
        return false;
    }
    if (DetailResolution <= Base->Resolution)
    {
        OutLimit =
            "Detail resolution must exceed the base-layer resolution ("
            + std::to_string(Base->Resolution) + "). " + ClaimLimit();
        return false;
    }

    LayerRecord Detail;
    Detail.Id = "detail." + TileKey(TileX, TileY, Zoom);
    Detail.Kind = LayerKind::Detail;
    Detail.TileX = TileX;
    Detail.TileY = TileY;
    Detail.Zoom = Zoom;
    Detail.Resolution = DetailResolution;
    Detail.SampleCount = SampleCount;
    Detail.SourceLabel = SourceLabel.empty() ? "survey.detail_scan" : SourceLabel;
    Detail.ObservationNotes =
        "Higher-quality scan detail recorded over base " + Base->Id
        + ". Base resolution " + std::to_string(Base->Resolution)
        + ", detail resolution " + std::to_string(DetailResolution)
        + ", samples " + std::to_string(SampleCount) + ".";
    Detail.InterpretationNotes =
        "Detail overlays refine the foundation map for this tile. They do not delete the base layer, "
        "do not unlock a tech tree, and are not independent physical validation.";
    Detail.bAuthorized = true;
    Detail.bExecuted = true;
    Layers.push_back(Detail);
    OutDetail = Detail;
    OutLimit = ClaimLimit();
    return true;
}

Coverage Summarize(const std::vector<LayerRecord>& Layers)
{
    Coverage Out;
    for (const LayerRecord& Layer : Layers)
    {
        if (Layer.Kind == LayerKind::Base)
        {
            ++Out.BaseTiles;
            if (HasDetail(Layers, Layer.TileX, Layer.TileY, Layer.Zoom))
            {
                ++Out.TilesWithBoth;
            }
        }
        else if (Layer.Kind == LayerKind::Detail)
        {
            ++Out.DetailTiles;
        }
    }
    return Out;
}

std::string DescribeLayer(const LayerRecord& Layer)
{
    std::ostringstream Stream;
    Stream << ToString(Layer.Kind) << " '" << Layer.Id << "' at z" << Layer.Zoom
           << "/x" << Layer.TileX << "/y" << Layer.TileY
           << " res " << Layer.Resolution
           << " samples " << Layer.SampleCount
           << " source " << (Layer.SourceLabel.empty() ? "none" : Layer.SourceLabel)
           << ". Observation: " << Layer.ObservationNotes
           << " Interpretation: " << Layer.InterpretationNotes;
    return Stream.str();
}

std::string DescribeCoverage(const Coverage& Item)
{
    std::ostringstream Stream;
    Stream << "Scan coverage: base tiles " << Item.BaseTiles
           << ", detail overlays " << Item.DetailTiles
           << ", tiles with both " << Item.TilesWithBoth
           << ". Base is the foundation map; detail is a higher-quality overlay.";
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Base and detail scan layers are authorized survey twin records. A detail overlay refines the foundation map for a tile; it is not GIS ground truth, not a discovery, and not a physical experiment.";
}

} // namespace OUScanLayers
