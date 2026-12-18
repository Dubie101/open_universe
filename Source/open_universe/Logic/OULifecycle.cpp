#include "OULifecycle.h"

#include <sstream>

namespace OULifecycle
{

const char* ToString(EstablishmentStatus Status)
{
    switch (Status)
    {
    case EstablishmentStatus::Unspecified:
        return "Unspecified";
    case EstablishmentStatus::Prototype:
        return "Prototype";
    case EstablishmentStatus::Established:
        return "Established";
    }
    return "Unspecified";
}

const char* ToString(RecordKind Kind)
{
    switch (Kind)
    {
    case RecordKind::Facility:
        return "Facility";
    case RecordKind::Part:
        return "Part";
    }
    return "Facility";
}

LifecycleRecord MakePrototypeFacility(const std::string& Id, const std::string& DisplayName, int TileX, int TileY, int Zoom)
{
    LifecycleRecord Record;
    Record.Id = Id.empty() ? "facility.unnamed" : Id;
    Record.Kind = RecordKind::Facility;
    Record.Status = EstablishmentStatus::Prototype;
    Record.TileX = TileX;
    Record.TileY = TileY;
    Record.Zoom = Zoom;
    Record.DisplayName = DisplayName.empty() ? "Unnamed facility" : DisplayName;
    Record.ObservationNotes = "Prototype facility record created for survey lifecycle tracking. No PartBuilder mesh commit is implied.";
    Record.InterpretationNotes = "Prototype means not yet human-authorized as Established. This is not a judgment of physical fitness.";
    return Record;
}

LifecycleRecord MakePrototypePart(const std::string& Id, const std::string& DisplayName, int TileX, int TileY, int Zoom)
{
    LifecycleRecord Record;
    Record.Id = Id.empty() ? "part.unnamed" : Id;
    Record.Kind = RecordKind::Part;
    Record.Status = EstablishmentStatus::Prototype;
    Record.TileX = TileX;
    Record.TileY = TileY;
    Record.Zoom = Zoom;
    Record.DisplayName = DisplayName.empty() ? "Unnamed part" : DisplayName;
    Record.ObservationNotes = "Prototype modular part record created by an authorize-gated PartBuilder commit.";
    Record.InterpretationNotes = "Prototype means not yet human-authorized as Established. Commit is not engineering validation.";
    return Record;
}

bool PromoteToEstablished(LifecycleRecord& Record, std::string& OutLimit)
{
    if (Record.Status == EstablishmentStatus::Established)
    {
        OutLimit = "Record is already Established. Promotion is a no-op; prior authorization stays on record.";
        return false;
    }
    if (Record.Status != EstablishmentStatus::Prototype)
    {
        OutLimit = "Only a Prototype record can be promoted to Established. Unspecified records are not auto-promoted.";
        return false;
    }
    Record.Status = EstablishmentStatus::Established;
    Record.InterpretationNotes = "Established by authorized survey action. This records human authorization in-session. It is not a physical experiment and not independent engineering validation.";
    OutLimit = StatusClaimLimit();
    return true;
}

std::string DescribeRecord(const LifecycleRecord& Record)
{
    std::ostringstream Stream;
    Stream << ToString(Record.Kind) << " '" << Record.DisplayName << "' (" << Record.Id << ") status "
           << ToString(Record.Status) << " at z" << Record.Zoom << "/x" << Record.TileX << "/y" << Record.TileY
           << ". Observation: " << (Record.ObservationNotes.empty() ? "none" : Record.ObservationNotes)
           << " Interpretation: " << (Record.InterpretationNotes.empty() ? "none" : Record.InterpretationNotes);
    return Stream.str();
}

std::string StatusClaimLimit()
{
    return "Established is an authorized lifecycle label in the survey twin. It does not establish real-world validation. A simulation is not a physical experiment.";
}

} // namespace OULifecycle
