#pragma once
#include "VineGarden.h"
#include "LivingVineTimeline.h"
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
 /** Simulation seconds, keyable by a standard Sequencer Float property track. */
 UPROPERTY(Interp,EditAnywhere,BlueprintReadWrite,Category="Living Vines|Timeline") float SequenceTime=0;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Living Vines|Timeline") TObjectPtr<ULivingVineTimeline> Timeline;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Living Vines|Timeline") FString TimelineError;
 UPROPERTY(Transient,VisibleAnywhere,BlueprintReadOnly,Category="Living Vines|Timeline") TObjectPtr<ULivingVineTimeline> Recording;
 UFUNCTION(BlueprintCallable,Category="Living Vines|Timeline") void SetSequenceTime(float Seconds);
 UFUNCTION(BlueprintCallable,Category="Living Vines|Timeline") bool SetTimeline(ULivingVineTimeline* SavedTimeline);
 UFUNCTION(BlueprintCallable,CallInEditor,Category="Living Vines|Timeline") bool SeekTimeline(float Seconds);
 /** Starts a new recording from configured roots at time zero. */
 UFUNCTION(BlueprintCallable,CallInEditor,Category="Living Vines|Timeline") bool BeginRecording();
 UFUNCTION(BlueprintCallable,CallInEditor,Category="Living Vines|Timeline") ULivingVineTimeline* EndRecording();
 UFUNCTION(BlueprintPure,Category="Living Vines|Timeline") bool IsRecording() const {return Recording!=nullptr;}
 UFUNCTION(BlueprintPure,Category="Living Vines|Diagnostics") bool HasSimulationState() const {return Ready;}

 virtual void BeginPlay() override;
 virtual bool ShouldTickIfViewportsOnly() const override {return Recording!=nullptr;}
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
 /** Select attached support or a nearer spatial shoot for the clear brush. */
 UFUNCTION(BlueprintCallable,Category="Living Vines") bool RaycastGrowth(FVector WorldOrigin,FVector WorldDirection,FVector& WorldPosition) const;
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
 TMap<uint64,FVector4f> SpatialRecovery;
 FVector PreviousClearPosition=FVector::ZeroVector;
 bool PreviousClearValid=false;
 FRandomStream Random;
 uint32 StrokeSeed=0;
 int32 NextSeedId=0,PreviousCell=INDEX_NONE;
 UPROPERTY(Transient) TObjectPtr<ULivingVineTimeline> LoadedTimeline;
 int32 NextTimelineEvent=0;
 bool ApplyingTimeline=false,SimulationEnding=false;
 bool EnsureSimulationReady();
 void RecordEvent(ELivingVineEventKind Kind,FVector P=FVector::ZeroVector,float Value=0);
 void AdvanceTimelineTicks(int32 Target);
 bool Ready=false,Paused=false,Dirty=true,RecoveryDirty=true,PreserveCoverage=false,StrokeActive=false;
 int32 PositionCell(FVector WorldPosition) const;
 float RecoveryNoise(int32 X,int32 Y) const;
 TArray<float> EditDistances(int32 Start,float Limit=MAX_flt,bool HeldOnly=false) const;
 void Submit(int32 Steps);
};
