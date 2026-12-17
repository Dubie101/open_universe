#include "OUResearch.h"

#include <sstream>

namespace OUResearch
{

const char* ToString(HypothesisStatus Status)
{
    switch (Status)
    {
    case HypothesisStatus::Open:
        return "Open";
    case HypothesisStatus::Challenged:
        return "Challenged";
    case HypothesisStatus::ReplicationNoted:
        return "ReplicationNoted";
    case HypothesisStatus::Withdrawn:
        return "Withdrawn";
    }
    return "Open";
}

Hypothesis MakeOpenHypothesis(
    const std::string& Id,
    const std::string& Statement,
    const std::string& ObservationFingerprint,
    int TileX,
    int TileY,
    int Zoom)
{
    Hypothesis Item;
    Item.Id = Id.empty() ? "hypothesis.unnamed" : Id;
    Item.Statement = Statement.empty()
        ? "No hypothesis statement was provided."
        : Statement;
    Item.ObservationFingerprint = ObservationFingerprint;
    Item.TileX = TileX;
    Item.TileY = TileY;
    Item.Zoom = Zoom;
    Item.Status = HypothesisStatus::Open;
    return Item;
}

bool ChallengeHypothesis(Hypothesis& Item, const std::string& Reason, std::string& OutLimit)
{
    if (Item.Status == HypothesisStatus::Withdrawn)
    {
        OutLimit = "A withdrawn hypothesis cannot be challenged further. The withdrawal and prior notes stay on record.";
        return false;
    }
    const std::string Clean = Reason.empty() ? "No reason given." : Reason;
    Item.Challenges.push_back(Clean);
    if (Item.Status == HypothesisStatus::Open || Item.Status == HypothesisStatus::ReplicationNoted)
    {
        Item.Status = HypothesisStatus::Challenged;
    }
    OutLimit = ClaimLimit();
    return true;
}

bool AddReplicationNote(Hypothesis& Item, const std::string& Note, std::string& OutLimit)
{
    if (Item.Status == HypothesisStatus::Withdrawn)
    {
        OutLimit = "A withdrawn hypothesis does not accept replication notes.";
        return false;
    }
    if (!Item.bFiledAuthorized || !Item.bFiledExecuted)
    {
        OutLimit = "Replication notes require a filed, authorized hypothesis on record.";
        return false;
    }
    const std::string Clean = Note.empty() ? "Replication attempt noted without detail." : Note;
    Item.ReplicationNotes.push_back(Clean);
    if (Item.Status != HypothesisStatus::Challenged)
    {
        Item.Status = HypothesisStatus::ReplicationNoted;
    }
    Item.bReplicationExecuted = true;
    OutLimit = ClaimLimit();
    return true;
}

bool WithdrawHypothesis(Hypothesis& Item, const std::string& Reason, std::string& OutLimit)
{
    if (Item.Status == HypothesisStatus::Withdrawn)
    {
        OutLimit = "Hypothesis is already withdrawn.";
        return false;
    }
    Item.Status = HypothesisStatus::Withdrawn;
    Item.Challenges.push_back(Reason.empty() ? "Withdrawn without further reason." : Reason);
    OutLimit = ClaimLimit();
    return true;
}

std::string DescribeHypothesis(const Hypothesis& Item)
{
    std::ostringstream Stream;
    Stream << "Hypothesis '" << Item.Id << "' status " << ToString(Item.Status)
           << " at z" << Item.Zoom << "/x" << Item.TileX << "/y" << Item.TileY
           << ". Statement: " << Item.Statement
           << " Observation fingerprint: "
           << (Item.ObservationFingerprint.empty() ? "none" : Item.ObservationFingerprint)
           << ". Challenges: " << Item.Challenges.size()
           << ". Replication notes: " << Item.ReplicationNotes.size() << ".";
    return Stream.str();
}

std::string ClaimLimit()
{
    return "A filed hypothesis is an authorized research claim in the survey session. It is not a discovery, not a tech unlock, and not an independently replicated result. A simulation is not a physical experiment.";
}

} // namespace OUResearch
