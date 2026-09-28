using UnrealBuildTool;
public class LivingVinesRuntime : ModuleRules {
 public LivingVinesRuntime(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.NoSharedPCHs;
  PrivatePCHHeaderFile = "Private/LivingVinesPCH.h";
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","RHI","RenderCore","PCG","ProceduralMeshComponent"});
  PrivateDependencyModuleNames.AddRange(new[]{"Renderer","Projects","InputCore"});
 }
}
