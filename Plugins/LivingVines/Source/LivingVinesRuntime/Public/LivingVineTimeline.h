#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LivingVineArt.h"
#include "LivingVineTimeline.generated.h"
class ULivingVineSupportData;
class UStaticMesh;
class UMaterialInterface;
UENUM(BlueprintType)
enum class ELivingVineEventKind : uint8 { Plant, BeginStroke, Clear, EndStroke, RecoveryMode, RootLimit };
USTRUCT(BlueprintType)
struct LIVINGVINESRUNTIME_API FLivingVineTimelineEvent {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Event") int32 Tick=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Event") ELivingVineEventKind Kind=ELivingVineEventKind::Plant;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Event") FVector LocalPosition=FVector::ZeroVector;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Event") float Value=0;
};
/** Persistent deterministic recipe; no GPU resources or source actor references. */
UCLASS(BlueprintType)
class LIVINGVINESRUNTIME_API ULivingVineTimeline : public UDataAsset {
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Timeline") int32 FormatVersion=1;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Timeline") bool ValidCapture=true;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Timeline",meta=(ClampMin="0",ClampMax="36000")) int32 DurationTicks=0;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Timeline") TArray<FLivingVineTimelineEvent> Events;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") FTransform FieldTransform;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<ULivingVineSupportData> Support;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UStaticMesh> DisplayMesh;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Instanced,Category="Configuration") TObjectPtr<ULivingVineArtPreset> Preset;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TArray<FLivingVineGuide> Guides;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TArray<FVector> InitialRoots;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") int32 RandomSeed=1729;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") int32 RootLimit=5;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") bool KeepCleared=false;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") float LeafUnfoldSeconds=2.8f;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") float Wind=.35f;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") float LeafScale=1;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") float PickTolerance=20;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UStaticMesh> LeafMesh;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UStaticMesh> LeafMeshB;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TArray<TObjectPtr<UStaticMesh>> LeafVariants;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UMaterialInterface> StemMaterial;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UMaterialInterface> LeafMaterial;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UMaterialInterface> WallMaterial;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Configuration") TObjectPtr<UMaterialInterface> BarkMaterial;
 UFUNCTION(BlueprintPure,Category="Living Vines|Timeline") bool Validate(FString& Error) const;
};
