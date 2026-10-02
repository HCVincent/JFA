#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PCGSettings.h"
#include "JFAGPU.h"
#include "JFASurface.h"
#include "LivingVineArt.h"
#include "VineGarden.generated.h"
class UProceduralMeshComponent;
class UPCGComponent;
class UPCGGraph;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class ULivingVineSupportData;
UCLASS()
class LIVINGVINESRUNTIME_API AVineGarden : public AActor
{
 GENERATED_BODY()
public:
 AVineGarden();
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction") bool Cinematic=false;
 /** Enables age after actual GPU establishment, leaf unfolding and simulated wind. Requires baked support. */
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Development") bool PlantDevelopment=false;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Development",meta=(ClampMin="0.1",ClampMax="30")) float LeafUnfoldSeconds=2.8f;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Development",meta=(ClampMin="0",ClampMax="0.75")) float LeafWindAmplitude=.35f;
 TArray<FVector2f> DevelopmentKeys;
 void SetDevelopmentTime(float Time);

 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction") int32 ArtSeed=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction",meta=(ClampMin="0.05",ClampMax="3")) float LeafScaleMultiplier=1;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Art Direction") bool SurfaceGrowth=false;
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Generated") TObjectPtr<UProceduralMeshComponent> Support;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UMaterialInterface> WallMaterial;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UMaterialInterface> BarkMaterial;
 /** Baked static topology; empty retains the original analytic wall/trunk study. */
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Support") TObjectPtr<ULivingVineSupportData> SupportData;
 /** Optional visual mesh in the same local coordinates. Growth stays on the baked proxy. */
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Support") TObjectPtr<UStaticMesh> DisplayMesh;
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Generated") TObjectPtr<UStaticMeshComponent> StaticSupport;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Living Vines|Diagnostics") FString SupportError;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Art Direction") TObjectPtr<ULivingVineArtPreset> ArtPreset;
 /** Local boxes. Scene GuideVolume actors targeting this field are collected too. */
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Art Direction") TArray<FLivingVineGuide> LocalGuides;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Living Vines|Diagnostics") FString ArtDirectionError;
 UPROPERTY(Transient) TObjectPtr<ULivingVineArtPreset> ResolvedArt;
 TArray<FLivingVineGuide> ActiveGuides;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Art Direction") bool UseSceneGuides=true;
 bool RefreshArtDirection();
 bool LoadSupportSurface();
 void RebuildMeshSurface(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles);
 JFA::FSurfaceAtlas SurfaceAtlas;
 void RebuildSurface(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles);
 void BuildSurfaceSupport();
 void GenerateFoliage();
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Generated") TObjectPtr<UProceduralMeshComponent> Vines;
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Generated") TObjectPtr<UPCGComponent> Foliage;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UMaterialInterface> StemMaterial;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UMaterialInterface> LeafMaterial;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UStaticMesh> LeafMesh;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UStaticMesh> LeafMeshB;
 /** Optional additional leaf silhouettes. Stable point identity selects the pool entry. */
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TArray<TObjectPtr<UStaticMesh>> LeafVariants;
 TArray<UStaticMesh*> GetLeafMeshes() const;
 UPROPERTY(EditAnywhere,Category="Living Vines|Appearance") TObjectPtr<UStaticMesh> RockMesh;
 UPROPERTY(VisibleAnywhere,Category="Living Vines|Generated") TObjectPtr<UPCGGraph> AssemblyGraph;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> StemMID;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> LeafMID;
 UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> StateTexture;
 TMap<int32,FVector> RootPositions;
 TArray<FVector4f> Nodes;
 /** Actual local segment endpoint/radius. Empty for the legacy generators. */
 TArray<FVector4f> NodeSpheres;
 /** Contact mode diagnostics: role, attached, continuous unsupported length, support gap. */
 TArray<FVector4f> ContactDiagnostics;
 TArray<FTransform> LeafTransforms;
 TArray<int32> LeafNodes;
 /** Ordered alongside LeafTransforms, used only by OrganizedFoliage. */
 TArray<int32> LeafMeshIndices;
 TArray<float> LeafTints;
 void Rebuild(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles);
 void BindState(UTextureRenderTarget2D* Texture);
 UFUNCTION(CallInEditor,BlueprintCallable,Category="Living Vines") void PreviewGarden();
 UFUNCTION(BlueprintPure,Category="Living Vines|Diagnostics") bool IsGardenGenerating() const;
 UFUNCTION() void OnFoliageGenerated(UPCGComponent* Component);
 int32 GeneratedLeaves = 0;
};
UCLASS()
class LIVINGVINESRUNTIME_API UVinePointsSettings : public UPCGSettings
{
 GENERATED_BODY()
protected:
 virtual TArray<FPCGPinProperties> InputPinProperties() const override { return {}; }
 virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
 virtual FPCGElementPtr CreateElement() const override;
};
