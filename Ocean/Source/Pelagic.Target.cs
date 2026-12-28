using UnrealBuildTool;

public class PelagicTarget : TargetRules
{
    public PelagicTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Pelagic");
    }
}
