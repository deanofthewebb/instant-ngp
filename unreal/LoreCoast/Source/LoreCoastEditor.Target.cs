using UnrealBuildTool;

public class LoreCoastEditorTarget : TargetRules
{
    public LoreCoastEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("LoreCoast");
    }
}
