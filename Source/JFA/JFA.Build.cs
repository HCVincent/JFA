using UnrealBuildTool;
public class JFA : ModuleRules {
 public JFA(ReadOnlyTargetRules Target) : base(Target) {
  PrivateIncludePaths.Add(ModuleDirectory);
  PCHUsage = PCHUsageMode.NoSharedPCHs;
  PrivatePCHHeaderFile = "JFAPCH.h";
  if(Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new[]{"UnrealEd","BlueprintGraph","KismetCompiler","AssetRegistry","LivingVinesEditor"});
  PublicDependencyModuleNames.AddRange(new[]{"LivingVinesRuntime","Core","CoreUObject","Engine","InputCore","RHI","RenderCore","Renderer","PCG","ProceduralMeshComponent","Slate","SlateCore"});
 }
}
