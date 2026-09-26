#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "JFAGrowth.h"
#include "MyceliumDemo.generated.h"
class SWidget;
class SEditableTextBox;
class UTextureRenderTarget2D;
class AVineGarden;
class UStaticMeshComponent;
class UMaterialInterface;
struct FMyceliumRenderState;
UCLASS()
class JFA_API AMyceliumDemo : public AActor
{
    GENERATED_BODY()
  public:
    AMyceliumDemo();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Surface;
    UPROPERTY(EditAnywhere, Category = "Mycelium") TObjectPtr<UMaterialInterface> SurfaceMaterial;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Display;
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> PlantState;
    UPROPERTY(Transient) TObjectPtr<AVineGarden> Garden;
    bool PreserveCoverage = false;
    int32 Scenario = 1, Mode = 0, IntermediateRound = 3;
    bool Paused = false, HideArtHUD = false;
    bool KeepCleared = false;
    int32 RootLimit = 5;
    int32 ActiveRoots() const;
    bool SetRootLimitText(const FString& Text);
    bool AtRootLimit() const { return RootLimitUntil > Clock.Tick/60.f; }
    int32 ArtCamera = 0;
    int32 PreviousVirtualShadows = -1;
    FIntPoint Grid = FIntPoint(192, 128);
    JFA::FFixedClock Clock;
    TArray<JFA::FSeed> Seeds;
    FString ViewName() const;
    void ResetField(int32 NewScenario);

  private:
    TSharedPtr<FMyceliumRenderState, ESPMode::ThreadSafe> RenderState;
    TArray<uint32> Obstacles;
    bool Dirty = true, PartialDirty = true;
    int32 ArrivalIterations = 0;
    FVector2D Agent = FVector2D(96, 64);
    bool AgentActive = false;
    int32 CaptureScenario = 0, CaptureIndex = 0, Frame = 0;
    int32 RootAudit=0;
    void AuditRootFrame();
    bool SurfaceAudit=false;
    void AuditSurfaceFrame();
    bool InputAudit = false, AuditPassed = true, RecoveryAudit = false;
    TArray<float> FirstRecoverySamples;
    int32 AuditCycleRootId=0;
    void AuditRecoveryFrame();
    FVector2D AuditScreen;
    uint64 AuditPausedTick = 0;
    TArray<FVector4f> AuditOriginalNodes;
    FString AuditReport;
    FString CinemaFrameTimings=TEXT("frame,engine_delta_ms,gpu_frame_ms\n");
    // Per-cell edit state: held, earliest regrowth time, regrowth rate, reserved.
    TArray<FVector4f> Recovery;
    bool RecoveryDirty = true, BrushDown = false;
    FVector2D PreviousBrush;
    bool PreviousBrushValid = false;
    FRandomStream RecoveryRandom;
    uint32 StrokeSeed = 0;
    float RootLimitUntil = 0;
    int32 NextSeedId = 0;
    TSharedPtr<SWidget> RootControls;
    TSharedPtr<SEditableTextBox> RootLimitInput;
    void CreateRootControls();
    void PaintRemoval(FVector2D Cell);
    void ToggleRecovery();
    void ReplantCleared(FIntPoint Cell);
    float RecoveryNoise(int32 X, int32 Y) const;
    void AuditFrame();
    void AuditCheck(bool Value, const TCHAR *Label);
    float AuditCoverage(FIntPoint Cell = FIntPoint(-1,-1));
    void AuditVines(int32 Phase);
    bool MouseCell(FVector2D &Cell) const;
    void Submit(int32 Steps, FVector4f Inhibitor);
};
UCLASS()
class JFA_API AMyceliumHUD : public AHUD
{
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
UCLASS()
class JFA_API AMyceliumGameMode : public AGameModeBase
{
    GENERATED_BODY()
  public:
    AMyceliumGameMode();
};
