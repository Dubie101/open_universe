#pragma once

// Portable interaction prompts and feedback for the field-survey core loop.
// Builds context-sensitive affordances (authorize/deny, ask, journal, save) from
// session hints and the tile underfoot. Unreal-free so the same text is tested
// without the engine. This is player UX guidance, not a score and not authority.

#include <string>
#include <vector>

namespace OUInteract
{

enum class Mode
{
    Explore,
    Proposal,
    Dismissed
};

const char* ToString(Mode Value);

struct Affordance
{
    std::string Key;
    std::string Label;
    bool bPrimary = false;
};

struct FocusTile
{
    bool bValid = false;
    int X = 0;
    int Y = 0;
    bool bObserved = false;
    bool bMeasured = false;
    bool bAnomaly = false;
    bool bHarness = false;
    // Contaminant-candidate zone (simulation readiness, not chemistry).
    bool bChemicalHazard = false;
};

struct FeedbackEvent
{
    std::string Kind;
    std::string Text;
    bool bPositive = true;
};

struct SessionHints
{
    bool bAssistantPresent = true;
    bool bHasPendingProposal = false;
    std::string PendingKind;
    std::string PendingSummary;
    bool bHasOpenToken = false;
    int MeasuredTiles = 0;
    int TargetMeasuredTiles = 6;
    bool bCanRequestReport = false;
    bool bJournalHasRecords = false;
    bool bCatalogDirty = false;
    // Field vitals below full readiness — suggest Y field kit (simulation, not medical).
    bool bVitalsImpaired = false;
    // Survey-craft boarding / piloting affordances (thin flight slice, not a space sim).
    bool bNearSurveyCraft = false;
    bool bPilotingCraft = false;
};

struct PromptFrame
{
    Mode CurrentMode = Mode::Explore;
    std::string Banner;
    std::string Primary;
    std::string Focus;
    std::string Hints;
    std::vector<Affordance> Affordances;
    bool bShowAuthorizeKeys = false;
    bool bHasFeedback = false;
    FeedbackEvent Feedback;
};

// Build a single HUD/console interaction frame from session state + underfoot tile.
PromptFrame BuildPrompt(
    const SessionHints& Hints,
    const FocusTile& Focus,
    const FeedbackEvent* RecentFeedback = nullptr);

// Compact multi-line text for console / portable tests.
std::string FormatPromptText(const PromptFrame& Frame);

std::string ClaimLimit();

} // namespace OUInteract
