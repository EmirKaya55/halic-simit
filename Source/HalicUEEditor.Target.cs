using UnrealBuildTool;
public class HalicUEEditorTarget : TargetRules
{
 public HalicUEEditorTarget(TargetInfo target) : base(target) {
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("HalicUE");
 }
}

