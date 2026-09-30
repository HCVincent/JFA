#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivingVinesStaticBaker.generated.h"
class ALivingVineField;
class UStaticMesh;
class UMaterialInterface;
USTRUCT(BlueprintType)
struct LIVINGVINESEDITOR_API FLivingVineBakeInfo {
  GENERATED_BODY()
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bake")
  int32 StemTriangles = 0;
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bake")
  int32 LeafTriangles = 0;
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bake")
  int32 VisibleLeaves = 0;
  UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bake")
  float SimulationTime = 0;
};
UCLASS()
class LIVINGVINESEDITOR_API ULivingVinesStaticBaker
    : public UBlueprintFunctionLibrary {
  GENERATED_BODY()
public:
  /** Snapshot a paused live field, or the mature editor preview, into a new
   * self-contained Static Mesh. Geometry remains in field-local coordinates.
   * Place it using the source field transform. */
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor|Bake")
  static UStaticMesh *BakeField(ALivingVineField *Field,
                                const FString &AssetPath, bool SimpleCollision,
                                UMaterialInterface *StaticStem,
                                UMaterialInterface *StaticLeaf,
                                FLivingVineBakeInfo &Info, FString &Error);
};
