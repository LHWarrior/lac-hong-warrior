using UnrealBuildTool;
public class TanVienPreviewEditor : ModuleRules {
 public TanVienPreviewEditor(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new string[]{
   "Core","CoreUObject","Engine","InputCore","Slate","SlateCore","UnrealEd","PropertyEditor",
   "AssetRegistry","AssetTools","WorkspaceMenuStructure","TanVienPreview"});
 }
}
