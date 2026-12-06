using UnrealBuildTool;

public class LoreCoastTarget : TargetRules
{
    public LoreCoastTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("LoreCoast");
    }
}
