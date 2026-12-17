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

    bool HasCommittedPart(const std::string& PartId) const;
    const CommittedPart* FindCommitted(const std::string& PartId) const;
    const std::vector<CommittedPart>& AllCommitted() const;

private:
    PartDraft Draft;
    CommitToken Pending;
    std::vector<CommittedPart> Committed;
    int NextNonce = 1;

    std::string FingerprintOf(const PartDraft& Def) const;
};

std::string ClaimLimit();

} // namespace OUPartRegistry
