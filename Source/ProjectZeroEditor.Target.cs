using UnrealBuildTool;
public class ProjectZeroEditorTarget : TargetRules {
 public ProjectZeroEditorTarget(TargetInfo target) : base(target) {
  Type = TargetType.Editor;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("ProjectZero");
 }
}
