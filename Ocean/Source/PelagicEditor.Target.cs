using UnrealBuildTool;

public class PelagicEditorTarget : TargetRules
{
    public PelagicEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("Pelagic");
    }
}
