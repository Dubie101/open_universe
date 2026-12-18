#include "OUExperiment.h"

#include <sstream>

namespace OUExperiment
{

const char* ToString(RecipeAvailability Status)
{
    switch (Status)
    {
    case RecipeAvailability::Locked:
        return "Locked";
    case RecipeAvailability::Available:
        return "Available";
    case RecipeAvailability::Completed:
        return "Completed";
    }
    return "Locked";
}

std::vector<RecipeDefinition> DefaultRecipes()
{
    std::vector<RecipeDefinition> Recipes;

    RecipeDefinition InstrumentCheck;
    InstrumentCheck.Id = "recipe.field_instrument_check";
    InstrumentCheck.Title = "Field instrument baseline check";
    InstrumentCheck.Purpose =
        "Confirm the mounted instrument mount can support a labeled baseline observation protocol at the staging pad.";
    InstrumentCheck.ObservationProtocol =
        "Record mount presence, facility establishment label, and linked hypothesis fingerprint before any outcome claim.";
    InstrumentCheck.Requires.bNeedsEstablishedFacility = true;
    InstrumentCheck.Requires.bNeedsMountedPart = true;
    InstrumentCheck.Requires.bNeedsFiledHypothesis = true;
    InstrumentCheck.Requires.bNeedsReplicationNote = false;
    InstrumentCheck.UnlocksCapabilityId = "method.instrument_baseline";
    InstrumentCheck.CapabilityLabel = "Instrument baseline method";
    Recipes.push_back(InstrumentCheck);

    RecipeDefinition SiteConsistency;
    SiteConsistency.Id = "recipe.site_consistency_pass";
    SiteConsistency.Title = "Site consistency pass";
    SiteConsistency.Purpose =
        "Cross-check the filed hypothesis against a second inspectable pass after the instrument baseline capability is on record.";
    SiteConsistency.ObservationProtocol =
        "Re-state observation fingerprints, note replication status, and keep outcome text separate from measurements.";
    SiteConsistency.Requires.bNeedsEstablishedFacility = true;
    SiteConsistency.Requires.bNeedsMountedPart = true;
    SiteConsistency.Requires.bNeedsFiledHypothesis = true;
    SiteConsistency.Requires.bNeedsReplicationNote = true;
    SiteConsistency.Requires.RequiredCapabilityId = "method.instrument_baseline";
    SiteConsistency.UnlocksCapabilityId = "method.site_consistency";
    SiteConsistency.CapabilityLabel = "Site consistency method";
    Recipes.push_back(SiteConsistency);

    return Recipes;
}

bool HasCapability(const std::vector<std::string>& Capabilities, const std::string& CapabilityId)
{
    if (CapabilityId.empty())
    {
        return true;
    }
    for (const std::string& Item : Capabilities)
    {
        if (Item == CapabilityId)
        {
            return true;
        }
    }
    return false;
}

bool HasCompletedRecipe(const std::vector<RecipeRun>& Runs, const std::string& RecipeId)
{
    for (const RecipeRun& Run : Runs)
    {
        if (Run.RecipeId == RecipeId && Run.bAuthorized && Run.bExecuted)
        {
            return true;
        }
    }
    return false;
}

RecipeAvailability EvaluateRecipe(
    const RecipeDefinition& Recipe,
    const SurveyContext& Context,
    const std::vector<RecipeRun>& Runs)
{
    if (HasCompletedRecipe(Runs, Recipe.Id))
    {
        return RecipeAvailability::Completed;
    }
    if (Recipe.Requires.bNeedsEstablishedFacility && !Context.bHasEstablishedFacility)
    {
        return RecipeAvailability::Locked;
    }
    if (Recipe.Requires.bNeedsMountedPart && !Context.bHasMountedPart)
    {
        return RecipeAvailability::Locked;
    }
    if (Recipe.Requires.bNeedsFiledHypothesis && !Context.bHasFiledHypothesis)
    {
        return RecipeAvailability::Locked;
    }
    if (Recipe.Requires.bNeedsReplicationNote && !Context.bHasReplicationNote)
    {
        return RecipeAvailability::Locked;
    }
    if (!Recipe.Requires.RequiredCapabilityId.empty()
        && !HasCapability(Context.Capabilities, Recipe.Requires.RequiredCapabilityId))
    {
        return RecipeAvailability::Locked;
    }
    return RecipeAvailability::Available;
}

bool AuthorizeAndRecordRun(
    const RecipeDefinition& Recipe,
    const SurveyContext& Context,
    int TileX,
    int TileY,
    int Zoom,
    std::vector<RecipeRun>& InOutRuns,
    std::vector<std::string>& InOutCapabilities,
    RecipeRun& OutRun,
    std::string& OutLimit)
{
    SurveyContext Effective = Context;
    Effective.Capabilities = InOutCapabilities;
    if (EvaluateRecipe(Recipe, Effective, InOutRuns) != RecipeAvailability::Available)
    {
        OutLimit = "Recipe prerequisites are not met, or this recipe was already completed. " + ClaimLimit();
        return false;
    }

    RecipeRun Run;
    Run.RunId = "run." + Recipe.Id;
    Run.RecipeId = Recipe.Id;
    Run.CapabilityAwarded = Recipe.UnlocksCapabilityId;
    Run.TileX = TileX;
    Run.TileY = TileY;
    Run.Zoom = Zoom;
    Run.ObservationNotes =
        "Observation protocol: " + Recipe.ObservationProtocol
        + " Facility established=" + (Context.bHasEstablishedFacility ? "yes" : "no")
        + " part mounted=" + (Context.bHasMountedPart ? "yes" : "no")
        + " hypothesis filed=" + (Context.bHasFiledHypothesis ? "yes" : "no")
        + " replication noted=" + (Context.bHasReplicationNote ? "yes" : "no") + ".";
    Run.InterpretationNotes =
        "Interpretation: " + Recipe.Purpose
        + " Outcome remains a session method record, not a discovery and not lab replication.";
    Run.OutcomeNotes =
        "Authorized recipe run recorded. Capability awarded (method label only): "
        + (Recipe.UnlocksCapabilityId.empty() ? "none" : Recipe.UnlocksCapabilityId) + ".";
    Run.bAuthorized = true;
    Run.bExecuted = true;

    if (!Recipe.UnlocksCapabilityId.empty() && !HasCapability(InOutCapabilities, Recipe.UnlocksCapabilityId))
    {
        InOutCapabilities.push_back(Recipe.UnlocksCapabilityId);
    }
    InOutRuns.push_back(Run);
    OutRun = Run;
    OutLimit = ClaimLimit();
    return true;
}

const RecipeDefinition* FindRecipe(const std::vector<RecipeDefinition>& Recipes, const std::string& RecipeId)
{
    for (const RecipeDefinition& Recipe : Recipes)
    {
        if (Recipe.Id == RecipeId)
        {
            return &Recipe;
        }
    }
    return nullptr;
}

std::string DescribeRecipe(const RecipeDefinition& Recipe, RecipeAvailability Status)
{
    std::ostringstream Stream;
    Stream << "Recipe '" << Recipe.Id << "' (" << Recipe.Title << ") status " << ToString(Status)
           << ". Purpose: " << Recipe.Purpose
           << " Protocol: " << Recipe.ObservationProtocol
           << " Unlocks method capability: "
           << (Recipe.UnlocksCapabilityId.empty() ? "none" : Recipe.UnlocksCapabilityId)
           << " (" << (Recipe.CapabilityLabel.empty() ? "unlabeled" : Recipe.CapabilityLabel) << ").";
    return Stream.str();
}

std::string DescribeRun(const RecipeRun& Run)
{
    std::ostringstream Stream;
    Stream << "Run '" << Run.RunId << "' recipe=" << Run.RecipeId
           << " at z" << Run.Zoom << "/x" << Run.TileX << "/y" << Run.TileY
           << " capability=" << (Run.CapabilityAwarded.empty() ? "none" : Run.CapabilityAwarded)
           << " authorized=" << (Run.bAuthorized ? "yes" : "no")
           << " executed=" << (Run.bExecuted ? "yes" : "no") << "."
           << " Observation: " << Run.ObservationNotes
           << " Interpretation: " << Run.InterpretationNotes;
    return Stream.str();
}

std::string DescribeCapabilities(const std::vector<std::string>& Capabilities)
{
    if (Capabilities.empty())
    {
        return "No method capabilities on record.";
    }
    std::ostringstream Stream;
    Stream << "Method capabilities:";
    for (size_t Index = 0; Index < Capabilities.size(); ++Index)
    {
        Stream << (Index == 0 ? " " : ", ") << Capabilities[Index];
    }
    Stream << ". These are inspectable research-method labels, not tech-tree unlocks.";
    return Stream.str();
}

std::string ClaimLimit()
{
    return "An experiment recipe run is an authorized survey-method record. It is not a tech unlock, not a discovery, and not an independently replicated physical experiment. A simulation is not a physical experiment.";
}

} // namespace OUExperiment
