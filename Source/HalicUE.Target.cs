using UnrealBuildTool;
public class HalicUETarget : TargetRules
{
 public HalicUETarget(TargetInfo target) : base(target) {
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("HalicUE");
 }
}
