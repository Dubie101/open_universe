#include "OUInteract.h"

#include <sstream>

namespace OUInteract
{

namespace
{

std::string DescribeFocus(const FocusTile& Focus)
{
    if (!Focus.bValid)
    {
        return "Focus: outside the surveyed grid — walk back onto a tile.";
    }

    std::ostringstream Stream;
    Stream << "Focus: tile x" << Focus.X << "/y" << Focus.Y;
    if (Focus.bHarness)
    {
        Stream << " — labeled calibration spike (harness artifact, not a discovery)";
    }
    else if (Focus.bChemicalHazard)
    {
        Stream << " — contaminant-candidate zone (sim readiness drain, not chemistry)";
    }
    else if (Focus.bAnomaly)
    {
        Stream << " — unresolved anomaly candidate on record";
    }
    else if (Focus.bMeasured)
    {
        Stream << " — measured samples on record";
    }
    else if (Focus.bObserved)
    {
        Stream << " — observed, samples incomplete";
    }
    else
    {
        Stream << " — unobserved; keep walking to record samples";
    }
    return Stream.str();
}

void AppendAffordance(std::vector<Affordance>& Out, const char* Key, const char* Label, bool bPrimary)
{
    Affordance Item;
    Item.Key = Key;
    Item.Label = Label;
    Item.bPrimary = bPrimary;
    Out.push_back(Item);
}

std::string JoinHints(const std::vector<Affordance>& Affordances)
{
    std::ostringstream Stream;
    bool bFirst = true;
    for (const Affordance& Item : Affordances)
    {
        if (!bFirst)
        {
            Stream << "   ";
        }
        bFirst = false;
        Stream << Item.Key << " " << Item.Label;
    }
    return Stream.str();
}

} // namespace

const char* ToString(Mode Value)
{
    switch (Value)
    {
    case Mode::Explore:
        return "Explore";
    case Mode::Proposal:
        return "Proposal";
    case Mode::Dismissed:
        return "Dismissed";
    }
    return "Explore";
}

PromptFrame BuildPrompt(
    const SessionHints& Hints,
    const FocusTile& Focus,
    const FeedbackEvent* RecentFeedback)
{
    PromptFrame Frame;
    Frame.Focus = DescribeFocus(Focus);

    if (RecentFeedback != nullptr && !RecentFeedback->Text.empty())
    {
        Frame.bHasFeedback = true;
        Frame.Feedback = *RecentFeedback;
    }

    if (!Hints.bAssistantPresent)
    {
        Frame.CurrentMode = Mode::Dismissed;
        Frame.Banner = "IONA DISMISSED";
        Frame.Primary = "Iona is dismissed. The record continues. Press V to recall her before new proposals.";
        AppendAffordance(Frame.Affordances, "V", "recall Iona", true);
        AppendAffordance(Frame.Affordances, "J", "journal", false);
        AppendAffordance(Frame.Affordances, "T", "audit", false);
        if (Hints.bCatalogDirty)
        {
            AppendAffordance(Frame.Affordances, "P", "save catalog", false);
        }
        Frame.Hints = JoinHints(Frame.Affordances);
        return Frame;
    }

    if (Hints.bHasPendingProposal)
    {
        Frame.CurrentMode = Mode::Proposal;
        Frame.Banner = "PROPOSAL";
        Frame.bShowAuthorizeKeys = true;
        const std::string Kind = Hints.PendingKind.empty() ? "Proposal" : Hints.PendingKind;
        const std::string Summary = Hints.PendingSummary.empty()
            ? "A consequential action is waiting."
            : Hints.PendingSummary;
        Frame.Primary = Kind + ": " + Summary;
        AppendAffordance(Frame.Affordances, "E", "authorize", true);
        AppendAffordance(Frame.Affordances, "X", "deny", true);
        AppendAffordance(Frame.Affordances, "F", "ask Iona", false);
        AppendAffordance(Frame.Affordances, "C", "challenge", false);
        Frame.Hints = JoinHints(Frame.Affordances);
        return Frame;
    }

    Frame.CurrentMode = Mode::Explore;
    Frame.Banner = "INTERACT";

    if (Hints.bHasOpenToken)
    {
        Frame.Primary = "Authorization is open and awaiting execution feedback. Hold position.";
    }
    else if (Hints.bPilotingCraft)
    {
        Frame.Primary = "Piloting the survey craft. Climb into transit / survey-orbit bands for an aerial pass, then descend near the surface and press L to disembark. Bands are labels, not orbital mechanics.";
    }
    else if (Hints.bNearSurveyCraft)
    {
        Frame.Primary = "Survey craft is nearby. Press L to board for a thin aerial / transit pass over the field.";
    }
    else if (!Focus.bValid)
    {
        Frame.Primary = "Return to the surveyed grid to keep recording samples.";
    }
    else if (!Focus.bObserved)
    {
        Frame.Primary = "Walk this tile to record an observation. Samples stay separate from interpretations.";
    }
    else if (Hints.MeasuredTiles < Hints.TargetMeasuredTiles)
    {
        Frame.Primary = "Keep surveying. Measured "
            + std::to_string(Hints.MeasuredTiles) + "/"
            + std::to_string(Hints.TargetMeasuredTiles)
            + ". Iona will propose consequential steps when the record warrants them.";
    }
    else if (Hints.bCanRequestReport)
    {
        Frame.Primary = "Survey goals look ready. Press R to ask Iona for a field-report proposal.";
    }
    else
    {
        Frame.Primary = "No proposal waiting. Ask Iona, open PartBuilder (B), dispatch a builder (H), board the craft (L), or keep walking the grid.";
    }

    AppendAffordance(Frame.Affordances, "F", "ask Iona", true);
    if (Hints.bCanRequestReport)
    {
        AppendAffordance(Frame.Affordances, "R", "request report", true);
    }
    if (Hints.bVitalsImpaired)
    {
        AppendAffordance(Frame.Affordances, "Y", "field kit", true);
    }
    if (Hints.bPilotingCraft)
    {
        AppendAffordance(Frame.Affordances, "L", "disembark craft", true);
    }
    else if (Hints.bNearSurveyCraft)
    {
        AppendAffordance(Frame.Affordances, "L", "board craft", true);
    }
    else
    {
        AppendAffordance(Frame.Affordances, "L", "survey craft", false);
    }
    AppendAffordance(Frame.Affordances, "B", "PartBuilder", true);
    AppendAffordance(Frame.Affordances, "H", "dispatch builder", true);
    AppendAffordance(Frame.Affordances, "K", "builder status", false);
    AppendAffordance(Frame.Affordances, "J", "journal", Hints.bJournalHasRecords);
    AppendAffordance(Frame.Affordances, "C", "challenge", false);
    AppendAffordance(Frame.Affordances, "T", "audit", false);
    AppendAffordance(Frame.Affordances, "V", "dismiss Iona", false);
    if (Hints.bCatalogDirty || Hints.MeasuredTiles > 0)
    {
        AppendAffordance(Frame.Affordances, "P", "save catalog", false);
    }
    Frame.Hints = JoinHints(Frame.Affordances);
    return Frame;
}

std::string FormatPromptText(const PromptFrame& Frame)
{
    std::ostringstream Stream;
    Stream << "INTERACTION PROMPT\n";
    Stream << "Mode: " << ToString(Frame.CurrentMode) << "\n";
    Stream << Frame.Banner << "\n";
    Stream << Frame.Primary << "\n";
    Stream << Frame.Focus << "\n";
    if (!Frame.Hints.empty())
    {
        Stream << "Keys: " << Frame.Hints << "\n";
    }
    if (Frame.bHasFeedback)
    {
        Stream << "Feedback (" << Frame.Feedback.Kind << "): " << Frame.Feedback.Text << "\n";
    }
    Stream << ClaimLimit() << "\n";
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Interaction prompts guide player input. They are not a score, not discoveries, and not physical validation.";
}

} // namespace OUInteract
