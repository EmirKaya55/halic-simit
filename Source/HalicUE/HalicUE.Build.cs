using UnrealBuildTool;
public class HalicUE : ModuleRules {
 public HalicUE(ReadOnlyTargetRules target) : base(target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","LevelSequence","MovieScene"});
  PrivateDependencyModuleNames.AddRange(new string[]{"ProceduralMeshComponent","SlateCore","RenderCore","RHI"});
 }
}
