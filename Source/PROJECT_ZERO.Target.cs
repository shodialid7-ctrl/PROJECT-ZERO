using UnrealBuildTool;
public class PROJECT_ZEROTarget : TargetRules
{
    public PROJECT_ZEROTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("PROJECT_ZERO");
    }
}
