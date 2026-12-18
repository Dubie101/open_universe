#pragma once

// Portable modular-part registry (thin PartBuilder core).
// Begin/validate stay local; commit requires an explicit authorization token.
// Unreal-free so rules tests can exercise commits without the engine or UObject PartBuilder.

#include "OULifecycle.h"

#include <string>
#include <vector>

namespace OUPartRegistry
{

struct Socket
{
    std::string Name;
    std::string CompatibleTag;
    std::string Notes;
};

struct PartDraft
{
    std::string PartId;
    std::string DisplayName;
    std::string Version = "0.1.0";
    std::string MeshLabel;
    std::vector<Socket> Sockets;
    std::string ObservationNotes;
    std::string InterpretationNotes;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    bool bActive = false;
};

struct ValidationReport
{
    bool bReady = false;
    std::vector<std::string> Errors;
    std::vector<std::string> Warnings;
    std::string Summary;
};

struct CommitToken
{
    bool bValid = false;
    int Nonce = 0;
    std::string PartId;
    std::string Reason;
    std::string Fingerprint;
};

struct CommittedPart
{
    PartDraft Definition;
    OULifecycle::LifecycleRecord Lifecycle;
    std::string CommitFingerprint;
};

// Thin socket mount: links a committed part to an established facility socket.
struct MountRecord
{
    std::string MountId;
    std::string PartId;
    std::string FacilityId;
    std::string SocketName;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string ObservationNotes;
    std::string InterpretationNotes;
};

class Registry
{
public:
    void BeginPart(const std::string& PartId, const std::string& DisplayName, int TileX, int TileY, int Zoom = 0);
    void SetMeshLabel(const std::string& MeshLabel);
    void AddSocket(const std::string& Name, const std::string& CompatibleTag, const std::string& Notes = "");
    void SetObservationNotes(const std::string& Notes);
    void SetInterpretationNotes(const std::string& Notes);
    void Clear();

    ValidationReport Validate() const;
    const PartDraft& Current() const;
    bool HasPendingCommit() const;

    bool RequestCommit(const std::string& Reason, CommitToken& OutToken);
    bool AuthorizeAndCommit(const CommitToken& Token, CommittedPart& OutCommitted, std::string& OutLimit);
    void DenyCommit();

    // Authorized Prototype -> Established for a committed part. Does not invent physical validation.
    bool PromoteCommitted(const std::string& PartId, std::string& OutLimit);
    // Restore a previously persisted committed part into this registry (idempotent by PartId).
    bool RestoreCommitted(const CommittedPart& Part, std::string& OutLimit);
    // Record a socket mount against an established facility id. Part must be Established.
    bool MountOnFacility(
        const std::string& PartId,
        const std::string& FacilityId,
        const std::string& SocketName,
        int TileX,
        int TileY,
        int Zoom,
        MountRecord& OutMount,
        std::string& OutLimit);

    bool HasCommittedPart(const std::string& PartId) const;
    const CommittedPart* FindCommitted(const std::string& PartId) const;
    const std::vector<CommittedPart>& AllCommitted() const;
    const std::vector<MountRecord>& AllMounts() const;
    void ReplaceMounts(const std::vector<MountRecord>& InMounts);

private:
    PartDraft Draft;
    CommitToken Pending;
    std::vector<CommittedPart> Committed;
    std::vector<MountRecord> Mounts;
    int NextNonce = 1;

    std::string FingerprintOf(const PartDraft& Def) const;
    CommittedPart* FindMutableCommitted(const std::string& PartId);
};

std::string ClaimLimit();
std::string MountClaimLimit();

} // namespace OUPartRegistry
