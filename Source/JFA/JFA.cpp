#include "Modules/ModuleManager.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "LivingVinesAudit.h"
class FJFAModule : public FDefaultGameModuleImpl {
 FDelegateHandle Handle;
 void StartupModule() override {Handle=FWorldDelegates::OnPostWorldInitialization.AddLambda([](UWorld* World,const UWorld::InitializationValues){if(World->IsGameWorld()&&FParse::Param(FCommandLine::Get(),TEXT("LivingVinesAudit")))World->OnWorldBeginPlay.AddLambda([World](){World->SpawnActor<ALivingVinesAudit>();});});}
 void ShutdownModule() override {FWorldDelegates::OnPostWorldInitialization.Remove(Handle);}
};
IMPLEMENT_PRIMARY_GAME_MODULE(FJFAModule,JFA,"JFA");
