#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LivingVinesStaticBaker.h"
#include "LivingVinesBakeTool.generated.h"
class ALivingVineField;
class UStaticMesh;
class UMaterialInterface;
/** Place this editor tool, choose a field and a new asset path, then click
 * Bake. */
UCLASS()
class LIVINGVINESEDITOR_API ALivingVinesBakeTool : public AActor {
  GENERATED_BODY()
public:
  ALivingVinesBakeTool();
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  TObjectPtr<ALivingVineField> SourceField;
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  FString AssetPath = TEXT("/Game/Plants/SM_BakedVines");
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  bool SimpleCollision = false;
  /** Match the built-in botanical or natural ivy material pair to the source. */
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  bool AutoDefaultMaterialPair = true;
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  TObjectPtr<UMaterialInterface> StaticStem;
  UPROPERTY(EditAnywhere, Category = "Living Vines|Bake")
  TObjectPtr<UMaterialInterface> StaticLeaf;
  UPROPERTY(VisibleAnywhere, Category = "Living Vines|Bake")
  TObjectPtr<UStaticMesh> LastBakedMesh;
  UPROPERTY(VisibleAnywhere, Category = "Living Vines|Bake")
  FLivingVineBakeInfo Result;
  UPROPERTY(VisibleAnywhere, Category = "Living Vines|Bake") FString Error;
  UFUNCTION(CallInEditor, Category = "Living Vines|Bake") void Bake();
};
