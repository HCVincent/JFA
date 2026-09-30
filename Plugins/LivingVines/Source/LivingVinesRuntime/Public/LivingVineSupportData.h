#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "JFASurface.h"
class UStaticMesh;
#include "LivingVineSupportData.generated.h"
/** Cookable actor-local graph. No source mesh CPU buffers or editor module are needed in game. */
UCLASS(BlueprintType)
class LIVINGVINESRUNTIME_API ULivingVineSupportData : public UDataAsset
{
    GENERATED_BODY()
  public:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") int32 FormatVersion = 1;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") int32 ActiveNodes = 0;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") float CellSize = 1;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") float RequestedEdgeLength = 20;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") bool WeldedCoincidentVertices = false;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") FString SourceMeshPath;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Support") TObjectPtr<UStaticMesh> SourceMesh;
    UPROPERTY() FIntPoint GridSize = FIntPoint::ZeroValue;
    UPROPERTY() TArray<FVector> Positions;
    UPROPERTY() TArray<FVector> Normals;
    UPROPERTY() TArray<int32> LinkTargets;
    UPROPERTY() TArray<float> LinkCosts;
    UPROPERTY() TArray<FVector> MeshPositions;
    UPROPERTY() TArray<FIntVector> MeshTriangles;
    UPROPERTY() TArray<int32> TriangleCells;
    UPROPERTY() TArray<FIntPoint> NodeTriangles;
    bool LoadAtlas(JFA::FSurfaceAtlas &Out, FString &Error) const;
    void StoreAtlas(const JFA::FSurfaceAtlas &Atlas);
};
