#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivingVinesSupportBaker.generated.h"
class UStaticMesh;
class ULivingVineSupportData;
namespace JFA { struct FSurfaceAtlas; }
/** Editor-only authoring; the resulting asset is consumed by the runtime module. */
UCLASS()
class LIVINGVINESEDITOR_API ULivingVinesSupportBaker : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
  public:
    /** Build without saving. Imported winding is aligned to the authored surface normals. */
    static bool BuildStaticMeshAtlas(UStaticMesh *Mesh, float TargetEdgeLength,
                                    bool WeldCoincidentVertices, JFA::FSurfaceAtlas &Atlas,
                                    FString &Error);
    /** AssetPath is a new long package name, e.g. /Game/Vines/Support_Arch. Existing assets are never
     * overwritten. */
    UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
    static ULivingVineSupportData *BakeStaticMesh(UStaticMesh *Mesh, float TargetEdgeLength,
                                                  bool WeldCoincidentVertices, const FString &AssetPath,
                                                  FString &Error);
    /** Create a simple editor-authored proxy with explicit topology. All coordinates are local cm. */
    UFUNCTION(BlueprintCallable, Category = "Living Vines|Editor")
    static UStaticMesh *CreateProxyMesh(const TArray<FVector> &Vertices, const TArray<FIntVector> &Triangles,
                                        const FString &AssetPath, FString &Error);
};
