#include "OUPartRegistry.h"

#include <sstream>

namespace OUPartRegistry
{
namespace
{

std::string HashLike(const std::string& Text)
{
    // Non-cryptographic stable fingerprint for audit labels (same pattern family as OULogic).
    unsigned long long Hash = 1469598103934665603ull;
    for (const unsigned char Char : Text)
    {
        Hash ^= Char;
        Hash *= 1099511628211ull;
    }
    std::ostringstream Stream;
    Stream << std::hex << Hash;
    return Stream.str();
}

} // namespace

std::string ClaimLimit()
{
    return "A committed modular part is a Prototype lifecycle record in the survey twin. It is not a cooked asset pack, not PartBuilder UI, and not engineering validation. A simulation is not a physical experiment.";
}

void Registry::BeginPart(const std::string& PartId, const std::string& DisplayName, int TileX, int TileY, int Zoom)
{
    Draft = PartDraft();
    Draft.bActive = true;
    Draft.PartId = PartId.empty() ? "part.unnamed" : PartId;
    Draft.DisplayName = DisplayName.empty() ? "Unnamed part" : DisplayName;
    Draft.TileX = TileX;
    Draft.TileY = TileY;
    Draft.Zoom = Zoom;
    Draft.ObservationNotes = "Part draft opened in the portable PartBuilder registry.";
    Draft.InterpretationNotes = "Draft readiness is not Established status.";
    Pending = CommitToken();
}

void Registry::SetMeshLabel(const std::string& MeshLabel)
{
    if (!Draft.bActive)
    {
        return;
    }
    Draft.MeshLabel = MeshLabel;
}

void Registry::AddSocket(const std::string& Name, const std::string& CompatibleTag, const std::string& Notes)
{
    if (!Draft.bActive)
    {
        return;
    }
    Socket Item;
    Item.Name = Name.empty() ? "socket" : Name;
    Item.CompatibleTag = CompatibleTag;
    Item.Notes = Notes;
    Draft.Sockets.push_back(Item);
}

void Registry::SetObservationNotes(const std::string& Notes)
{
    if (!Draft.bActive)
    {
        return;
    }
    Draft.ObservationNotes = Notes;
}

void Registry::SetInterpretationNotes(const std::string& Notes)
{
    if (!Draft.bActive)
    {
        return;
    }
    Draft.InterpretationNotes = Notes;
}

void Registry::Clear()
{
    Draft = PartDraft();
    Pending = CommitToken();
}

ValidationReport Registry::Validate() const
{
    ValidationReport Report;
    if (!Draft.bActive)
    {
        Report.Errors.push_back("No active part draft.");
        Report.Summary = "Not ready: no draft.";
        return Report;
    }
    if (Draft.PartId.empty())
    {
        Report.Errors.push_back("PartId is empty.");
    }
    if (Draft.DisplayName.empty())
    {
        Report.Errors.push_back("DisplayName is empty.");
    }
    if (Draft.MeshLabel.empty())
    {
        Report.Warnings.push_back("Mesh label is empty; commit will record a placeholder geometry label.");
    }
    if (Draft.Sockets.empty())
    {
        Report.Warnings.push_back("No sockets recorded; part is still valid as a mesh-only prototype.");
    }
    for (const CommittedPart& Existing : Committed)
    {
        if (Existing.Definition.PartId == Draft.PartId)
        {
            Report.Errors.push_back("PartId already committed in this session registry.");
            break;
        }
    }
    Report.bReady = Report.Errors.empty();
    Report.Summary = Report.bReady
        ? "Draft is ready for an authorize-gated commit as Prototype."
        : "Draft is not ready for commit.";
    return Report;
}

const PartDraft& Registry::Current() const
{
    return Draft;
}

bool Registry::HasPendingCommit() const
{
    return Pending.bValid;
}

bool Registry::RequestCommit(const std::string& Reason, CommitToken& OutToken)
{
    OutToken = CommitToken();
    const ValidationReport Report = Validate();
    if (!Report.bReady)
    {
        return false;
    }
    Pending.bValid = true;
    Pending.Nonce = NextNonce++;
    Pending.PartId = Draft.PartId;
    Pending.Reason = Reason.empty() ? "commit modular part" : Reason;
    Pending.Fingerprint = FingerprintOf(Draft);
    OutToken = Pending;
    return true;
}

bool Registry::AuthorizeAndCommit(const CommitToken& Token, CommittedPart& OutCommitted, std::string& OutLimit)
{
    OutCommitted = CommittedPart();
    if (!Pending.bValid || !Token.bValid || Token.Nonce != Pending.Nonce || Token.PartId != Pending.PartId
        || Token.Fingerprint != Pending.Fingerprint)
    {
        OutLimit = "Commit refused: token does not match the pending PartBuilder authorization.";
        return false;
    }
    const ValidationReport Report = Validate();
    if (!Report.bReady)
    {
        OutLimit = "Commit refused: draft failed validation.";
        Pending = CommitToken();
        return false;
    }

    CommittedPart Entry;
    Entry.Definition = Draft;
    Entry.CommitFingerprint = Pending.Fingerprint;
    Entry.Lifecycle = OULifecycle::MakePrototypePart(
        Draft.PartId,
        Draft.DisplayName,
        Draft.TileX,
        Draft.TileY,
        Draft.Zoom);
    Entry.Lifecycle.ObservationNotes = Draft.ObservationNotes;
    Entry.Lifecycle.InterpretationNotes = Draft.InterpretationNotes;
    Entry.Lifecycle.bEstablishDecided = true;
    Entry.Lifecycle.bEstablishAuthorized = true;
    // Part commits stay Prototype until a later Establish action. Do not auto-promote.
    Committed.push_back(Entry);
    OutCommitted = Entry;
    Pending = CommitToken();
    Draft = PartDraft();
    OutLimit = ClaimLimit();
    return true;
}

void Registry::DenyCommit()
{
    Pending = CommitToken();
}

bool Registry::HasCommittedPart(const std::string& PartId) const
{
    return FindCommitted(PartId) != nullptr;
}

const CommittedPart* Registry::FindCommitted(const std::string& PartId) const
{
    for (const CommittedPart& Entry : Committed)
    {
        if (Entry.Definition.PartId == PartId)
        {
            return &Entry;
        }
    }
    return nullptr;
}

const std::vector<CommittedPart>& Registry::AllCommitted() const
{
    return Committed;
}

std::string Registry::FingerprintOf(const PartDraft& Def) const
{
    std::ostringstream Stream;
    Stream << Def.PartId << "|" << Def.DisplayName << "|" << Def.Version << "|" << Def.MeshLabel
           << "|z" << Def.Zoom << "/x" << Def.TileX << "/y" << Def.TileY
           << "|" << Def.ObservationNotes << "|" << Def.InterpretationNotes;
    for (const Socket& Item : Def.Sockets)
    {
        Stream << "|" << Item.Name << ":" << Item.CompatibleTag << ":" << Item.Notes;
    }
    return HashLike(Stream.str());
}

} // namespace OUPartRegistry
