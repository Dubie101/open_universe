using UnrealBuildTool;
using System.Collections.Generic;

public class open_universeEditorTarget : TargetRules
{
    public open_universeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.AddRange(new string[] { "open_universe" });
    }
}
