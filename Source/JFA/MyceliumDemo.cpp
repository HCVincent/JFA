#include "MyceliumDemo.h"
#include "VineGarden.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraActor.h"
#include "SceneView.h"
#include "DynamicRHI.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "JFAScene.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "MyceliumRender.h"
#include "RHIGPUReadback.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "UObject/ConstructorHelpers.h"
AMyceliumDemo::AMyceliumDemo()
{
    PrimaryActorTick.bCanEverTick = true;
    Surface = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Field"));
    RootComponent = Surface;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
    Surface->SetStaticMesh(Mesh.Object);
    Surface->SetRelativeScale3D(FVector(12, 8, 1));
    Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}
AMyceliumGameMode::AMyceliumGameMode()
{
    HUDClass = AMyceliumHUD::StaticClass();
    DefaultPawnClass = nullptr;
}
void AMyceliumDemo::BeginPlay()
{
    Super::BeginPlay();
    RenderState = MakeShared<FMyceliumRenderState, ESPMode::ThreadSafe>();
    Display = NewObject<UTextureRenderTarget2D>(this);
    Display->bCanCreateUAV = true;
    Display->RenderTargetFormat = RTF_RGBA16f;
    Display->ClearColor = FLinearColor::Black;
    Display->InitAutoFormat(1152, 768);
    Display->UpdateResourceImmediate(true);
    if (SurfaceMaterial)
    {
        auto M = UMaterialInstanceDynamic::Create(SurfaceMaterial, this);
        M->SetTextureParameterValue(TEXT("FieldTexture"), Display);
        Surface->SetMaterial(0, M);
    }
    auto PC = GetWorld()->GetFirstPlayerController();
    if (PC)
    {
        PC->bShowMouseCursor = true;
        PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    }
    InputAudit = FParse::Param(FCommandLine::Get(), TEXT("JFAInputAudit"));
    FParse::Value(FCommandLine::Get(), TEXT("JFACapture="), CaptureScenario);
    CaptureScenario = FMath::Clamp(CaptureScenario, 0, 3);
    for(TActorIterator<AVineGarden> It(GetWorld());It;++It){Garden=*It;break;}
    if(Garden){PlantState=NewObject<UTextureRenderTarget2D>(this);PlantState->bCanCreateUAV=true;PlantState->RenderTargetFormat=RTF_RGBA16f;PlantState->InitAutoFormat(8192,1);PlantState->UpdateResourceImmediate(true);Garden->BindState(PlantState);Surface->SetVisibility(false);}
    if(Garden&&Garden->Cinematic){if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable"))){PreviousVirtualShadows=C->GetInt();C->SetWithCurrentPriority(1);UE_LOG(LogTemp,Display,TEXT("CINEMA_VSM %d"),C->GetInt());}}
    ResetField(CaptureScenario ? CaptureScenario : 1);
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_BEGIN scenario=%d grid=%dx%d material=%s"), Scenario, Grid.X, Grid.Y,
           *GetNameSafe(SurfaceMaterial));
}
void AMyceliumDemo::EndPlay(const EEndPlayReason::Type Reason)
{
    FlushRenderingCommands();
    RenderState.Reset();
    if(PreviousVirtualShadows>=0)if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable")))C->SetWithCurrentPriority(PreviousVirtualShadows);
    Super::EndPlay(Reason);
}
void AMyceliumDemo::ResetField(int32 NewScenario)
{
    Scenario = NewScenario;
    Clock.Reset();
    Paused = false;
    Seeds.Reset();
    Obstacles.Init(0, Grid.X * Grid.Y);
    Agent = FVector2D(Grid.X * .5, Grid.Y * .5);
    AgentActive = false;
    ArrivalIterations = JFA::BuildScene(Grid, Scenario, Seeds, Obstacles);
    if(Garden&&Scenario!=3){for(int Y=0;Y<Grid.Y;++Y)for(int X=0;X<Grid.X;++X){float U=float(X)/Grid.X,V=float(Y)/Grid.Y;Obstacles[Y*Grid.X+X]=(U>.44&&U<.51&&V>.62&&V<.71)||(U>.77&&U<.82&&V>.49&&V<.56);}ArrivalIterations=JFA::ArrivalIterationBound(Grid,Obstacles);}
    Dirty = true;
    PreserveCoverage = false;
    PartialDirty = true;
    if(Garden)Garden->Rebuild(Grid,Seeds,Obstacles);
    if(Garden&&Garden->Cinematic&&Frame>2){ArtCamera=Scenario==3?2:0;for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),ArtCamera)))){GetWorld()->GetFirstPlayerController()->SetViewTargetWithBlend(*It,.8f);break;}}
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_RESET scenario=%d seeds=%d arrival_bound=%d"), Scenario, Seeds.Num(),
           ArrivalIterations);
}
bool AMyceliumDemo::MouseCell(FVector2D &Cell) const
{
    auto PC = GetWorld()->GetFirstPlayerController();
    FVector O, D;
    float X = 0, Y = 0;
    if (!PC)
        return false;
    if (InputAudit)
    {
        X = AuditScreen.X;
        Y = AuditScreen.Y;
    }
    else if (!PC->GetMousePosition(X, Y))
        return false;
    if(Garden){
        // UE's convenience deprojection truncates fractional pixels. Preserve them for accurate perspective picking.
        auto LP=PC->GetLocalPlayer();FSceneViewProjectionData Projection;
        if(!LP||!LP->ViewportClient||!LP->GetProjectionData(LP->ViewportClient->Viewport,Projection))return false;
        const auto Rect=Projection.GetConstrainedViewRect();auto Inverse=Projection.ComputeViewProjectionMatrix().Inverse();
        double U=(double(X)-Rect.Min.X)/Rect.Width()*2-1,V=1-(double(Y)-Rect.Min.Y)/Rect.Height()*2;
        auto Near=Inverse.TransformFVector4(FVector4(U,V,1,1)),Far=Inverse.TransformFVector4(FVector4(U,V,.01,1));
        if(FMath::IsNearlyZero(Near.W)||FMath::IsNearlyZero(Far.W))return false;
        O=FVector(Near)/Near.W;D=(FVector(Far)/Far.W-O).GetSafeNormal();
    }else if(!PC->DeprojectScreenPositionToWorld(X,Y,O,D))return false;
    if(FMath::Abs(D.Z)<.0001)return false;
    float T = -O.Z / D.Z;
    if (T < 0)
        return false;
    FVector P = O + D * T;
    Cell = FVector2D((P.X / 1200 + .5) * Grid.X, (P.Y / 800 + .5) * Grid.Y);
    return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < Grid.X && Cell.Y < Grid.Y;
}
FString AMyceliumDemo::ViewName() const
{
    static const TCHAR *Names[] = {
        TEXT("LIVING FIELD"),      TEXT("SEED / REGION ID"),        TEXT("EUCLIDEAN DISTANCE"),
        TEXT("DISTANCE GRADIENT"), TEXT("OBSTACLE / REACHABILITY"), TEXT("COVERAGE"),
        TEXT("EXACT ERROR x50"),   TEXT("JFA INTERMEDIATE")};
    return FString(Names[Mode]) + (Mode == 7 ? FString::Printf(TEXT(" / round %d"), IntermediateRound) : TEXT(""));
}
void AMyceliumDemo::Submit(int32 Steps, FVector4f Inhibitor)
{
    FMyceliumFrame F;
    F.Grid = Grid;
    F.Steps = Steps;
    F.EndTick = Clock.Tick;
    F.Mode = Mode;
    F.Round = IntermediateRound;
    F.IterationBound = ArrivalIterations;
    F.Dirty = Dirty;
    F.PartialDirty = PartialDirty;
    F.Inhibitor = Inhibitor;
    F.WriteTimings = (Frame % 120 == 0);
    F.PreserveCoverage=PreserveCoverage;
    if(Garden)F.VineNodes=Garden->Nodes;
    if (Dirty)
    {
        F.Obstacles = Obstacles;
        F.Exact = JFA::ExactNearest(Grid, Seeds).Distance;
    }
    if (Dirty || PartialDirty)
        F.Seeds = Seeds;
    Dirty = false;
    PartialDirty = false;
    auto State = RenderState;
    auto Resource = Display->GameThread_GetRenderTargetResource();
    auto PlantResource = PlantState ? PlantState->GameThread_GetRenderTargetResource() : nullptr;
    PreserveCoverage=false;
    ENQUEUE_RENDER_COMMAND(MyceliumFrame)([State, Resource, PlantResource, F = MoveTemp(F)](FRHICommandListImmediate &Cmd) {
        RenderMycelium(Cmd, *State, F, Resource->GetRenderTargetTexture(),PlantResource?PlantResource->GetRenderTargetTexture():nullptr);
    });
}
void AMyceliumDemo::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ++Frame;
    if(Frame==2&&Garden&&Garden->Cinematic){int32 Requested=Scenario==3?2:0;FParse::Value(FCommandLine::Get(),TEXT("JFACamera="),Requested);if(Requested>0&&Requested<3){ArtCamera=Requested;for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),ArtCamera)))){GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);break;}}}
    if (InputAudit)
        AuditFrame();
    auto PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
        return;
    if(Garden&&Garden->Cinematic){
        if(PC->WasInputKeyJustPressed(EKeys::H))HideArtHUD=!HideArtHUD;
        if(PC->WasInputKeyJustPressed(EKeys::C)){ArtCamera=(ArtCamera+1)%3;for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),ArtCamera)))){PC->SetViewTargetWithBlend(*It,.8f);break;}}
    }
    if (PC->WasInputKeyJustPressed(EKeys::One))
        ResetField(1);
    if (PC->WasInputKeyJustPressed(EKeys::Two))
        ResetField(2);
    if (PC->WasInputKeyJustPressed(EKeys::Three))
        ResetField(3);
    if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
    {
        Paused = !Paused;
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_PAUSE %d tick=%llu"), Paused, Clock.Tick);
    }
    if (PC->WasInputKeyJustPressed(EKeys::R))
        ResetField(Scenario);
    if (PC->WasInputKeyJustPressed(EKeys::V))
    {
        Grid = Grid.X == 192 ? FIntPoint(96, 64) : FIntPoint(192, 128);
        ResetField(Scenario);
    }
    if (PC->WasInputKeyJustPressed(EKeys::D))
    {
        Mode = (Mode + 1) % 8;
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_VIEW %d"), Mode);
    }
    if (PC->WasInputKeyJustPressed(EKeys::J))
    {
        IntermediateRound = (IntermediateRound + 1) % 9;
        PartialDirty = true;
        Mode = 7;
    }
    if(Garden){Surface->SetVisibility(Mode!=0);Garden->SetActorHiddenInGame(Mode!=0);}
    FVector2D Cell;
    bool Inside = MouseCell(Cell);
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && Inside && Seeds.Num() < (Garden ? 5 : 32) &&
        !Obstacles[int32(Cell.Y) * Grid.X + int32(Cell.X)])
    {
        Seeds.Add({int32(Cell.X), int32(Cell.Y), Seeds.Num(), Garden ? int32(Clock.Tick) : 0});
        if(Garden){PreserveCoverage=true;Garden->Rebuild(Grid,Seeds,Obstacles);}else Clock.Reset();
        Dirty = true;
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_SOW %d %d seeds=%d"), int32(Cell.X), int32(Cell.Y), Seeds.Num());
    }
    if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton))
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_RMB inside=%d"), Inside);
    if (PC->WasInputKeyJustPressed(EKeys::F9))
    {
        FString Shot = FPaths::ProjectSavedDir() / FString::Printf(TEXT("JFA/interactive-%d.png"), Frame);
        FScreenshotRequest::RequestScreenshot(Shot, true, false);
    }
    FVector4f Inhibitor(-100, -100, 0, 0);
    if (Inside && PC->IsInputKeyDown(EKeys::RightMouseButton))
        Inhibitor = FVector4f(Cell.X, Cell.Y, Grid.X * .12, 1);
    FVector2D Move(PC->IsInputKeyDown(EKeys::Right) - PC->IsInputKeyDown(EKeys::Left),
                   PC->IsInputKeyDown(EKeys::Up) - PC->IsInputKeyDown(EKeys::Down));
    if (!Move.IsNearlyZero())
    {
        AgentActive = true;
        Agent += Move * DeltaSeconds * Grid.X * .22;
        Agent.X = FMath::Clamp(Agent.X, 0., double(Grid.X - 1));
        Agent.Y = FMath::Clamp(Agent.Y, 0., double(Grid.Y - 1));
    }
    if (PC->WasInputKeyJustPressed(EKeys::A))
    {
        AgentActive = !AgentActive;
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_AGENT %d"), AgentActive);
    }
    if (AgentActive)
        Inhibitor = FVector4f(Agent.X, Agent.Y, Grid.X * .09, 1);
    double T = Clock.Tick / 60.;
    if (Scenario == 2 && T >= 5 && T < 8)
        Inhibitor = FVector4f(Grid.X * .5, Grid.Y * .5, Grid.X * .30, 1);
    int32 Steps = Clock.Advance((CaptureScenario || InputAudit) ? 1. / 60. : DeltaSeconds, Paused, 8);
    Submit(Steps, Inhibitor);
    if(CaptureScenario&&Garden&&Garden->Cinematic)CinemaFrameTimings+=FString::Printf(TEXT("%d,%.6f,%.6f\n"),Frame,DeltaSeconds*1000.,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    if (CaptureScenario)
    {
        const double Times[3][4] = {{1, 3, 8, 9}, {4.9, 7.9, 11, 12}, {1, 4, 10, 11}};
        const double ArtPassage[4]={1,7,16,17};
        const double* CaptureTimes=(Garden&&CaptureScenario==3)?ArtPassage:Times[CaptureScenario-1];
        if (CaptureIndex < 3 && Clock.Tick / 60. >= CaptureTimes[CaptureIndex])
        {
            FString Name = FPaths::ProjectSavedDir() /
                           FString::Printf(TEXT("JFA/%sscenario-%d-%d.png"), Garden ? (Garden->Cinematic?TEXT("cinema-"):TEXT("art-")) : TEXT(""), CaptureScenario, CaptureIndex);
            IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
            FScreenshotRequest::RequestScreenshot(Name, true, false);
            UE_LOG(LogTemp, Display, TEXT("MYCELIUM_CAPTURE %s tick=%llu"), *Name, Clock.Tick);
            ++CaptureIndex;
            if(Garden&&CaptureScenario==3&&CaptureIndex==3){
                TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
                bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
                bool Clear=true,Connected=true;int Far=0;
                for(int I=0;I<Garden->Nodes.Num();++I){auto N=Garden->Nodes[I];int X=int(N.X),Y=int(N.Y),P=int(N.Z);Clear&=X>=0&&Y>=0&&X<Grid.X&&Y<Grid.Y&&!Obstacles[Y*Grid.X+X];
                    if(Ready&&Pixels.Num()==8192){if(P>=0)Connected&=P<I&&Pixels[I].R<=Pixels[P].R+.002f;if(N.X>Grid.X*.7f&&Pixels[I].R>.9f)++Far;}}
                bool Passed=Ready&&Pixels.Num()==8192&&Clear&&Connected&&Far>0;
                UE_LOG(LogTemp,Display,TEXT("VINE_PASSAGE %s clear=%d connected=%d mature_far_nodes=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Clear,Connected,Far);
                if(!Passed)FPlatformMisc::RequestExitWithStatus(false,1);
            }
        }
        if (Clock.Tick / 60. > CaptureTimes[3])
        {
            if(Garden&&Garden->Cinematic)FFileHelper::SaveStringToFile(CinemaFrameTimings,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/cinema-frames-%d.csv"),CaptureScenario)));
            UE_LOG(LogTemp, Display, TEXT("MYCELIUM_CAPTURE_COMPLETE"));
            FPlatformMisc::RequestExit(false);
        }
    }
}
void AMyceliumHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas)
        return;
    AMyceliumDemo *A = nullptr;
    for (TActorIterator<AMyceliumDemo> It(GetWorld()); It; ++It)
    {
        A = *It;
        break;
    }
    if (!A)
        return;
    float W = Canvas->ClipX, H = Canvas->ClipY;
    if(A->Garden&&A->Garden->Cinematic){
        if(A->HideArtHUD)return;
        float K=W/1920.f;FLinearColor Ivory(.74,.77,.66),Muted(.36,.43,.39);
        DrawText(TEXT("U N D E R S T O R Y"),Ivory,64*K,48*K,GEngine->GetLargeFont(),1.25*K);
        DrawText(TEXT("A STUDY IN LIVING LIGHT"),Muted,66*K,84*K,GEngine->GetSmallFont(),.9*K);
        DrawText(FString::Printf(TEXT("%02d  /  %05.2f s  /  %s"),A->Scenario,A->Clock.Tick/60.,A->Paused?TEXT("PAUSED"):TEXT("LIVE")),Ivory,W-280*K,H-57*K,GEngine->GetSmallFont(),K);
        DrawText(TEXT("LMB plant    RMB suppress    1 / 2 / 3 studies    C camera    H hide    SPACE pause    R reset"),Muted,64*K,H-55*K,GEngine->GetSmallFont(),.9*K);
        return;
    }
    float S = W / 1600.f;
    FLinearColor White(.77f, .86f, .83f), Muted(.36f, .50f, .49f), Mint(.25f, .8f, .60f);
    DrawRect(FLinearColor(.002f, .007f, .010f, .92f), 0, 0, W, 112 * S);
    DrawText(TEXT("M Y C E L I U M"), White, 60 * S, 25 * S, GEngine->GetLargeFont(), 1.25 * S);
    DrawText(TEXT("A STUDY IN LIVING LIGHT"), Muted, 62 * S, 69 * S, GEngine->GetSmallFont(), 1.0 * S);
    const TCHAR *Label = A->Scenario == 1   ? TEXT("01 / GERMINATION")
                         : A->Scenario == 2 ? TEXT("02 / DISTURBANCE & RECOVERY")
                                            : TEXT("03 / PASSAGE & EXCLUSION");
    DrawText(Label, Mint, W - 415 * S, 30 * S, GEngine->GetMediumFont(), 1 * S);
    DrawText(FString::Printf(TEXT("%05.2f s   /   %02d seeds   /   %s"), A->Clock.Tick / 60., A->Seeds.Num(),
                             A->Paused ? TEXT("PAUSED") : TEXT("LIVE")),
             Muted, W - 415 * S, 65 * S, GEngine->GetSmallFont(), 1 * S);
    DrawRect(FLinearColor(.002f, .007f, .010f, .95f), 0, H - 98 * S, W, 98 * S);
    DrawText(A->Garden ? TEXT("LMB  Plant (5 roots max)     RMB  Suppress     Arrows  Move inhibitor     A  Toggle inhibitor") : TEXT("LMB  Plant & restart     RMB  Suppress     Arrows  Move inhibitor     A  Toggle inhibitor"), White,
             60 * S, H - 77 * S, GEngine->GetSmallFont(), 1 * S);
    DrawText(TEXT("1 / 2 / 3  Studies     SPACE  Pause     R  Reset     D  Inspect     J  JFA round     V  Grid size"),
             Muted, 60 * S, H - 48 * S, GEngine->GetSmallFont(), 1 * S);
    DrawText(A->ViewName(), Mint, W - 370 * S, H - 48 * S, GEngine->GetSmallFont(), .9 * S);
}

void AMyceliumDemo::AuditCheck(bool Value, const TCHAR *Label)
{
    AuditPassed &= Value;
    AuditReport += FString::Printf(TEXT("%s: %s\n"), Label, Value ? TEXT("PASS") : TEXT("FAIL"));
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_INPUT_ASSERT %s %s"), Label, Value ? TEXT("PASS") : TEXT("FAIL"));
}
float AMyceliumDemo::AuditCoverage()
{
    float Value = -1;
    auto State = RenderState;
    int32 N = Grid.X * Grid.Y, Index = (Grid.Y / 2) * Grid.X + Grid.X / 2;
    ENQUEUE_RENDER_COMMAND(MyceliumAuditReadback)([State, N, Index, &Value](FRHICommandListImmediate &Cmd) {
        FRHIGPUBufferReadback Read(TEXT("Mycelium.IntegrationAudit"));
        {
            FRDGBuilder G(Cmd);
            auto C = G.RegisterExternalBuffer(State->Coverage);
            AddEnqueueCopyPass(G, &Read, C, N * 4);
            G.Execute();
        }
        Cmd.SubmitAndBlockUntilGPUIdle();
        if (Read.IsReady())
        {
            auto Data = static_cast<const float *>(Read.Lock(N * 4));
            Value = Data[Index];
            Read.Unlock();
        }
    });
    FlushRenderingCommands();
    AuditReport += FString::Printf(TEXT("frame=%d coverage=%.6f\n"), Frame, Value);
    return Value;
}
void AMyceliumDemo::AuditFrame()
{
    auto PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
        return;
    auto Key = [&](FKey K, bool Down) {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(K, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f));
    };
    if (Frame == 10)
    {
        PC->ProjectWorldLocationToScreen(FVector::ZeroVector, AuditScreen);
        if(!Garden)AuditScreen = FVector2D(FMath::RoundToInt(AuditScreen.X), FMath::RoundToInt(AuditScreen.Y));
        FVector2D Cell;
        bool Inside = MouseCell(Cell);
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_PROJECTION screen=%.6f,%.6f cell=%.6f,%.6f"), AuditScreen.X,
               AuditScreen.Y, Cell.X, Cell.Y);
        AuditCheck(Inside && FVector2D::Distance(Cell, FVector2D(Grid.X * .5, Grid.Y * .5)) < .01,
                   TEXT("screen/world/cell roundtrip"));
    }
    if (Frame == 30){
        if(Garden)AuditOriginalNodes=Garden->Nodes;
        Key(EKeys::LeftMouseButton, true);
    }
    if (Frame == 32)
        Key(EKeys::LeftMouseButton, false);
    if (Frame == 36){
        AuditCheck(Seeds.Num() == 4, TEXT("left button plants in live actor"));
        if(Garden){bool Stable=Garden->Nodes.Num()>AuditOriginalNodes.Num();for(int I=0;I<AuditOriginalNodes.Num()&&Stable;++I)Stable&=Garden->Nodes[I].Equals(AuditOriginalNodes[I],.0001f);AuditCheck(Stable,TEXT("sowing preserves existing branch topology"));AuditCheck(Clock.Tick>=30&&Seeds.Last().Pad>0,TEXT("new seed keeps simulation time and records birth"));}
    }
    if (Frame == 40)
    {
        AuditScreen = FVector2D(-10000, -10000);
        Key(EKeys::LeftMouseButton, true);
    }
    if (Frame == 42)
        Key(EKeys::LeftMouseButton, false);
    if (Frame == 46)
    {
        AuditCheck(Seeds.Num() == 4, TEXT("outside click rejected without wrapping"));
        PC->ProjectWorldLocationToScreen(FVector::ZeroVector, AuditScreen);
        AuditScreen = FVector2D(FMath::RoundToInt(AuditScreen.X), FMath::RoundToInt(AuditScreen.Y));
    }
    if (Frame == 300){
        AuditCheck(AuditCoverage() > .9f, TEXT("live GPU grown coverage"));if(Garden)AuditVines(0);
    }
    if (Frame == 310)
        Key(EKeys::RightMouseButton, true);
    if (Frame == 450){
        AuditCheck(AuditCoverage() < .1f, TEXT("held right button retreats live GPU state"));if(Garden)AuditVines(1);
    }
    if (Frame == 460)
        Key(EKeys::RightMouseButton, false);
    if (Frame == 610){
        AuditCheck(AuditCoverage() > .9f, TEXT("released right button recovers live GPU state"));if(Garden)AuditVines(2);
    }
    if (Frame == 630)
        Key(EKeys::SpaceBar, true);
    if (Frame == 632)
        Key(EKeys::SpaceBar, false);
    if (Frame == 635)
        AuditPausedTick = Clock.Tick;
    if (Frame == 655)
        AuditCheck(Paused && Clock.Tick == AuditPausedTick, TEXT("pause preserves simulation tick"));
    if (Frame == 660)
        Key(EKeys::SpaceBar, true);
    if (Frame == 662)
        Key(EKeys::SpaceBar, false);
    if (Frame == 670)
        Key(EKeys::R, true);
    if (Frame == 672)
        Key(EKeys::R, false);
    if (Frame == 676)
        AuditCheck(Seeds.Num() == 3 && Clock.Tick < 20, TEXT("reset restores preset and time"));
    if (Frame == 690)
        Key(EKeys::D, true);
    if (Frame == 692)
        Key(EKeys::D, false);
    if (Frame == 696)
        AuditCheck(Mode == 1, TEXT("debug view input"));
    if (Frame == 700)
        Key(EKeys::V, true);
    if (Frame == 702)
        Key(EKeys::V, false);
    if (Frame == 706)
        AuditCheck(Grid == FIntPoint(96, 64), TEXT("live resize reconstructs resources"));
    if (Frame == 710)
        Key(EKeys::V, true);
    if (Frame == 712)
        Key(EKeys::V, false);
    if (Frame == 720)
    {
        AuditCheck(Grid == FIntPoint(192, 128), TEXT("resize restored"));
    }
    if(Garden&&Garden->Cinematic){
        if(Frame==730||Frame==810||Frame==890)Key(EKeys::C,true);
        if(Frame==732||Frame==812||Frame==892)Key(EKeys::C,false);
        if(Frame==795||Frame==875||Frame==955){int Expected=Frame==795?1:Frame==875?2:0;AuditCheck(ArtCamera==Expected&&PC->GetViewTarget()->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),Expected))),TEXT("cinematic camera transition reaches tagged lens"));}
        if(Frame==960||Frame==970)Key(EKeys::H,true);
        if(Frame==962||Frame==972)Key(EKeys::H,false);
        if(Frame==965)AuditCheck(HideArtHUD,TEXT("cinematic HUD hides for clean viewing"));
        if(Frame==976)AuditCheck(!HideArtHUD,TEXT("cinematic HUD returns"));
    }
    if(Frame==(Garden&&Garden->Cinematic?980:720)){
        FFileHelper::SaveStringToFile(AuditReport, *(FPaths::ProjectSavedDir() / TEXT("JFA/input-audit.txt")));
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_INPUT_COMPLETE %s"), AuditPassed ? TEXT("PASS") : TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false, AuditPassed ? 0 : 1);
    }
}

void AMyceliumDemo::AuditVines(int32 Phase)
{
 TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
 bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
 AuditCheck(Ready&&Pixels.Num()==8192,TEXT("plant state actual GPU texture readback"));
 if(!Ready||Pixels.Num()!=8192)return;
 bool Connected=true,Finite=true;float Best=1.e20f;int32 Center=-1;
 for(int I=0;I<Garden->Nodes.Num();++I){auto N=Garden->Nodes[I];int P=int(N.Z);float A=Pixels[I].R;
 Finite&=FMath::IsFinite(A)&&A>=0&&A<=1;
 if(P>=0)Connected&=P<I&&A<=Pixels[P].R+.002f;
 float D=FMath::Square(N.X-Grid.X*.5f)+FMath::Square(N.Y-Grid.Y*.5f);if(D<Best){Best=D;Center=I;}}
 AuditCheck(Finite,TEXT("plant state finite bounded"));AuditCheck(Connected,TEXT("visible vine ancestry remains connected"));
 AuditCheck(Garden->GeneratedLeaves==Garden->LeafTransforms.Num()&&Garden->GeneratedLeaves>0,TEXT("PCG spawned exact leaf instance count"));
 float V=Center>=0?Pixels[Center].R:-1;AuditReport+=FString::Printf(TEXT("plant phase=%d center_node=%d alive=%.6f leaves=%d nodes=%d\n"),Phase,Center,V,Garden->GeneratedLeaves,Garden->Nodes.Num());
 AuditCheck(Phase==1?V<.1f:V>.9f,Phase==1?TEXT("plant attachment retreats"):TEXT("plant attachment grown or recovered"));
}
