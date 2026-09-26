#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PCGSettings.h"
#include "JFAGPU.h"
#include "JFASurface.h"
#include "VineGarden.generated.h"
class UProceduralMeshComponent;
class UPCGComponent;
class UPCGGraph;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
UCLASS()
class JFA_API AVineGarden : public AActor
{
 GENERATED_BODY()
public:
 AVineGarden();
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction") bool Cinematic=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction") bool SurfaceGrowth=false;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Support;
 UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> WallMaterial;
 UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> BarkMaterial;
 JFA::FSurfaceAtlas SurfaceAtlas;
 void RebuildSurface(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles);
 void BuildSurfaceSupport();
 void GenerateFoliage();
 UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Vines;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UPCGComponent> Foliage;
 UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> StemMaterial;
 UPROPERTY(EditAnywhere) TObjectPtr<UMaterialInterface> LeafMaterial;
 UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> LeafMesh;
 UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> LeafMeshB;
 UPROPERTY(EditAnywhere) TObjectPtr<UStaticMesh> RockMesh;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UPCGGraph> AssemblyGraph;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> StemMID;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LeafMID;
 UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> StateTexture;
 TArray<FVector4f> Nodes;
 TArray<FTransform> LeafTransforms;
 TArray<int32> LeafNodes;
 void Rebuild(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles);
 void BindState(UTextureRenderTarget2D* Texture);
 UFUNCTION(CallInEditor,BlueprintCallable) void PreviewGarden();
 UFUNCTION() void OnFoliageGenerated(UPCGComponent* Component);
 int32 GeneratedLeaves = 0;
};
UCLASS()
class JFA_API UVinePointsSettings : public UPCGSettings
{
 GENERATED_BODY()
protected:
 virtual TArray<FPCGPinProperties> InputPinProperties() const override { return {}; }
 virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
 virtual FPCGElementPtr CreateElement() const override;
};
