#pragma once

// Portable Prototype vs Established lifecycle for facilities and modular parts.
// Establishment is an authorized session claim, not proof of physical validation.
// Unreal-free so rules tests can exercise the same records without the engine.

#include <string>
#include <vector>

namespace OULifecycle
{

enum class EstablishmentStatus
{
    Unspecified,
    Prototype,
    Established
};

enum class RecordKind
{
    Facility,
    Part
};

const char* ToString(EstablishmentStatus Status);
const char* ToString(RecordKind Kind);

struct LifecycleRecord
{
    std::string Id;
    RecordKind Kind = RecordKind::Facility;
    EstablishmentStatus Status = EstablishmentStatus::Unspecified;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string DisplayName;
    // Observation: what was recorded about the artifact (placement, mesh id, etc.).
    std::string ObservationNotes;
    // Interpretation: readiness or fitness claims — must stay distinguishable.
    std::string InterpretationNotes;
    bool bEstablishDecided = false;
    bool bEstablishAuthorized = false;
    bool bEstablishExecuted = false;
};

// Builds a Prototype facility stub. Does not invent Established status.
LifecycleRecord MakePrototypeFacility(const std::string& Id, const std::string& DisplayName, int TileX, int TileY, int Zoom = 0);

// Builds a Prototype modular-part stub. Does not invent Established status.
LifecycleRecord MakePrototypePart(const std::string& Id, const std::string& DisplayName, int TileX, int TileY, int Zoom = 0);

// Authorized promotion Prototype -> Established. Returns false if not a Prototype or already Established.
bool PromoteToEstablished(LifecycleRecord& Record, std::string& OutLimit);

std::string DescribeRecord(const LifecycleRecord& Record);
std::string StatusClaimLimit();

} // namespace OULifecycle
