using UnrealBuildTool;
public class ProjectZeroTarget : TargetRules {
 public ProjectZeroTarget(TargetInfo target) : base(target) {
  Type = TargetType.Game;
  DefaultBuildSettings = BuildSettingsVersion.V5;
  ExtraModuleNames.Add("ProjectZero");
 }
}
