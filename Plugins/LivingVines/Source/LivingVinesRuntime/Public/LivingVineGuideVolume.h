#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivingVineArt.h"
#include "LivingVineGuideVolume.generated.h"
class UBoxComponent;
class UArrowComponent;
class AVineGarden;
/** Visible editor box/arrow. Assign a field; ApplyArtDirection snapshots volumes for runtime. */
UCLASS(BlueprintType, Blueprintable, ClassGroup = (LivingVines))
class LIVINGVINESRUNTIME_API ALivingVineGuideVolume : public AActor
{
    GENERATED_BODY()
  public:
    ALivingVineGuideVolume();
    virtual void OnConstruction(const FTransform &Transform) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide")
    TObjectPtr<AVineGarden> TargetField;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide")
    ELivingVineGuideKind Kind = ELivingVineGuideKind::Direction;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide")
    FVector HalfExtent = FVector(100);
    /** In guide-actor local space; arrow points along this vector. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide")
    FVector Direction = FVector::ForwardVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide",
              meta = (ClampMin = "0", ClampMax = "4"))
    float Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide",
              meta = (ClampMin = "0", ClampMax = "3"))
    float DensityMultiplier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Living Vines|Guide",
              meta = (ClampMin = "0", ClampMax = "1000"))
    float BlendDistance = 40;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Living Vines|Guide")
    TObjectPtr<UBoxComponent> Box;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Living Vines|Guide")
    TObjectPtr<UArrowComponent> Arrow;
    bool Resolve(const AVineGarden &Field, FLivingVineGuide &Out, FString &Error) const;
};
