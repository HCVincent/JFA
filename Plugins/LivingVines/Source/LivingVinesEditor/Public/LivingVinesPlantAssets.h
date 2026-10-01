#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivingVinesPlantAssets.generated.h"
class UStaticMesh;
class UMaterialInterface;
class UMaterial;
UCLASS()
class LIVINGVINESEDITOR_API ULivingVinesPlantAssets
    : public UBlueprintFunctionLibrary {
  GENERATED_BODY()
public:
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static UStaticMesh *CreateArtMesh(const TArray<FVector> &Vertices,
                                    const TArray<FIntVector> &Triangles,
                                    const TArray<FVector2D> &UVs,
                                    UMaterialInterface *Material,
                                    const FString &AssetPath, FString &Error);
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static void ResetMaterialGraph(UMaterial *Material);
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static UStaticMesh *CreateLeaf(bool Lobed, const FString &AssetPath,
                                 UMaterialInterface *Material, FString &Error);
  /** Connected petiole and asymmetric ivy blade; three explicitly authored LODs. */
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static UStaticMesh *CreateIvyLeaf(bool Young, const FString &AssetPath,
                                  UMaterialInterface *Material, FString &Error);
  /** Cross sections are atlas pixel X bounds, ordered from MinY to MaxY. */
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static UStaticMesh *CreateCanopyLeaf(int32 Variant, FVector2D AtlasBase,
      float TipY, float MinY, float MaxY, const TArray<FVector2D>& Sections,
      float BladeLength, const FString& AssetPath, UMaterialInterface* Material, FString& Error,
      bool Sculpted = false);
  UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
  static bool CreateCinematicBlueprint(FString &Error);
};
