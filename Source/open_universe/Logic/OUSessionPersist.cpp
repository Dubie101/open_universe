#include "OUSessionPersist.h"

#include <cctype>
#include <sstream>

namespace OUSessionPersist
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

const char* StatusName(OULifecycle::EstablishmentStatus Status)
{
    return OULifecycle::ToString(Status);
}

OULifecycle::EstablishmentStatus StatusFromName(const std::string& Name)
{
    if (Name == "Established")
    {
        return OULifecycle::EstablishmentStatus::Established;
    }
    if (Name == "Prototype")
    {
        return OULifecycle::EstablishmentStatus::Prototype;
    }
    return OULifecycle::EstablishmentStatus::Unspecified;
}

const char* KindName(OULifecycle::RecordKind Kind)
{
    return OULifecycle::ToString(Kind);
}

OULifecycle::RecordKind KindFromName(const std::string& Name)
{
    if (Name == "Part")
    {
        return OULifecycle::RecordKind::Part;
    }
    return OULifecycle::RecordKind::Facility;
}

const char* HypothesisStatusName(OUResearch::HypothesisStatus Status)
{
    return OUResearch::ToString(Status);
}

OUResearch::HypothesisStatus HypothesisStatusFromName(const std::string& Name)
{
    if (Name == "Challenged")
    {
        return OUResearch::HypothesisStatus::Challenged;
    }
    if (Name == "ReplicationNoted")
    {
        return OUResearch::HypothesisStatus::ReplicationNoted;
    }
    if (Name == "Withdrawn")
    {
        return OUResearch::HypothesisStatus::Withdrawn;
    }
    return OUResearch::HypothesisStatus::Open;
}

std::string SerializeLifecycle(const OULifecycle::LifecycleRecord& Record)
{
    std::ostringstream Stream;
    Stream << "{\"id\":\"" << Escape(Record.Id) << "\""
           << ",\"kind\":\"" << KindName(Record.Kind) << "\""
           << ",\"status\":\"" << StatusName(Record.Status) << "\""
           << ",\"tile_x\":" << Record.TileX
           << ",\"tile_y\":" << Record.TileY
           << ",\"zoom\":" << Record.Zoom
           << ",\"display_name\":\"" << Escape(Record.DisplayName) << "\""
           << ",\"observation\":\"" << Escape(Record.ObservationNotes) << "\""
           << ",\"interpretation\":\"" << Escape(Record.InterpretationNotes) << "\""
           << ",\"establish_decided\":" << (Record.bEstablishDecided ? "true" : "false")
           << ",\"establish_authorized\":" << (Record.bEstablishAuthorized ? "true" : "false")
           << ",\"establish_executed\":" << (Record.bEstablishExecuted ? "true" : "false")
           << "}";
    return Stream.str();
}

std::string SerializeSocket(const OUPartRegistry::Socket& Item)
{
    std::ostringstream Stream;
    Stream << "{\"name\":\"" << Escape(Item.Name) << "\""
           << ",\"tag\":\"" << Escape(Item.CompatibleTag) << "\""
           << ",\"notes\":\"" << Escape(Item.Notes) << "\"}";
    return Stream.str();
}

std::string SerializeStrings(const std::vector<std::string>& Values)
{
    std::ostringstream Stream;
    Stream << "[";
    for (size_t Index = 0; Index < Values.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << "\"" << Escape(Values[Index]) << "\"";
    }
    Stream << "]";
    return Stream.str();
}

std::string SerializeHypothesis(const OUResearch::Hypothesis& Item)
{
    std::ostringstream Stream;
    Stream << "{\"id\":\"" << Escape(Item.Id) << "\""
           << ",\"statement\":\"" << Escape(Item.Statement) << "\""
           << ",\"observation_fingerprint\":\"" << Escape(Item.ObservationFingerprint) << "\""
           << ",\"tile_x\":" << Item.TileX
           << ",\"tile_y\":" << Item.TileY
           << ",\"zoom\":" << Item.Zoom
           << ",\"status\":\"" << HypothesisStatusName(Item.Status) << "\""
           << ",\"challenges\":" << SerializeStrings(Item.Challenges)
           << ",\"replication_notes\":" << SerializeStrings(Item.ReplicationNotes)
           << ",\"filed_decided\":" << (Item.bFiledDecided ? "true" : "false")
           << ",\"filed_authorized\":" << (Item.bFiledAuthorized ? "true" : "false")
           << ",\"filed_executed\":" << (Item.bFiledExecuted ? "true" : "false")
           << ",\"replication_decided\":" << (Item.bReplicationDecided ? "true" : "false")
           << ",\"replication_authorized\":" << (Item.bReplicationAuthorized ? "true" : "false")
           << ",\"replication_executed\":" << (Item.bReplicationExecuted ? "true" : "false")
           << "}";
    return Stream.str();
}

std::string SerializeMount(const OUPartRegistry::MountRecord& Item)
{
    std::ostringstream Stream;
    Stream << "{\"mount_id\":\"" << Escape(Item.MountId) << "\""
           << ",\"part_id\":\"" << Escape(Item.PartId) << "\""
           << ",\"facility_id\":\"" << Escape(Item.FacilityId) << "\""
           << ",\"socket_name\":\"" << Escape(Item.SocketName) << "\""
           << ",\"tile_x\":" << Item.TileX
           << ",\"tile_y\":" << Item.TileY
           << ",\"zoom\":" << Item.Zoom
           << ",\"observation\":\"" << Escape(Item.ObservationNotes) << "\""
           << ",\"interpretation\":\"" << Escape(Item.InterpretationNotes) << "\"}";
    return Stream.str();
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
        const char Char = Text[Index++];
        if (Char == '\\')
        {
            if (Index >= Text.size())
            {
                return false;
            }
            Raw += '\\';
            Raw += Text[Index++];
            continue;
        }
        if (Char == '"')
        {
            Out = Unescape(Raw);
            return true;
        }
        Raw += Char;
    }
    return false;
}

bool ParseBool(const std::string& Text, size_t& Index, bool& Out)
{
    SkipWs(Text, Index);
    if (Text.compare(Index, 4, "true") == 0)
    {
        Index += 4;
        Out = true;
        return true;
    }
    if (Text.compare(Index, 5, "false") == 0)
    {
        Index += 5;
        Out = false;
        return true;
    }
    return false;
}

bool ParseInt(const std::string& Text, size_t& Index, int& Out)
{
    SkipWs(Text, Index);
    size_t Start = Index;
    if (Index < Text.size() && (Text[Index] == '-' || Text[Index] == '+'))
    {
        ++Index;
    }
    if (Index >= Text.size() || !std::isdigit(static_cast<unsigned char>(Text[Index])))
    {
        return false;
    }
    while (Index < Text.size() && std::isdigit(static_cast<unsigned char>(Text[Index])))
    {
        ++Index;
    }
    Out = std::stoi(Text.substr(Start, Index - Start));
    return true;
}

bool FindObjectEnd(const std::string& Text, size_t Start, size_t& OutEnd)
{
    if (Start >= Text.size() || Text[Start] != '{')
    {
        return false;
    }
    int Depth = 0;
    bool bInString = false;
    bool bEscape = false;
    for (size_t Index = Start; Index < Text.size(); ++Index)
    {
        const char Char = Text[Index];
        if (bInString)
        {
            if (bEscape)
            {
                bEscape = false;
                continue;
            }
            if (Char == '\\')
            {
                bEscape = true;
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
                OutEnd = Index + 1;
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
    return ParseInt(Object, Index, Out);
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
    return ParseBool(Object, Index, Out);
}

bool ExtractStringArrayField(const std::string& Object, const char* Key, std::vector<std::string>& Out)
{
    const std::string Needle = std::string("\"") + Key + "\"";
    size_t Index = Object.find(Needle);
    if (Index == std::string::npos)
    {
        Out.clear();
        return true;
    }
    Index += Needle.size();
    if (!Match(Object, Index, ':') || !Match(Object, Index, '['))
    {
        return false;
    }
    Out.clear();
    SkipWs(Object, Index);
    if (Index < Object.size() && Object[Index] == ']')
    {
        ++Index;
        return true;
    }
    while (Index < Object.size())
    {
        std::string Value;
        if (!ParseString(Object, Index, Value))
        {
            return false;
        }
        Out.push_back(Value);
        SkipWs(Object, Index);
        if (Index < Object.size() && Object[Index] == ',')
        {
            ++Index;
            continue;
        }
        return Match(Object, Index, ']');
    }
    return false;
}

bool ParseLifecycleObject(const std::string& Object, OULifecycle::LifecycleRecord& Out)
{
    std::string Kind;
    std::string Status;
    if (!ExtractStringField(Object, "id", Out.Id)
        || !ExtractStringField(Object, "kind", Kind)
        || !ExtractStringField(Object, "status", Status)
        || !ExtractIntField(Object, "tile_x", Out.TileX)
        || !ExtractIntField(Object, "tile_y", Out.TileY)
        || !ExtractIntField(Object, "zoom", Out.Zoom)
        || !ExtractStringField(Object, "display_name", Out.DisplayName))
    {
        return false;
    }
    ExtractStringField(Object, "observation", Out.ObservationNotes);
    ExtractStringField(Object, "interpretation", Out.InterpretationNotes);
    ExtractBoolField(Object, "establish_decided", Out.bEstablishDecided);
    ExtractBoolField(Object, "establish_authorized", Out.bEstablishAuthorized);
    ExtractBoolField(Object, "establish_executed", Out.bEstablishExecuted);
    Out.Kind = KindFromName(Kind);
    Out.Status = StatusFromName(Status);
    return true;
}

bool ParseSocketArray(const std::string& Object, std::vector<OUPartRegistry::Socket>& Out)
{
    const std::string Needle = "\"sockets\"";
    size_t Index = Object.find(Needle);
    Out.clear();
    if (Index == std::string::npos)
    {
        return true;
    }
    Index += Needle.size();
    if (!Match(Object, Index, ':') || !Match(Object, Index, '['))
    {
        return false;
    }
    SkipWs(Object, Index);
    if (Index < Object.size() && Object[Index] == ']')
    {
        ++Index;
        return true;
    }
    while (Index < Object.size())
    {
        size_t End = 0;
        if (!FindObjectEnd(Object, Index, End))
        {
            return false;
        }
        const std::string SocketObject = Object.substr(Index, End - Index);
        OUPartRegistry::Socket Socket;
        if (!ExtractStringField(SocketObject, "name", Socket.Name)
            || !ExtractStringField(SocketObject, "tag", Socket.CompatibleTag))
        {
            return false;
        }
        ExtractStringField(SocketObject, "notes", Socket.Notes);
        Out.push_back(Socket);
        Index = End;
        SkipWs(Object, Index);
        if (Index < Object.size() && Object[Index] == ',')
        {
            ++Index;
            SkipWs(Object, Index);
            continue;
        }
        return Match(Object, Index, ']');
    }
    return false;
}

bool ParsePartObject(const std::string& Object, OUPartRegistry::CommittedPart& Out)
{
    Out = OUPartRegistry::CommittedPart();
    std::string Status;
    if (!ExtractStringField(Object, "part_id", Out.Definition.PartId)
        || !ExtractStringField(Object, "display_name", Out.Definition.DisplayName)
        || !ExtractStringField(Object, "commit_fingerprint", Out.CommitFingerprint))
    {
        return false;
    }
    ExtractStringField(Object, "version", Out.Definition.Version);
    ExtractStringField(Object, "mesh_label", Out.Definition.MeshLabel);
    ExtractIntField(Object, "tile_x", Out.Definition.TileX);
    ExtractIntField(Object, "tile_y", Out.Definition.TileY);
    ExtractIntField(Object, "zoom", Out.Definition.Zoom);
    ExtractStringField(Object, "observation", Out.Definition.ObservationNotes);
    ExtractStringField(Object, "interpretation", Out.Definition.InterpretationNotes);
    ParseSocketArray(Object, Out.Definition.Sockets);
    Out.Definition.bActive = false;

    Out.Lifecycle.Id = Out.Definition.PartId;
    Out.Lifecycle.Kind = OULifecycle::RecordKind::Part;
    Out.Lifecycle.TileX = Out.Definition.TileX;
    Out.Lifecycle.TileY = Out.Definition.TileY;
    Out.Lifecycle.Zoom = Out.Definition.Zoom;
    Out.Lifecycle.DisplayName = Out.Definition.DisplayName;
    Out.Lifecycle.ObservationNotes = Out.Definition.ObservationNotes;
    Out.Lifecycle.InterpretationNotes = Out.Definition.InterpretationNotes;
    if (ExtractStringField(Object, "lifecycle_status", Status))
    {
        Out.Lifecycle.Status = StatusFromName(Status);
    }
    else
    {
        Out.Lifecycle.Status = OULifecycle::EstablishmentStatus::Prototype;
    }
    ExtractBoolField(Object, "establish_decided", Out.Lifecycle.bEstablishDecided);
    ExtractBoolField(Object, "establish_authorized", Out.Lifecycle.bEstablishAuthorized);
    ExtractBoolField(Object, "establish_executed", Out.Lifecycle.bEstablishExecuted);
    return true;
}

bool ParseHypothesisObject(const std::string& Object, OUResearch::Hypothesis& Out)
{
    Out = OUResearch::Hypothesis();
    std::string Status;
    if (!ExtractStringField(Object, "id", Out.Id)
        || !ExtractStringField(Object, "statement", Out.Statement)
        || !ExtractIntField(Object, "tile_x", Out.TileX)
        || !ExtractIntField(Object, "tile_y", Out.TileY))
    {
        return false;
    }
    ExtractStringField(Object, "observation_fingerprint", Out.ObservationFingerprint);
    ExtractIntField(Object, "zoom", Out.Zoom);
    if (ExtractStringField(Object, "status", Status))
    {
        Out.Status = HypothesisStatusFromName(Status);
    }
    ExtractStringArrayField(Object, "challenges", Out.Challenges);
    ExtractStringArrayField(Object, "replication_notes", Out.ReplicationNotes);
    ExtractBoolField(Object, "filed_decided", Out.bFiledDecided);
    ExtractBoolField(Object, "filed_authorized", Out.bFiledAuthorized);
    ExtractBoolField(Object, "filed_executed", Out.bFiledExecuted);
    ExtractBoolField(Object, "replication_decided", Out.bReplicationDecided);
    ExtractBoolField(Object, "replication_authorized", Out.bReplicationAuthorized);
    ExtractBoolField(Object, "replication_executed", Out.bReplicationExecuted);
    return true;
}

bool ParseMountObject(const std::string& Object, OUPartRegistry::MountRecord& Out)
{
    Out = OUPartRegistry::MountRecord();
    if (!ExtractStringField(Object, "mount_id", Out.MountId)
        || !ExtractStringField(Object, "part_id", Out.PartId)
        || !ExtractStringField(Object, "facility_id", Out.FacilityId))
    {
        return false;
    }
    ExtractStringField(Object, "socket_name", Out.SocketName);
    ExtractIntField(Object, "tile_x", Out.TileX);
    ExtractIntField(Object, "tile_y", Out.TileY);
    ExtractIntField(Object, "zoom", Out.Zoom);
    ExtractStringField(Object, "observation", Out.ObservationNotes);
    ExtractStringField(Object, "interpretation", Out.InterpretationNotes);
    return true;
}

std::string SerializeRecipeRun(const OUExperiment::RecipeRun& Run)
{
    std::ostringstream Stream;
    Stream << "{\"run_id\":\"" << Escape(Run.RunId) << "\""
           << ",\"recipe_id\":\"" << Escape(Run.RecipeId) << "\""
           << ",\"capability_awarded\":\"" << Escape(Run.CapabilityAwarded) << "\""
           << ",\"tile_x\":" << Run.TileX
           << ",\"tile_y\":" << Run.TileY
           << ",\"zoom\":" << Run.Zoom
           << ",\"observation\":\"" << Escape(Run.ObservationNotes) << "\""
           << ",\"interpretation\":\"" << Escape(Run.InterpretationNotes) << "\""
           << ",\"outcome\":\"" << Escape(Run.OutcomeNotes) << "\""
           << ",\"authorized\":" << (Run.bAuthorized ? "true" : "false")
           << ",\"executed\":" << (Run.bExecuted ? "true" : "false")
           << "}";
    return Stream.str();
}

bool ParseRecipeRunObject(const std::string& Object, OUExperiment::RecipeRun& Out)
{
    Out = OUExperiment::RecipeRun();
    if (!ExtractStringField(Object, "run_id", Out.RunId)
        || !ExtractStringField(Object, "recipe_id", Out.RecipeId))
    {
        return false;
    }
    ExtractStringField(Object, "capability_awarded", Out.CapabilityAwarded);
    ExtractIntField(Object, "tile_x", Out.TileX);
    ExtractIntField(Object, "tile_y", Out.TileY);
    ExtractIntField(Object, "zoom", Out.Zoom);
    ExtractStringField(Object, "observation", Out.ObservationNotes);
    ExtractStringField(Object, "interpretation", Out.InterpretationNotes);
    ExtractStringField(Object, "outcome", Out.OutcomeNotes);
    ExtractBoolField(Object, "authorized", Out.bAuthorized);
    ExtractBoolField(Object, "executed", Out.bExecuted);
    return true;
}

std::string SerializeScanLayer(const OUScanLayers::LayerRecord& Layer)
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

bool ParseScanLayerObject(const std::string& Object, OUScanLayers::LayerRecord& Out)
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

std::string ClaimLimit()
{
    return "A persisted survey catalog records authorized twin state for this session. It is not a cooked asset pack, not GIS ground truth, and not a physical experiment.";
}

std::string SerializePart(const OUPartRegistry::CommittedPart& Part)
{
    std::ostringstream Stream;
    Stream << "{\"part_id\":\"" << Escape(Part.Definition.PartId) << "\""
           << ",\"display_name\":\"" << Escape(Part.Definition.DisplayName) << "\""
           << ",\"version\":\"" << Escape(Part.Definition.Version) << "\""
           << ",\"mesh_label\":\"" << Escape(Part.Definition.MeshLabel) << "\""
           << ",\"tile_x\":" << Part.Definition.TileX
           << ",\"tile_y\":" << Part.Definition.TileY
           << ",\"zoom\":" << Part.Definition.Zoom
           << ",\"observation\":\"" << Escape(Part.Definition.ObservationNotes) << "\""
           << ",\"interpretation\":\"" << Escape(Part.Definition.InterpretationNotes) << "\""
           << ",\"commit_fingerprint\":\"" << Escape(Part.CommitFingerprint) << "\""
           << ",\"lifecycle_status\":\"" << StatusName(Part.Lifecycle.Status) << "\""
           << ",\"establish_decided\":" << (Part.Lifecycle.bEstablishDecided ? "true" : "false")
           << ",\"establish_authorized\":" << (Part.Lifecycle.bEstablishAuthorized ? "true" : "false")
           << ",\"establish_executed\":" << (Part.Lifecycle.bEstablishExecuted ? "true" : "false")
           << ",\"sockets\":[";
    for (size_t Index = 0; Index < Part.Definition.Sockets.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeSocket(Part.Definition.Sockets[Index]);
    }
    Stream << "]}";
    return Stream.str();
}

bool ParsePart(const std::string& Json, OUPartRegistry::CommittedPart& Out, std::string& OutError)
{
    if (!ParsePartObject(Json, Out))
    {
        OutError = "Failed to parse committed part JSON.";
        return false;
    }
    OutError.clear();
    return true;
}

std::string SerializeCatalog(const Catalog& Item)
{
    std::ostringstream Stream;
    Stream << "{\"format\":\"ou_session_catalog_v1\""
           << ",\"session_id\":\"" << Escape(Item.SessionId) << "\""
           << ",\"saved_at\":\"" << Escape(Item.SavedAtUtc) << "\""
           << ",\"claim_limit\":\"" << Escape(ClaimLimit()) << "\""
           << ",\"flags\":{"
           << "\"facility_establish_decided\":" << (Item.bFacilityEstablishDecided ? "true" : "false")
           << ",\"facility_establish_authorized\":" << (Item.bFacilityEstablishAuthorized ? "true" : "false")
           << ",\"facility_establish_executed\":" << (Item.bFacilityEstablishExecuted ? "true" : "false")
           << ",\"research_hypothesis_decided\":" << (Item.bResearchHypothesisDecided ? "true" : "false")
           << ",\"research_hypothesis_authorized\":" << (Item.bResearchHypothesisAuthorized ? "true" : "false")
           << ",\"research_hypothesis_executed\":" << (Item.bResearchHypothesisExecuted ? "true" : "false")
           << ",\"part_commit_decided\":" << (Item.bPartCommitDecided ? "true" : "false")
           << ",\"part_commit_authorized\":" << (Item.bPartCommitAuthorized ? "true" : "false")
           << ",\"part_commit_executed\":" << (Item.bPartCommitExecuted ? "true" : "false")
           << ",\"part_establish_decided\":" << (Item.bPartEstablishDecided ? "true" : "false")
           << ",\"part_establish_authorized\":" << (Item.bPartEstablishAuthorized ? "true" : "false")
           << ",\"part_establish_executed\":" << (Item.bPartEstablishExecuted ? "true" : "false")
           << ",\"replication_note_decided\":" << (Item.bReplicationNoteDecided ? "true" : "false")
           << ",\"replication_note_authorized\":" << (Item.bReplicationNoteAuthorized ? "true" : "false")
           << ",\"replication_note_executed\":" << (Item.bReplicationNoteExecuted ? "true" : "false")
           << ",\"part_mount_decided\":" << (Item.bPartMountDecided ? "true" : "false")
           << ",\"part_mount_authorized\":" << (Item.bPartMountAuthorized ? "true" : "false")
           << ",\"part_mount_executed\":" << (Item.bPartMountExecuted ? "true" : "false")
           << ",\"experiment_run_decided\":" << (Item.bExperimentRunDecided ? "true" : "false")
           << ",\"experiment_run_authorized\":" << (Item.bExperimentRunAuthorized ? "true" : "false")
           << ",\"experiment_run_executed\":" << (Item.bExperimentRunExecuted ? "true" : "false")
           << ",\"scan_detail_decided\":" << (Item.bScanDetailDecided ? "true" : "false")
           << ",\"scan_detail_authorized\":" << (Item.bScanDetailAuthorized ? "true" : "false")
           << ",\"scan_detail_executed\":" << (Item.bScanDetailExecuted ? "true" : "false")
           << "}"
           << ",\"facilities\":[";
    for (size_t Index = 0; Index < Item.Facilities.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeLifecycle(Item.Facilities[Index]);
    }
    Stream << "],\"hypotheses\":[";
    for (size_t Index = 0; Index < Item.Hypotheses.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeHypothesis(Item.Hypotheses[Index]);
    }
    Stream << "],\"parts\":[";
    for (size_t Index = 0; Index < Item.Parts.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializePart(Item.Parts[Index]);
    }
    Stream << "],\"mounts\":[";
    for (size_t Index = 0; Index < Item.Mounts.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeMount(Item.Mounts[Index]);
    }
    Stream << "],\"experiment_runs\":[";
    for (size_t Index = 0; Index < Item.ExperimentRuns.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeRecipeRun(Item.ExperimentRuns[Index]);
    }
    Stream << "],\"capabilities\":[";
    for (size_t Index = 0; Index < Item.Capabilities.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << "\"" << Escape(Item.Capabilities[Index]) << "\"";
    }
    Stream << "],\"scan_layers\":[";
    for (size_t Index = 0; Index < Item.ScanLayers.size(); ++Index)
    {
        if (Index > 0)
        {
            Stream << ",";
        }
        Stream << SerializeScanLayer(Item.ScanLayers[Index]);
    }
    Stream << "]}";
    return Stream.str();
}

bool ParseCatalog(const std::string& Json, Catalog& Out, std::string& OutError)
{
    Out = Catalog();
    if (Json.find("\"format\":\"ou_session_catalog_v1\"") == std::string::npos)
    {
        OutError = "Unsupported or missing catalog format.";
        return false;
    }
    if (!ExtractStringField(Json, "session_id", Out.SessionId))
    {
        OutError = "Catalog is missing session_id.";
        return false;
    }
    ExtractStringField(Json, "saved_at", Out.SavedAtUtc);

    const std::string FlagsNeedle = "\"flags\"";
    size_t FlagsIndex = Json.find(FlagsNeedle);
    if (FlagsIndex != std::string::npos)
    {
        FlagsIndex += FlagsNeedle.size();
        size_t FlagsEnd = 0;
        SkipWs(Json, FlagsIndex);
        if (!Match(Json, FlagsIndex, ':'))
        {
            OutError = "Catalog flags are malformed.";
            return false;
        }
        SkipWs(Json, FlagsIndex);
        if (!FindObjectEnd(Json, FlagsIndex, FlagsEnd))
        {
            OutError = "Catalog flags object is malformed.";
            return false;
        }
        const std::string Flags = Json.substr(FlagsIndex, FlagsEnd - FlagsIndex);
        ExtractBoolField(Flags, "facility_establish_decided", Out.bFacilityEstablishDecided);
        ExtractBoolField(Flags, "facility_establish_authorized", Out.bFacilityEstablishAuthorized);
        ExtractBoolField(Flags, "facility_establish_executed", Out.bFacilityEstablishExecuted);
        ExtractBoolField(Flags, "research_hypothesis_decided", Out.bResearchHypothesisDecided);
        ExtractBoolField(Flags, "research_hypothesis_authorized", Out.bResearchHypothesisAuthorized);
        ExtractBoolField(Flags, "research_hypothesis_executed", Out.bResearchHypothesisExecuted);
        ExtractBoolField(Flags, "part_commit_decided", Out.bPartCommitDecided);
        ExtractBoolField(Flags, "part_commit_authorized", Out.bPartCommitAuthorized);
        ExtractBoolField(Flags, "part_commit_executed", Out.bPartCommitExecuted);
        ExtractBoolField(Flags, "part_establish_decided", Out.bPartEstablishDecided);
        ExtractBoolField(Flags, "part_establish_authorized", Out.bPartEstablishAuthorized);
        ExtractBoolField(Flags, "part_establish_executed", Out.bPartEstablishExecuted);
        ExtractBoolField(Flags, "replication_note_decided", Out.bReplicationNoteDecided);
        ExtractBoolField(Flags, "replication_note_authorized", Out.bReplicationNoteAuthorized);
        ExtractBoolField(Flags, "replication_note_executed", Out.bReplicationNoteExecuted);
        ExtractBoolField(Flags, "part_mount_decided", Out.bPartMountDecided);
        ExtractBoolField(Flags, "part_mount_authorized", Out.bPartMountAuthorized);
        ExtractBoolField(Flags, "part_mount_executed", Out.bPartMountExecuted);
        ExtractBoolField(Flags, "experiment_run_decided", Out.bExperimentRunDecided);
        ExtractBoolField(Flags, "experiment_run_authorized", Out.bExperimentRunAuthorized);
        ExtractBoolField(Flags, "experiment_run_executed", Out.bExperimentRunExecuted);
        ExtractBoolField(Flags, "scan_detail_decided", Out.bScanDetailDecided);
        ExtractBoolField(Flags, "scan_detail_authorized", Out.bScanDetailAuthorized);
        ExtractBoolField(Flags, "scan_detail_executed", Out.bScanDetailExecuted);
    }

    std::vector<std::string> FacilityObjects;
    std::vector<std::string> HypothesisObjects;
    std::vector<std::string> PartObjects;
    std::vector<std::string> MountObjects;
    std::vector<std::string> ExperimentObjects;
    std::vector<std::string> ScanLayerObjects;
    if (!ParseObjectArray(Json, "facilities", FacilityObjects)
        || !ParseObjectArray(Json, "hypotheses", HypothesisObjects)
        || !ParseObjectArray(Json, "parts", PartObjects)
        || !ParseObjectArray(Json, "mounts", MountObjects)
        || !ParseObjectArray(Json, "experiment_runs", ExperimentObjects)
        || !ParseObjectArray(Json, "scan_layers", ScanLayerObjects))
    {
        OutError = "Catalog arrays are malformed.";
        return false;
    }
    for (const std::string& Object : FacilityObjects)
    {
        OULifecycle::LifecycleRecord Record;
        if (!ParseLifecycleObject(Object, Record))
        {
            OutError = "Failed to parse a facility record.";
            return false;
        }
        Out.Facilities.push_back(Record);
    }
    for (const std::string& Object : HypothesisObjects)
    {
        OUResearch::Hypothesis Item;
        if (!ParseHypothesisObject(Object, Item))
        {
            OutError = "Failed to parse a hypothesis record.";
            return false;
        }
        Out.Hypotheses.push_back(Item);
    }
    for (const std::string& Object : PartObjects)
    {
        OUPartRegistry::CommittedPart Part;
        if (!ParsePartObject(Object, Part))
        {
            OutError = "Failed to parse a part record.";
            return false;
        }
        Out.Parts.push_back(Part);
    }
    for (const std::string& Object : MountObjects)
    {
        OUPartRegistry::MountRecord Mount;
        if (!ParseMountObject(Object, Mount))
        {
            OutError = "Failed to parse a mount record.";
            return false;
        }
        Out.Mounts.push_back(Mount);
    }
    for (const std::string& Object : ExperimentObjects)
    {
        OUExperiment::RecipeRun Run;
        if (!ParseRecipeRunObject(Object, Run))
        {
            OutError = "Failed to parse an experiment run record.";
            return false;
        }
        Out.ExperimentRuns.push_back(Run);
    }
    if (!ExtractStringArrayField(Json, "capabilities", Out.Capabilities))
    {
        OutError = "Catalog capabilities array is malformed.";
        return false;
    }
    for (const std::string& Object : ScanLayerObjects)
    {
        OUScanLayers::LayerRecord Layer;
        if (!ParseScanLayerObject(Object, Layer))
        {
            OutError = "Failed to parse a scan layer record.";
            return false;
        }
        Out.ScanLayers.push_back(Layer);
    }
    OutError.clear();
    return true;
}

} // namespace OUSessionPersist
