#include "LivingVinesExampleInput.h"
#include "LivingVineField.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
ALivingVinesExampleInput::ALivingVinesExampleInput(){PrimaryActorTick.bCanEverTick=true;}
void ALivingVinesExampleInput::BeginPlay(){Super::BeginPlay();if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesAudit"))){SetActorTickEnabled(false);return;}if(auto PC=GetWorld()->GetFirstPlayerController()){PC->bShowMouseCursor=true;PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));}}
void ALivingVinesExampleInput::Tick(float Delta)
{
 Super::Tick(Delta);auto PC=GetWorld()->GetFirstPlayerController();if(!PC)return;
 FVector O=FVector::ZeroVector,D=FVector::ZeroVector,P=FVector::ZeroVector;ALivingVineField* Hit=nullptr;double Best=MAX_dbl;
 if(PC->DeprojectMousePositionToWorld(O,D))for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){FVector Q;const bool Pick=PC->IsInputKeyDown(EKeys::RightMouseButton)?It->RaycastGrowth(O,D,Q):It->RaycastSurface(O,D,Q);if(Pick&&FVector::DistSquared(O,Q)<Best){Hit=*It;P=Q;Best=FVector::DistSquared(O,Q);}}
 if(Hit&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))Hit->PlantAtWorldPosition(P);
 if(PC->IsInputKeyDown(EKeys::RightMouseButton)&&Hit){if(StrokeField.Get()!=Hit){if(StrokeField.IsValid())StrokeField->EndClearStroke();StrokeField=Hit;Hit->BeginClearStroke();}Hit->ClearAtWorldPosition(P);}
 else if(StrokeField.IsValid()){StrokeField->EndClearStroke();StrokeField.Reset();}
 for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){if(PC->WasInputKeyJustPressed(EKeys::B))It->SetRecoveryMode(!It->KeepCleared);if(PC->WasInputKeyJustPressed(EKeys::SpaceBar))It->SetPaused(!It->IsSimulationPaused());if(PC->WasInputKeyJustPressed(EKeys::R))It->ResetSimulation();}
 FString Status=Hit?FString::Printf(TEXT("Roots %d / %d | %s"),Hit->GetActiveRootCount(),Hit->RootLimit,Hit->KeepCleared?TEXT("KEEP CLEARED"):TEXT("AUTO RECOVER")):TEXT("Point at either wall or trunk");
 if(GEngine)GEngine->AddOnScreenDebugMessage(uint64(GetUniqueID()),0.f,FColor(185,223,205),TEXT("LIVING VINES | LMB plant | RMB clear | B recovery | SPACE pause | R reset | ")+Status);
}
