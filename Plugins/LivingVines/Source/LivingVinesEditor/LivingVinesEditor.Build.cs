using UnrealBuildTool;
public class LivingVinesEditor : ModuleRules {
 public LivingVinesEditor(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.NoSharedPCHs;
  PrivatePCHHeaderFile="Private/LivingVinesEditorPCH.h";
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","LivingVinesRuntime"});
  PrivateDependencyModuleNames.AddRange(new[]{"MeshDescription","StaticMeshDescription","UnrealEd","AssetRegistry","PCG","ProceduralMeshComponent","RenderCore","RHI"});
 }
}
