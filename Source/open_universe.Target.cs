using UnrealBuildTool;
using System.Collections.Generic;

public class open_universeTarget : TargetRules
{
    public open_universeTarget(TargetInfo Target) : base(Target)
    {
        // Game target used by tools/cook_game.sh (RunUAT BuildCookRun -build).
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.AddRange(new string[] { "open_universe" });
    }
}
