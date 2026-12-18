#include "OUCommunityPack.h"

#include <cctype>
#include <sstream>

namespace OUCommunityPack
{
namespace
{

std::string Escape(const std::string& Value)
{
    std::string Out;
    Out.reserve(Value.size() + 8);
    for (const char Char : Value)
    {
        switch (Char)
        {
        case '\\':
            Out += "\\\\";
            break;
        case '"':
            Out += "\\\"";
            break;
        case '\n':
            Out += "\\n";
            break;
        case '\r':
            Out += "\\r";
            break;
        case '\t':
            Out += "\\t";
            break;
        default:
            Out += Char;
            break;
        }
    }
    return Out;
}

std::string Unescape(const std::string& Value)
{
    std::string Out;
    Out.reserve(Value.size());
    for (size_t Index = 0; Index < Value.size(); ++Index)
    {
        if (Value[Index] == '\\' && Index + 1 < Value.size())
        {
            const char Next = Value[Index + 1];
            if (Next == 'n')
            {
                Out += '\n';
            }
            else if (Next == 'r')
            {
                Out += '\r';
            }
            else if (Next == 't')
            {
                Out += '\t';
            }
            else
            {
                Out += Next;
            }
            ++Index;
            continue;
        }
        Out += Value[Index];
    }
    return Out;
}

void SkipWs(const std::string& Text, size_t& Index)
{
    while (Index < Text.size() && std::isspace(static_cast<unsigned char>(Text[Index])))
    {
        ++Index;
    }
}

bool Match(const std::string& Text, size_t& Index, char Expected)
{
    SkipWs(Text, Index);
    if (Index >= Text.size() || Text[Index] != Expected)
    {
        return false;
    }
    ++Index;
    return true;
}

bool ParseString(const std::string& Text, size_t& Index, std::string& Out)
{
    SkipWs(Text, Index);
    if (Index >= Text.size() || Text[Index] != '"')
    {
        return false;
    }
    ++Index;
    std::string Raw;
    while (Index < Text.size())
    {
        if (Text[Index] == '\\' && Index + 1 < Text.size())
        {
            Raw.push_back(Text[Index]);
            Raw.push_back(Text[Index + 1]);
            Index += 2;
            continue;
        }
        if (Text[Index] == '"')
        {
            ++Index;
            Out = Unescape(Raw);
            return true;
        }
        Raw.push_back(Text[Index]);
        ++Index;
    }
    return false;
}

bool FindObjectEnd(const std::string& Text, size_t Start, size_t& End)
{
    if (Start >= Text.size() || Text[Start] != '{')
    {
        return false;
    }
    int Depth = 0;
    bool bInString = false;
    for (size_t Index = Start; Index < Text.size(); ++Index)
    {
        const char Char = Text[Index];
        if (bInString)
        {
            if (Char == '\\' && Index + 1 < Text.size())
            {
                ++Index;
                continue;
            }
            if (Char == '"')
            {
                bInString = false;
            }
            continue;
        }
        if (Char == '"')
        {
            bInString = true;
            continue;
        }
        if (Char == '{')
        {
            ++Depth;
        }
        else if (Char == '}')
        {
            --Depth;
            if (Depth == 0)
            {
                End = Index + 1;
                return true;
            }
        }
    }
    return false;
}

bool ExtractStringField(const std::string& Object, const char* Key, std::string& Out)
{
    const std::string Needle = std::string("\"") + Key + "\"";
    size_t Index = Object.find(Needle);
    if (Index == std::string::npos)
    {
        Out.clear();
        return false;
    }
    Index += Needle.size();
    if (!Match(Object, Index, ':'))
    {
        return false;
    }
    return ParseString(Object, Index, Out);
}

bool ExtractIntField(const std::string& Object, const char* Key, int& Out)
{
    const std::string Needle = std::string("\"") + Key + "\"";
    size_t Index = Object.find(Needle);
    if (Index == std::string::npos)
    {
        return false;
    }
    Index += Needle.size();
    if (!Match(Object, Index, ':'))
    {
        return false;
    }
    SkipWs(Object, Index);
    size_t End = Index;
    if (End < Object.size() && (Object[End] == '-' || Object[End] == '+'))
    {
        ++End;
    }
    while (End < Object.size() && std::isdigit(static_cast<unsigned char>(Object[End])))
    {
        ++End;
    }
    if (End == Index)
    {
        return false;
    }
    Out = std::stoi(Object.substr(Index, End - Index));
    return true;
}

bool ExtractBoolField(const std::string& Object, const char* Key, bool& Out)
{
    const std::string Needle = std::string("\"") + Key + "\"";
    size_t Index = Object.find(Needle);
    if (Index == std::string::npos)
    {
        return false;
    }
    Index += Needle.size();
    if (!Match(Object, Index, ':'))
    {
        return false;
    }
    SkipWs(Object, Index);
    if (Object.compare(Index, 4, "true") == 0)
    {
        Out = true;
        return true;
    }
    if (Object.compare(Index, 5, "false") == 0)
    {
        Out = false;
        return true;
    }
    return false;
}

std::string SerializeLayer(const OUScanLayers::LayerRecord& Layer)
{
    std::ostringstream Stream;
    Stream << "{\"id\":\"" << Escape(Layer.Id) << "\""
           << ",\"kind\":\"" << OUScanLayers::ToString(Layer.Kind) << "\""
           << ",\"tile_x\":" << Layer.TileX
           << ",\"tile_y\":" << Layer.TileY
           << ",\"zoom\":" << Layer.Zoom
           << ",\"resolution\":" << Layer.Resolution
           << ",\"sample_count\":" << Layer.SampleCount
           << ",\"source\":\"" << Escape(Layer.SourceLabel) << "\""
           << ",\"observation\":\"" << Escape(Layer.ObservationNotes) << "\""
           << ",\"interpretation\":\"" << Escape(Layer.InterpretationNotes) << "\""
           << ",\"authorized\":" << (Layer.bAuthorized ? "true" : "false")
           << ",\"executed\":" << (Layer.bExecuted ? "true" : "false")
           << "}";
    return Stream.str();
}

bool ParseLayerObject(const std::string& Object, OUScanLayers::LayerRecord& Out)
{
    Out = OUScanLayers::LayerRecord();
    std::string Kind;
    if (!ExtractStringField(Object, "id", Out.Id)
        || !ExtractStringField(Object, "kind", Kind)
        || !ExtractIntField(Object, "tile_x", Out.TileX)
        || !ExtractIntField(Object, "tile_y", Out.TileY))
    {
        return false;
    }
    Out.Kind = (Kind == "Detail") ? OUScanLayers::LayerKind::Detail : OUScanLayers::LayerKind::Base;
    ExtractIntField(Object, "zoom", Out.Zoom);
    ExtractIntField(Object, "resolution", Out.Resolution);
    ExtractIntField(Object, "sample_count", Out.SampleCount);
    ExtractStringField(Object, "source", Out.SourceLabel);
    ExtractStringField(Object, "observation", Out.ObservationNotes);
    ExtractStringField(Object, "interpretation", Out.InterpretationNotes);
    ExtractBoolField(Object, "authorized", Out.bAuthorized);
    ExtractBoolField(Object, "executed", Out.bExecuted);
    return true;
}

bool ParseObjectArray(const std::string& Json, const char* Key, std::vector<std::string>& OutObjects)
{
    const std::string Needle = std::string("\"") + Key + "\"";
    size_t Index = Json.find(Needle);
    OutObjects.clear();
    if (Index == std::string::npos)
    {
        return true;
    }
    Index += Needle.size();
    if (!Match(Json, Index, ':') || !Match(Json, Index, '['))
    {
        return false;
    }
    SkipWs(Json, Index);
    if (Index < Json.size() && Json[Index] == ']')
    {
        return true;
    }
    while (Index < Json.size())
    {
        size_t End = 0;
        if (!FindObjectEnd(Json, Index, End))
        {
            return false;
        }
        OutObjects.push_back(Json.substr(Index, End - Index));
        Index = End;
        SkipWs(Json, Index);
        if (Index < Json.size() && Json[Index] == ',')
        {
            ++Index;
            SkipWs(Json, Index);
            continue;
        }
        return Match(Json, Index, ']');
    }
    return false;
}

} // namespace

Pack BuildFromLayers(
    const std::vector<OUScanLayers::LayerRecord>& Layers,
    const std::string& PackId,
    const std::string& Title,
    const std::string& AuthorLabel,
    const std::string& CreatedAtUtc,
    const std::string& Notes)
{
    Pack Item;
    Item.PackId = PackId.empty() ? "pack.unnamed" : PackId;
    Item.Title = Title.empty() ? "Community scan detail pack" : Title;
    Item.AuthorLabel = AuthorLabel.empty() ? "survey.contributor" : AuthorLabel;
    Item.CreatedAtUtc = CreatedAtUtc.empty() ? "unspecified-time" : CreatedAtUtc;
    Item.Notes = Notes;

    for (const OUScanLayers::LayerRecord& Layer : Layers)
    {
        if (Layer.Kind != OUScanLayers::LayerKind::Detail)
        {
            continue;
        }
        Item.Layers.push_back(Layer);
        if (OUScanLayers::FindBase(Item.Layers, Layer.TileX, Layer.TileY, Layer.Zoom) == nullptr)
        {
            if (const OUScanLayers::LayerRecord* Base = OUScanLayers::FindBase(Layers, Layer.TileX, Layer.TileY, Layer.Zoom))
            {
                Item.Layers.push_back(*Base);
            }
        }
    }
    return Item;
}

std::string SerializePack(const Pack& Item)
{
    std::ostringstream Stream;
    Stream << "{\"format\":\"ou_community_pack_v1\""
           << ",\"pack_id\":\"" << Escape(Item.PackId) << "\""
           << ",\"title\":\"" << Escape(Item.Title) << "\""
           << ",\"author\":\"" << Escape(Item.AuthorLabel) << "\""
           << ",\"created_at\":\"" << Escape(Item.CreatedAtUtc) << "\""
           << ",\"notes\":\"" << Escape(Item.Notes) << "\""
           << ",\"claim_limit\":\"" << Escape(ClaimLimit()) << "\""
           << ",\"layers\":[";
    for (size_t Index = 0; Index < Item.Layers.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeLayer(Item.Layers[Index]);
    }
    Stream << "]}";
    return Stream.str();
}

bool ParsePack(const std::string& Json, Pack& Out, std::string& OutError)
{
    Out = Pack();
    if (Json.find("\"format\":\"ou_community_pack_v1\"") == std::string::npos)
    {
        OutError = "Unsupported or missing community pack format.";
        return false;
    }
    if (!ExtractStringField(Json, "pack_id", Out.PackId))
    {
        OutError = "Community pack is missing pack_id.";
        return false;
    }
    ExtractStringField(Json, "title", Out.Title);
    ExtractStringField(Json, "author", Out.AuthorLabel);
    ExtractStringField(Json, "created_at", Out.CreatedAtUtc);
    ExtractStringField(Json, "notes", Out.Notes);

    std::vector<std::string> LayerObjects;
    if (!ParseObjectArray(Json, "layers", LayerObjects))
    {
        OutError = "Community pack layers array is malformed.";
        return false;
    }
    for (const std::string& Object : LayerObjects)
    {
        OUScanLayers::LayerRecord Layer;
        if (!ParseLayerObject(Object, Layer))
        {
            OutError = "Failed to parse a community pack layer.";
            return false;
        }
        Out.Layers.push_back(Layer);
    }
    OutError.clear();
    return true;
}

bool MergePack(
    const Pack& Item,
    std::vector<OUScanLayers::LayerRecord>& InOutLayers,
    MergeResult& OutResult,
    std::string& OutLimit)
{
    OutResult = MergeResult();
    if (Item.Layers.empty())
    {
        OutLimit = "Community pack has no layers to merge. " + ClaimLimit();
        return false;
    }

    // First pass: optional base fill for missing foundation tiles.
    for (const OUScanLayers::LayerRecord& Layer : Item.Layers)
    {
        if (Layer.Kind != OUScanLayers::LayerKind::Base)
        {
            continue;
        }
        if (OUScanLayers::FindBase(InOutLayers, Layer.TileX, Layer.TileY, Layer.Zoom) != nullptr)
        {
            ++OutResult.Skipped;
            OutResult.Notes.push_back("Skipped pack base for tile that already has a local base.");
            continue;
        }
        OUScanLayers::LayerRecord Copy = Layer;
        Copy.SourceLabel = Copy.SourceLabel.empty() ? "community.pack.base" : Copy.SourceLabel;
        Copy.InterpretationNotes =
            Copy.InterpretationNotes + " Imported as foundation context from community pack '" + Item.PackId + "'.";
        Copy.bAuthorized = true;
        Copy.bExecuted = true;
        InOutLayers.push_back(Copy);
        ++OutResult.BasesAdded;
    }

    // Second pass: detail overlays that refine existing (or just-imported) bases.
    int DetailsAttempted = 0;
    for (const OUScanLayers::LayerRecord& Layer : Item.Layers)
    {
        if (Layer.Kind != OUScanLayers::LayerKind::Detail)
        {
            continue;
        }
        ++DetailsAttempted;
        if (OUScanLayers::HasDetail(InOutLayers, Layer.TileX, Layer.TileY, Layer.Zoom))
        {
            ++OutResult.Skipped;
            OutResult.Notes.push_back("Skipped pack detail: local detail already present.");
            continue;
        }
        const OUScanLayers::LayerRecord* Base = OUScanLayers::FindBase(InOutLayers, Layer.TileX, Layer.TileY, Layer.Zoom);
        if (Base == nullptr)
        {
            ++OutResult.Skipped;
            OutResult.Notes.push_back("Skipped pack detail: no local base foundation on tile.");
            continue;
        }
        if (Layer.Resolution <= Base->Resolution)
        {
            ++OutResult.Skipped;
            OutResult.Notes.push_back("Skipped pack detail: resolution does not exceed local base.");
            continue;
        }
        OUScanLayers::LayerRecord Copy = Layer;
        Copy.Id = Copy.Id.empty() ? ("detail.community." + Item.PackId) : Copy.Id;
        Copy.SourceLabel = Copy.SourceLabel.empty() ? "community.pack.detail" : Copy.SourceLabel;
        Copy.InterpretationNotes =
            Copy.InterpretationNotes + " Merged from community pack '" + Item.PackId + "'. Base layer stays local.";
        Copy.bAuthorized = true;
        Copy.bExecuted = true;
        InOutLayers.push_back(Copy);
        ++OutResult.DetailsAdded;
    }

    if (DetailsAttempted == 0 && OutResult.BasesAdded == 0)
    {
        OutLimit = "Community pack contained no usable base or detail layers. " + ClaimLimit();
        return false;
    }
    if (OutResult.DetailsAdded == 0 && OutResult.BasesAdded == 0)
    {
        OutLimit = "No community pack layers were merged (all skipped). " + ClaimLimit();
        return false;
    }
    OutLimit = ClaimLimit();
    return true;
}

std::string DescribePack(const Pack& Item)
{
    std::ostringstream Stream;
    int Bases = 0;
    int Details = 0;
    for (const OUScanLayers::LayerRecord& Layer : Item.Layers)
    {
        if (Layer.Kind == OUScanLayers::LayerKind::Base)
        {
            ++Bases;
        }
        else if (Layer.Kind == OUScanLayers::LayerKind::Detail)
        {
            ++Details;
        }
    }
    Stream << "Community pack '" << Item.PackId << "' (" << Item.Title << ") by "
           << Item.AuthorLabel << " at " << Item.CreatedAtUtc
           << " | base " << Bases << " detail " << Details
           << ". " << (Item.Notes.empty() ? "No notes." : Item.Notes);
    return Stream.str();
}

std::string ClaimLimit()
{
    return "A community scan-detail pack is a shareable survey twin overlay package. Merging it is an authorized local claim only. It is not an online workshop sync, not GIS ground truth, and not a physical experiment.";
}

} // namespace OUCommunityPack
