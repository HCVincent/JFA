#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivingVinesTimelineTool.generated.h"
class ALivingVineField;
class ULivingVineTimeline;
UCLASS()
class LIVINGVINESEDITOR_API ALivingVinesTimelineTool:public AActor {
 GENERATED_BODY()
public:
 ALivingVinesTimelineTool(){bIsEditorOnlyActor=true;}
 UPROPERTY(EditAnywhere,Category="Living Vines|Timeline") TObjectPtr<ALivingVineField> SourceField;
 UPROPERTY(EditAnywhere,Category="Living Vines|Timeline") FString NewAssetPath=TEXT("/Game/Plants/DA_PlantTake");
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Timeline") TObjectPtr<ULivingVineTimeline> SavedTake;
 UPROPERTY(Transient) TObjectPtr<ULivingVineTimeline> PendingTake;
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Timeline") FString Error;
 UFUNCTION(CallInEditor,Category="Living Vines|Timeline") void StartRecording();
 UFUNCTION(CallInEditor,Category="Living Vines|Timeline") void FinishAndSave();
};
