using UnrealBuildTool;

public class LoreCoast : ModuleRules
{
    public LoreCoast(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "GeometryCore", "GeometryFramework" });
        if (Target.Platform == UnrealTargetPlatform.Mac && Target.Configuration == UnrealTargetConfiguration.Development)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "AudioMixer", "ImageCore", "MovieSceneCapture", "RenderCore", "RHI" });
        }
    }
}
