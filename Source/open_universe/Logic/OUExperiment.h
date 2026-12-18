#pragma once

// Portable experiment recipes for the survey loop.
// Recipes are inspectable method steps (observation protocol + interpretation of outcome),
// not tech-tree unlocks and not claims of independent physical replication.
// Unreal-free so rules tests exercise the same records without the engine.

#include <string>
#include <vector>

namespace OUExperiment
{

enum class RecipeAvailability
{
    Locked,
    Available,
    Completed
};

const char* ToString(RecipeAvailability Status);

struct RecipePrerequisite
{
    bool bNeedsEstablishedFacility = true;
    bool bNeedsMountedPart = true;
    bool bNeedsFiledHypothesis = true;
    bool bNeedsReplicationNote = false;
    // Empty means no prior method capability is required.
    std::string RequiredCapabilityId;
};

struct RecipeDefinition
{
    std::string Id;
    std::string Title;
    std::string Purpose;
    std::string ObservationProtocol;
    RecipePrerequisite Requires;
    std::string UnlocksCapabilityId;
    std::string CapabilityLabel;
};

struct RecipeRun
{
    std::string RunId;
    std::string RecipeId;
    std::string CapabilityAwarded;
    int TileX = 0;
    int TileY = 0;
    int Zoom = 0;
    std::string ObservationNotes;
    std::string InterpretationNotes;
    std::string OutcomeNotes;
    bool bAuthorized = false;
    bool bExecuted = false;
};

struct SurveyContext
{
    bool bHasEstablishedFacility = false;
    bool bHasMountedPart = false;
    bool bHasFiledHypothesis = false;
    bool bHasReplicationNote = false;
    std::vector<std::string> Capabilities;
};

// Built-in field recipes for the survey campaign. Not a tech tree.
std::vector<RecipeDefinition> DefaultRecipes();

RecipeAvailability EvaluateRecipe(const RecipeDefinition& Recipe, const SurveyContext& Context, const std::vector<RecipeRun>& Runs);
bool HasCapability(const std::vector<std::string>& Capabilities, const std::string& CapabilityId);
bool HasCompletedRecipe(const std::vector<RecipeRun>& Runs, const std::string& RecipeId);

// Record an authorized recipe run and award its method capability when execution succeeds.
bool AuthorizeAndRecordRun(
    const RecipeDefinition& Recipe,
    const SurveyContext& Context,
    int TileX,
    int TileY,
    int Zoom,
    std::vector<RecipeRun>& InOutRuns,
    std::vector<std::string>& InOutCapabilities,
    RecipeRun& OutRun,
    std::string& OutLimit);

const RecipeDefinition* FindRecipe(const std::vector<RecipeDefinition>& Recipes, const std::string& RecipeId);
std::string DescribeRecipe(const RecipeDefinition& Recipe, RecipeAvailability Status);
std::string DescribeRun(const RecipeRun& Run);
std::string DescribeCapabilities(const std::vector<std::string>& Capabilities);
std::string ClaimLimit();

} // namespace OUExperiment
