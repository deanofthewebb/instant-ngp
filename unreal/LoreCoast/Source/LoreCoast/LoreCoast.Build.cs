using UnrealBuildTool;

public class LoreCoast : ModuleRules
{
    public LoreCoast(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        // Each mission's sources keep their own file-scope names (Action, Gold, Unit...), so every file is its own
        // translation unit. Until now that held only because the build tool's adaptive mode saw every file as
        // writable; this makes it the module's rule on every machine and platform.
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "GeometryCore", "GeometryFramework" });
        if (Target.Platform == UnrealTargetPlatform.Mac && Target.Configuration == UnrealTargetConfiguration.Development)
        {
            PrivateDependencyModuleNames.AddRange(new[] { "AudioMixer", "ImageCore", "MovieSceneCapture", "RenderCore", "RHI" });
        }
    }
}
