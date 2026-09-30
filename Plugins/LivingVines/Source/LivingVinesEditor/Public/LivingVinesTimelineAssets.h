#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivingVinesTimelineAssets.generated.h"
class ULivingVineTimeline;
UCLASS()
class LIVINGVINESEDITOR_API ULivingVinesTimelineAssets:public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Living Vines|Timeline") static ULivingVineTimeline* SaveRecording(ULivingVineTimeline* Recording,const FString& NewAssetPath,FString& Error);
};
