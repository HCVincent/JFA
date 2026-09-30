#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivingVinesSupportAuthoring.generated.h"
class UStaticMesh;
class ALivingVineField;
class ULivingVineSupportData;
/** Place this editor-only helper, set SourceMesh and TargetField, then press Bake Support. */
UCLASS()
class LIVINGVINESEDITOR_API ALivingVinesSupportAuthoring : public AActor
{
    GENERATED_BODY()
  public:
    ALivingVinesSupportAuthoring();
    UPROPERTY(EditAnywhere, Category = "Bake Support") TObjectPtr<UStaticMesh> SourceMesh;
    UPROPERTY(EditAnywhere, Category = "Bake Support", meta = (ClampMin = "1", ClampMax = "1000"))
    float TargetEdgeLength = 20;
    UPROPERTY(EditAnywhere, Category = "Bake Support") bool WeldCoincidentVertices = true;
    UPROPERTY(EditAnywhere, Category = "Bake Support") FString AssetPath = TEXT("/Game/Vines/Support_New");
    UPROPERTY(EditAnywhere, Category = "Bake Support") TObjectPtr<ALivingVineField> TargetField;
    UPROPERTY(VisibleAnywhere, Category = "Bake Support") TObjectPtr<ULivingVineSupportData> BakedData;
    UPROPERTY(VisibleAnywhere, Category = "Bake Support") FString Result;
    UFUNCTION(CallInEditor, Category = "Bake Support") void BakeSupport();
};
