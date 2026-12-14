using UnrealBuildTool;
public class HalicUE : ModuleRules {
 public HalicUE(ReadOnlyTargetRules target) : base(target) {
  RuntimeDependencies.Add("$(ProjectDir)/Content/Halic/Walk.bin", StagedFileType.NonUFS);
  RuntimeDependencies.Add("$(ProjectDir)/Content/Halic/ShopSounds.bin", StagedFileType.NonUFS);
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","LevelSequence","MovieScene"});
  PrivateDependencyModuleNames.AddRange(new string[]{"ProceduralMeshComponent","SlateCore","RenderCore","RHI","Steamworks","Sockets","ApplicationCore"});
 }
}
