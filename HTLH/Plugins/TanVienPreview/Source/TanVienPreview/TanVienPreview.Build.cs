using UnrealBuildTool;
public class TanVienPreview : ModuleRules {
 public TanVienPreview(ReadOnlyTargetRules Target) : base(Target) {
  PrivateDependencyModuleNames.Add("ContextualAnimation");
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","NavigationSystem","UMG","AIModule","MotionWarping","ProceduralMeshComponent"});
  if(Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new string[]{"UnrealEd","BlueprintGraph"});
 }
}
