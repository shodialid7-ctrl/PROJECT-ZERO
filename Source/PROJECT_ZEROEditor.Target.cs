using UnrealBuildTool;
public class PROJECT_ZEROEditorTarget : TargetRules
{
    public PROJECT_ZEROEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("PROJECT_ZERO");
    }
}
