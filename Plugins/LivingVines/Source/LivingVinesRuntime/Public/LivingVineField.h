#pragma once
#include "VineGarden.h"
#include "LivingVineField.generated.h"
struct FMyceliumRenderState;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLivingVineRootEvent,int32,RootId);
/** Independent plant simulation. Coordinates are world-space at the Blueprint boundary. */
UCLASS(BlueprintType,Blueprintable,ClassGroup=(LivingVines))
class LIVINGVINESRUNTIME_API ALivingVineField : public AVineGarden
{
 GENERATED_BODY()
public:
 ALivingVineField();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation",meta=(ClampMin="1",ClampMax="32")) int32 RootLimit=5;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation") bool KeepCleared=false;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation") int32 RandomSeed=1729;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation",meta=(ClampMin="0.05",ClampMax="4")) float GrowthSpeed=1;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation",meta=(ClampMin="0.1",ClampMax="100")) float SurfacePickTolerance=20;
 /** Local positions seeded when play starts. Empty means an empty field. */
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Simulation") TArray<FVector> InitialPlantLocations;
 UPROPERTY(BlueprintAssignable,Category="Living Vines|Events") FLivingVineRootEvent OnPlanted;
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool PlantAtWorldPosition(FVector WorldPosition);
 /** Call while dragging; BeginClearStroke/EndClearStroke delimit a continuous stroke. Radius is in world cm. */
 UFUNCTION(BlueprintCallable,Category="Living Vines") void BeginClearStroke();
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool ClearAtWorldPosition(FVector WorldPosition,float Radius=90);
 UFUNCTION(BlueprintCallable,Category="Living Vines") void EndClearStroke();
 UFUNCTION(BlueprintCallable,Category="Living Vines") void SetRecoveryMode(bool bKeepCleared);
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool SetRootLimit(int32 NewLimit);
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool SetGrowthSpeed(float NewSpeed);
 UFUNCTION(BlueprintCallable,Category="Living Vines") void SetPaused(bool bPaused);
 /** Clear all simulation state, retaining selected configuration. */
 UFUNCTION(BlueprintCallable,Category="Living Vines") void ResetSimulation();
 /** Snapshot preset/guide edits, reset simulation and plant configured initial locations. */
 UFUNCTION(CallInEditor,BlueprintCallable,Category="Living Vines|Art Direction") bool ApplyArtDirection();
 UFUNCTION(BlueprintCallable,Category="Living Vines|Art Direction") bool SetArtPreset(ULivingVineArtPreset* Preset);
 UFUNCTION(BlueprintPure,Category="Living Vines") int32 GetActiveRootCount() const;
 UFUNCTION(BlueprintPure,Category="Living Vines") float GetSimulationTime() const;
 UFUNCTION(BlueprintPure,Category="Living Vines") bool IsSimulationPaused() const {return Paused;}
 /** Ground: chart 0. Wall/trunk atlas: chart 0 floor-wall, chart 1 trunk. UV in [0,1). */
 UFUNCTION(BlueprintPure,Category="Living Vines") bool SurfacePointToWorld(int32 Chart,FVector2D UV,FVector& WorldPosition) const;
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool RaycastSurface(FVector WorldOrigin,FVector WorldDirection,FVector& WorldPosition) const;
 /** Baked graph sample in world coordinates. Chart UV queries apply only to the original analytic studies. */
 UFUNCTION(BlueprintPure,Category="Living Vines|Support") bool SupportNodeToWorld(int32 Node,FVector& WorldPosition) const;
 UFUNCTION(BlueprintPure,Category="Living Vines|Diagnostics") UTextureRenderTarget2D* GetPlantStateTexture() const {return StateTexture;}
 /** C++ benchmark diagnostic; waits for this field's queued rendering before returning timestamp samples. */
 FString GetGpuTimingSamples() const;
protected:
 UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> DebugTexture;
private:
 TSharedPtr<FMyceliumRenderState,ESPMode::ThreadSafe> RenderState;
 FIntPoint Grid=FIntPoint(128,96);
 JFA::FFixedClock Clock;
 TArray<JFA::FSeed> Seeds;
 TArray<uint32> Obstacles;
 TArray<FVector4f> Recovery;
 FRandomStream Random;
 uint32 StrokeSeed=0;
 int32 NextSeedId=0,PreviousCell=INDEX_NONE;
 bool Ready=false,Paused=false,Dirty=true,RecoveryDirty=true,PreserveCoverage=false,StrokeActive=false;
 int32 PositionCell(FVector WorldPosition) const;
 float RecoveryNoise(int32 X,int32 Y) const;
 TArray<float> EditDistances(int32 Start,float Limit=MAX_flt,bool HeldOnly=false) const;
 void Submit(int32 Steps);
};
