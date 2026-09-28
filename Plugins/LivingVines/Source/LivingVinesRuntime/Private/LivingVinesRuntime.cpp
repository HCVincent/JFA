#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"
class FLivingVinesRuntimeModule : public IModuleInterface {
 void StartupModule() override {
  auto Plugin=IPluginManager::Get().FindPlugin(TEXT("LivingVines"));
  check(Plugin.IsValid());
  AddShaderSourceDirectoryMapping(TEXT("/JFA"),FPaths::Combine(Plugin->GetBaseDir(),TEXT("Shaders")));
 }
};
IMPLEMENT_MODULE(FLivingVinesRuntimeModule,LivingVinesRuntime)
