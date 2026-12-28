using UnrealBuildTool;

public class Pelagic : ModuleRules
{
    public Pelagic(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent", "SlateCore", "RHI", "RenderCore"
        });
    }
}
