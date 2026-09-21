#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"
class FJFAModule : public FDefaultGameModuleImpl
{
    virtual void StartupModule() override
    {
        AddShaderSourceDirectoryMapping(TEXT("/JFA"), FPaths::Combine(FPaths::ProjectDir(), TEXT("Shaders")));
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FJFAModule, JFA, "JFA");
