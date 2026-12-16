using UnrealBuildTool;
public class PROJECT_ZEROTarget : TargetRules
{
    public PROJECT_ZEROTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("PROJECT_ZERO");
    }
}
