using UnrealBuildTool;
public class JFA : ModuleRules {
 public JFA(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","RHI","RenderCore","Renderer"});
 }
}
