#include "TextureResource.h"
#include "Engine/StaticMesh.h"
#include "MyceliumDemo.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Framework/Application/SlateApplication.h"
#include "VineGarden.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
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
    RecoveryAudit = FParse::Param(FCommandLine::Get(), TEXT("JFARecoveryAudit"));
    FParse::Value(FCommandLine::Get(),TEXT("JFARootAudit="),RootAudit);
    SurfaceAudit=FParse::Param(FCommandLine::Get(),TEXT("JFASurfaceAudit"));
    InputAudit = RootAudit>0 || SurfaceAudit || RecoveryAudit || FParse::Param(FCommandLine::Get(), TEXT("JFAInputAudit"));
    FParse::Value(FCommandLine::Get(), TEXT("JFACapture="), CaptureScenario);
    int32 RandomSeed = InputAudit || CaptureScenario ? 1729 : int32(FPlatformTime::Cycles());
    FParse::Value(FCommandLine::Get(), TEXT("JFARecoverySeed="), RandomSeed);
    RecoveryRandom.Initialize(RandomSeed);
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_RECOVERY_SEED %d"), RandomSeed);
    CaptureScenario = FMath::Clamp(CaptureScenario, 0, 3);
    for(TActorIterator<AVineGarden> It(GetWorld());It;++It){Garden=*It;break;}
    if(Garden){PlantState=NewObject<UTextureRenderTarget2D>(this);PlantState->bCanCreateUAV=true;PlantState->RenderTargetFormat=RTF_RGBA16f;PlantState->InitAutoFormat(8192,8);PlantState->UpdateResourceImmediate(true);Garden->BindState(PlantState);Surface->SetVisibility(false);}
    if(Garden&&Garden->Cinematic){if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable"))){PreviousVirtualShadows=C->GetInt();C->SetWithCurrentPriority(1);UE_LOG(LogTemp,Display,TEXT("CINEMA_VSM %d"),C->GetInt());}}
    if(Garden&&Garden->SurfaceGrowth)Grid=FIntPoint(128,96);
    RootLimit = Garden ? 5 : 32;
    CreateRootControls();
    ResetField(CaptureScenario ? CaptureScenario : 1);
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_BEGIN scenario=%d grid=%dx%d material=%s"), Scenario, Grid.X, Grid.Y,
           *GetNameSafe(SurfaceMaterial));
}
void AMyceliumDemo::EndPlay(const EEndPlayReason::Type Reason)
{
    if(RootControls.IsValid() && GEngine && GEngine->GameViewport)GEngine->GameViewport->RemoveViewportWidgetContent(RootControls.ToSharedRef());
    RootControls.Reset(); RootLimitInput.Reset();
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
    Recovery.Init(FVector4f(0, 0, 0, 0), Grid.X * Grid.Y);
    RecoveryDirty = true;
    BrushDown = PreviousBrushValid = false;
    RootLimitUntil = 0;
    Agent = FVector2D(Grid.X * .5, Grid.Y * .5);
    AgentActive = false;
    ArrivalIterations = JFA::BuildScene(Grid, Scenario, Seeds, Obstacles);
    if(Garden&&Garden->SurfaceGrowth){Garden->SurfaceAtlas.Build(Grid);JFA::BuildSurfaceScene(Garden->SurfaceAtlas,Scenario,Seeds,Obstacles);Garden->BuildSurfaceSupport();ArrivalIterations=Garden->SurfaceAtlas.IterationBound(Obstacles,Seeds,Grid.X/192.f*.4f);}
    NextSeedId=Seeds.Num();
    if(Garden&&!Garden->SurfaceGrowth&&Scenario!=3){for(int Y=0;Y<Grid.Y;++Y)for(int X=0;X<Grid.X;++X){float U=float(X)/Grid.X,V=float(Y)/Grid.Y;Obstacles[Y*Grid.X+X]=(U>.44&&U<.51&&V>.62&&V<.71)||(U>.77&&U<.82&&V>.49&&V<.56);}ArrivalIterations=JFA::ArrivalIterationBound(Grid,Obstacles);}
    Dirty = true;
    PreserveCoverage = false;
    PartialDirty = true;
    if(Garden)Garden->Rebuild(Grid,Seeds,Obstacles);
    if(Garden&&Garden->Cinematic&&Frame>2){ArtCamera=Garden->SurfaceGrowth?0:Scenario==3?2:0;for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),ArtCamera)))){GetWorld()->GetFirstPlayerController()->SetViewTargetWithBlend(*It,.8f);break;}}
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
    if(Garden&&Garden->SurfaceGrowth){JFA::FSurfaceHit Hit;if(!Garden->SurfaceAtlas.Raycast(O,D,Hit))return false;Cell=FVector2D(Hit.Cell%Grid.X+.5,Hit.Cell/Grid.X+.5);return true;}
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
int32 AMyceliumDemo::ActiveRoots() const
{
    int32 Count=0;
    for(const auto& Seed:Seeds)if(Recovery.IsValidIndex(Seed.Y*Grid.X+Seed.X) && Recovery[Seed.Y*Grid.X+Seed.X].X<=0)++Count;
    return Count;
}
bool AMyceliumDemo::SetRootLimitText(const FString& Text)
{
    FString Value=Text.TrimStartAndEnd();
    int32 Parsed=0;
    bool Digits=!Value.IsEmpty(); for(TCHAR C:Value)Digits &= C>=TEXT('0') && C<=TEXT('9');
    if(!Digits || !LexTryParseString(Parsed,*Value) || Parsed<1 || Parsed>32)return false;
    RootLimit=Parsed; RootLimitUntil=0;
    if(RootLimitInput.IsValid())RootLimitInput->SetText(FText::AsNumber(RootLimit));
    UE_LOG(LogTemp,Display,TEXT("MYCELIUM_ROOT_CAPACITY limit=%d active=%d"),RootLimit,ActiveRoots());
    return true;
}
void AMyceliumDemo::CreateRootControls()
{
    if(!GEngine || !GEngine->GameViewport)return;
    RootControls=SNew(SOverlay)
    .Visibility_Lambda([this]{return HideArtHUD || CaptureScenario ? EVisibility::Collapsed : EVisibility::SelfHitTestInvisible;})
    +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(24,110,24,0)
    [SNew(SBorder).Padding(12).BorderBackgroundColor(FLinearColor(.015f,.025f,.02f,.85f))
        [SNew(SHorizontalBox)
        +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,12,0)
        [SNew(STextBlock).Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("ROOTS  %d  /  LIMIT"),ActiveRoots()));})]
        +SHorizontalBox::Slot().AutoWidth()
        [SAssignNew(RootLimitInput,SEditableTextBox).MinDesiredWidth(60).Text(FText::AsNumber(RootLimit))
            .SelectAllTextWhenFocused(true).ClearKeyboardFocusOnCommit(true)
            .ToolTipText(FText::FromString(TEXT("Enter a whole number from 1 to 32. Existing plants are kept when lowering the limit.")))
            .OnTextCommitted_Lambda([this](const FText& Text,ETextCommit::Type Commit){
                if(Commit!=ETextCommit::OnCleared)SetRootLimitText(Text.ToString());
                RootLimitInput->SetText(FText::AsNumber(RootLimit));
                if(Commit==ETextCommit::OnEnter)FSlateApplication::Get().SetAllUserFocusToGameViewport();
            })]
        ]
    ];
    GEngine->GameViewport->AddViewportWidgetContent(RootControls.ToSharedRef(),20);
}
float AMyceliumDemo::RecoveryNoise(int32 X, int32 Y) const
{
    // Coherent 4-cell patches avoid a flickering per-pixel random pattern.
    auto Hash = [this](int32 A, int32 B) {
        uint32 H = uint32(A)*0x8da6b343u ^ uint32(B)*0xd8163841u ^ StrokeSeed;
        H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16;
        return float(H & 0xffffffu)/16777215.f;
    };
    float Scale = 4.f * Grid.X/192.f, U=X/Scale, V=Y/Scale;
    int32 A=FMath::FloorToInt(U), B=FMath::FloorToInt(V);
    U-=A; V-=B; U=U*U*(3-2*U); V=V*V*(3-2*V);
    return FMath::Lerp(FMath::Lerp(Hash(A,B),Hash(A+1,B),U),FMath::Lerp(Hash(A,B+1),Hash(A+1,B+1),U),V);
}
void AMyceliumDemo::PaintRemoval(FVector2D Cell)
{
    if(Garden&&Garden->SurfaceGrowth)
    {
        const auto& A=Garden->SurfaceAtlas;
        const int Target=int(Cell.Y)*Grid.X+int(Cell.X);
        TArray<int32> Stroke;Stroke.Add(Target);
        if(PreviousBrushValid)
        {
            int Start=int(PreviousBrush.Y)*Grid.X+int(PreviousBrush.X);
            auto D=JFA::SurfaceEditDistances(A,Start,Obstacles);
            int I=Target;
            // Walk a shortest editing path; disconnected atlas islands never receive a sweep.
            while(I!=Start&&D[I]<MAX_flt)
            {
                int Best=-1;float Cost=MAX_flt;
                for(int K=0;K<8;++K){auto L=A.Links[I*8+K];if(L.Target>=0&&D[L.Target]<D[I]&&D[L.Target]+L.Cost<Cost){Best=L.Target;Cost=D[Best]+L.Cost;}}
                if(Best<0)break;I=Best;Stroke.Add(I);
            }
        }
        const float Radius=90.f/A.WorldUnitsPerCell,Time=Clock.Tick/60.f;
        for(int Center:Stroke)
        {
            auto D=JFA::SurfaceEditDistances(A,Center,Obstacles,Radius);
            for(int I=0;I<D.Num();++I)if(D[I]<=Radius)
            {
                int X=I%Grid.X,Y=I/Grid.X;
                Recovery[I]=FVector4f(KeepCleared?1:0,Time+.05f+.4f*RecoveryNoise(X,Y),2.6f+2.2f*RecoveryNoise(X+71,Y+39),0);
            }
        }
        RecoveryDirty=true;PreviousBrush=Cell;PreviousBrushValid=true;
        if(ActiveRoots()<RootLimit)RootLimitUntil=0;
        return;
    }

    const float Radius=Grid.X*.12f, Time=Clock.Tick/60.f;
    const FVector2D Start=PreviousBrushValid?PreviousBrush:Cell, Segment=Cell-Start;
    const double Length2=Segment.SizeSquared();
    const int32 MinX=FMath::Max(0,FMath::FloorToInt(FMath::Min(Start.X,Cell.X)-Radius));
    const int32 MaxX=FMath::Min(Grid.X-1,FMath::CeilToInt(FMath::Max(Start.X,Cell.X)+Radius));
    const int32 MinY=FMath::Max(0,FMath::FloorToInt(FMath::Min(Start.Y,Cell.Y)-Radius));
    const int32 MaxY=FMath::Min(Grid.Y-1,FMath::CeilToInt(FMath::Max(Start.Y,Cell.Y)+Radius));
    for(int32 Y=MinY;Y<=MaxY;++Y)for(int32 X=MinX;X<=MaxX;++X)
    {
        int32 I=Y*Grid.X+X; if(Obstacles[I])continue;
        FVector2D P(X,Y); double T=Length2>0?FMath::Clamp(FVector2D::DotProduct(P-Start,Segment)/Length2,0.,1.):0;
        if(FVector2D::DistSquared(P,Start+Segment*T)>Radius*Radius)continue;
        float Noise=RecoveryNoise(X,Y);
        Recovery[I]=FVector4f(KeepCleared?1:0,Time+.05f+.4f*Noise,2.6f+2.2f*RecoveryNoise(X+71,Y+39),0);
    }
    RecoveryDirty=true; PreviousBrush=Cell; PreviousBrushValid=true;
    if(ActiveRoots()<RootLimit)RootLimitUntil=0;
}
void AMyceliumDemo::ToggleRecovery()
{
    KeepCleared=!KeepCleared;
    if(!KeepCleared)
    {
        StrokeSeed=RecoveryRandom.GetUnsignedInt();
        for(int32 I=0;I<Recovery.Num();++I)if(Recovery[I].X>0)
        {
            int32 X=I%Grid.X,Y=I/Grid.X;
            Recovery[I]=FVector4f(0,Clock.Tick/60.f+.05f+.4f*RecoveryNoise(X,Y),2.6f+2.2f*RecoveryNoise(X+71,Y+39),0);
        }
        RecoveryDirty=true;
    }
    UE_LOG(LogTemp,Display,TEXT("MYCELIUM_RECOVERY_MODE %s"),KeepCleared?TEXT("KEEP_CLEARED"):TEXT("AUTO_ORGANIC"));
}
void AMyceliumDemo::ReplantCleared(FIntPoint Cell)
{
    if(Garden&&Garden->SurfaceGrowth)
    {
        StrokeSeed=RecoveryRandom.GetUnsignedInt();
        auto D=JFA::SurfaceEditDistances(Garden->SurfaceAtlas,Cell.Y*Grid.X+Cell.X,Obstacles,MAX_flt,&Recovery);
        int Count=0;for(int I=0;I<D.Num();++I)if(D[I]<MAX_flt)
        {
            ++Count;int X=I%Grid.X,Y=I/Grid.X;
            Recovery[I]=FVector4f(0,Clock.Tick/60.f+D[I]/(24.f*Grid.X/192.f)+.15f*RecoveryNoise(X,Y),2.6f+2.2f*RecoveryNoise(X+71,Y+39),0);
        }
        RecoveryDirty=true;UE_LOG(LogTemp,Display,TEXT("SURFACE_REPLANT cells=%d"),Count);return;
    }

    // Unlock only the clicked connected paint region. Other cleared islands stay empty.
    StrokeSeed=RecoveryRandom.GetUnsignedInt();
    TArray<FIntPoint> Queue; TArray<int32> Distance;
    Distance.Init(-1,Grid.X*Grid.Y); Queue.Add(Cell); Distance[Cell.Y*Grid.X+Cell.X]=0;
    const FIntPoint Offsets[]={FIntPoint(1,0),FIntPoint(-1,0),FIntPoint(0,1),FIntPoint(0,-1)};
    for(int32 Head=0;Head<Queue.Num();++Head)
    {
        FIntPoint P=Queue[Head]; int32 I=P.Y*Grid.X+P.X;
        float Birth=Clock.Tick/60.f+Distance[I]/(24.f*Grid.X/192.f);
        Recovery[I]=FVector4f(0,Birth+.15f*RecoveryNoise(P.X,P.Y),2.6f+2.2f*RecoveryNoise(P.X+71,P.Y+39),0);
        for(FIntPoint Offset:Offsets)
        {
            FIntPoint Q=P+Offset; if(Q.X<0||Q.Y<0||Q.X>=Grid.X||Q.Y>=Grid.Y)continue;
            int32 J=Q.Y*Grid.X+Q.X;
            if(Distance[J]<0&&!Obstacles[J]&&Recovery[J].X>0){Distance[J]=Distance[I]+1;Queue.Add(Q);}
        }
    }
    RecoveryDirty=true;
    UE_LOG(LogTemp,Display,TEXT("MYCELIUM_REPLANT cleared_cells=%d stroke=%u"),Queue.Num(),StrokeSeed);
}
void AMyceliumDemo::Submit(int32 Steps, FVector4f Inhibitor)
{
    FMyceliumFrame F;
    F.Grid = Grid;
    F.Steps = Steps;
    F.EndTick = Clock.Tick;
    F.Mode = Mode;
    F.Round = IntermediateRound;
    F.SurfaceMode=Garden&&Garden->SurfaceGrowth;
    if(F.SurfaceMode&&Dirty){ArrivalIterations=Garden->SurfaceAtlas.IterationBound(Obstacles,Seeds,Grid.X/192.f*.4f);F.SurfaceLinks=Garden->SurfaceAtlas.Links;}
    F.IterationBound = ArrivalIterations;
    F.Dirty = Dirty;
    F.PartialDirty = PartialDirty;
    F.Inhibitor = Inhibitor;
    F.RecoveryDirty = RecoveryDirty;
    if(RecoveryDirty) F.Recovery = Recovery;
    RecoveryDirty = false;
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
    if(Frame==2&&Garden&&Garden->Cinematic){int32 Requested=Garden->SurfaceGrowth?0:Scenario==3?2:0;FParse::Value(FCommandLine::Get(),TEXT("JFACamera="),Requested);if(Requested>0&&Requested<3){ArtCamera=Requested;for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(FName(*FString::Printf(TEXT("CinemaCamera%d"),ArtCamera)))){GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);break;}}}
    if (InputAudit)
        AuditFrame();
    auto PC = GetWorld()->GetFirstPlayerController();
    if (!PC)
        return;
    const bool EditingLimit=RootLimitInput.IsValid() && RootLimitInput->HasKeyboardFocus();
    if(!EditingLimit){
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
    if (PC->WasInputKeyJustPressed(EKeys::B))
        ToggleRecovery();
    if (PC->WasInputKeyJustPressed(EKeys::R))
        ResetField(Scenario);
    if (PC->WasInputKeyJustPressed(EKeys::V))
    {
        Grid = Garden&&Garden->SurfaceGrowth ? (Grid.X==128?FIntPoint(96,64):FIntPoint(128,96)) : (Grid.X == 192 ? FIntPoint(96, 64) : FIntPoint(192, 128));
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
    } // Numeric entry must not trigger study/reset keyboard shortcuts.
    if(Garden){Surface->SetVisibility(Mode!=0);Garden->SetActorHiddenInGame(Mode!=0);}
    FVector2D Cell;
    bool Inside = MouseCell(Cell) && !EditingLimit && !(RootLimitInput.IsValid() && RootLimitInput->IsHovered());
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && Inside &&
        !Obstacles[int32(Cell.Y) * Grid.X + int32(Cell.X)])
    {
        const bool Cleared = Recovery[int32(Cell.Y)*Grid.X+int32(Cell.X)].X > 0;
        if(ActiveRoots() < RootLimit)
        {
            // Held roots no longer occupy capacity. Retain them until a new sow so switching
            // back to AUTO can recover the old plant; prune before unlocking a painted island.
            Seeds.RemoveAll([this](const JFA::FSeed& Seed){return Recovery[Seed.Y*Grid.X+Seed.X].X>0;});
            Seeds.Add({int32(Cell.X), int32(Cell.Y), NextSeedId++, Garden ? int32(Clock.Tick) : 0});
            if(Cleared) ReplantCleared(FIntPoint(int32(Cell.X), int32(Cell.Y)));
            if(Garden){PreserveCoverage=true;Garden->Rebuild(Grid,Seeds,Obstacles);}
            else if(!Cleared)
            {
                // The planar exhibit restarts growth on planting, but held holes must survive.
                const float PreviousTime=Clock.Tick/60.f;
                Clock.Reset();
                for(FVector4f& Edit:Recovery)if(Edit.Z>0)Edit.Y-=PreviousTime;
                RecoveryDirty=true;
            }
            else PreserveCoverage=true;
            Dirty = true;
            UE_LOG(LogTemp, Display, TEXT("MYCELIUM_SOW %d %d seeds=%d"), int32(Cell.X), int32(Cell.Y), Seeds.Num());
        }
        else
        {
            RootLimitUntil = Clock.Tick/60.f + 3;
            UE_LOG(LogTemp, Display, TEXT("MYCELIUM_ROOT_LIMIT active=%d limit=%d; clear a root or raise limit"), ActiveRoots(), RootLimit);
        }
    }
    if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton))
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_RMB inside=%d"), Inside);
    if (PC->WasInputKeyJustPressed(EKeys::F9))
    {
        FString Shot = FPaths::ProjectSavedDir() / FString::Printf(TEXT("JFA/interactive-%d.png"), Frame);
        FScreenshotRequest::RequestScreenshot(Shot, true, false);
    }
    FVector4f Inhibitor(-100, -100, 0, 0);
    const bool RightDown = PC->IsInputKeyDown(EKeys::RightMouseButton);
    if(RightDown && !BrushDown) StrokeSeed = RecoveryRandom.GetUnsignedInt();
    if(Inside && RightDown && !Paused)
    {
        PaintRemoval(Cell);
        if(!(Garden&&Garden->SurfaceGrowth))Inhibitor = FVector4f(Cell.X, Cell.Y, Grid.X * .12, 1);
    }
    else PreviousBrushValid = false;
    BrushDown = RightDown;
    FVector2D Move(PC->IsInputKeyDown(EKeys::Right) - PC->IsInputKeyDown(EKeys::Left),
                   PC->IsInputKeyDown(EKeys::Up) - PC->IsInputKeyDown(EKeys::Down));
    if (!EditingLimit && !Move.IsNearlyZero())
    {
        AgentActive = true;
        Agent += Move * DeltaSeconds * Grid.X * .22;
        Agent.X = FMath::Clamp(Agent.X, 0., double(Grid.X - 1));
        Agent.Y = FMath::Clamp(Agent.Y, 0., double(Grid.Y - 1));
    }
    if (!EditingLimit && PC->WasInputKeyJustPressed(EKeys::A))
    {
        AgentActive = !AgentActive;
        UE_LOG(LogTemp, Display, TEXT("MYCELIUM_AGENT %d"), AgentActive);
    }
    if (AgentActive)
        Inhibitor = FVector4f(Agent.X, Agent.Y, Grid.X * .09, 1);
    double T = Clock.Tick / 60.;
    if (Scenario == 2 && T >= 5 && T < 8)
        Inhibitor = Garden&&Garden->SurfaceGrowth ? FVector4f(Grid.X*.25,Grid.Y*.62,Grid.X*.30,1) : FVector4f(Grid.X * .5, Grid.Y * .5, Grid.X * .30, 1);
    if(Garden&&Garden->SurfaceGrowth&&Inhibitor.W>0){PreviousBrushValid=false;PaintRemoval(FVector2D(Inhibitor.X,Inhibitor.Y));PreviousBrushValid=false;Inhibitor=FVector4f(-100,-100,0,0);}
    int32 Steps = Clock.Advance((CaptureScenario || InputAudit) ? 1. / 60. : DeltaSeconds, Paused, 8);
    Submit(Steps, Inhibitor);
    if(CaptureScenario&&Garden&&Garden->Cinematic)CinemaFrameTimings+=FString::Printf(TEXT("%d,%.6f,%.6f\n"),Frame,DeltaSeconds*1000.,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    if (CaptureScenario)
    {
        const double Times[3][4] = {{1, 3, 8, 9}, {4.9, 7.9, 11, 12}, {1, 4, 10, 11}};
        const double ArtPassage[4]={1,7,16,17};
        const double SurfaceTimes[3][4]={{1,4,12,13},{4.9,7.9,13,14},{1,7,18,19}};
        const double* CaptureTimes=(Garden&&Garden->SurfaceGrowth)?SurfaceTimes[CaptureScenario-1]:(Garden&&CaptureScenario==3)?ArtPassage:Times[CaptureScenario-1];
        if (CaptureIndex < 3 && Clock.Tick / 60. >= CaptureTimes[CaptureIndex])
        {
            FString Name = FPaths::ProjectSavedDir() /
                           FString::Printf(TEXT("JFA/%sscenario-%d-%d.png"), Garden ? (Garden->SurfaceGrowth?TEXT("surface-"):Garden->Cinematic?TEXT("cinema-"):TEXT("art-")) : TEXT(""), CaptureScenario, CaptureIndex);
            IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
            FScreenshotRequest::RequestScreenshot(Name, true, false);
            UE_LOG(LogTemp, Display, TEXT("MYCELIUM_CAPTURE %s tick=%llu"), *Name, Clock.Tick);
            ++CaptureIndex;
            if(Garden&&CaptureScenario==3&&CaptureIndex==3){
                TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
                bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
                bool Clear=true,Connected=true;int Far=0;
                for(int I=0;I<Garden->Nodes.Num();++I){auto N=Garden->Nodes[I];int X=int(N.X),Y=int(N.Y),P=int(N.Z);Clear&=X>=0&&Y>=0&&X<Grid.X&&Y<Grid.Y&&!Obstacles[Y*Grid.X+X];
                    if(Ready&&Pixels.Num()==65536){if(P>=0)Connected&=P<I&&Pixels[I].R<=Pixels[P].R+.002f;if(N.X>Grid.X*.7f&&Pixels[I].R>.9f)++Far;}}
                bool Passed=Ready&&Pixels.Num()==65536&&Clear&&Connected&&Far>0;
                UE_LOG(LogTemp,Display,TEXT("VINE_PASSAGE %s clear=%d connected=%d mature_far_nodes=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Clear,Connected,Far);
                if(!Passed)FPlatformMisc::RequestExitWithStatus(false,1);
            }
        }
        if (Clock.Tick / 60. > CaptureTimes[3])
        {
            if(Garden&&Garden->Cinematic)FFileHelper::SaveStringToFile(CinemaFrameTimings,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/%sframes-%d.csv"),Garden->SurfaceGrowth?TEXT("surface-"):TEXT("cinema-"),CaptureScenario)));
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
        float K=W/1920.f;FLinearColor Ivory(.74f,.77f,.66f),Muted(.36f,.43f,.39f);
        DrawText(A->Garden->SurfaceGrowth?TEXT("S Y L V A  /  A S C E N T"):TEXT("U N D E R S T O R Y"),Ivory,64*K,48*K,GEngine->GetLargeFont(),1.25*K);
        DrawText(TEXT("A STUDY IN LIVING LIGHT"),Muted,66*K,84*K,GEngine->GetSmallFont(),.9*K);
        DrawText(FString::Printf(TEXT("%02d  /  %05.2f s  /  %s"),A->Scenario,A->Clock.Tick/60.,A->Paused?TEXT("PAUSED"):TEXT("LIVE")),Ivory,W-280*K,H-57*K,GEngine->GetSmallFont(),K);
        DrawText(TEXT("LMB plant    RMB remove    B recovery mode    1 / 2 / 3 studies    C camera    H hide    SPACE pause    R reset"),Muted,64*K,H-55*K,GEngine->GetSmallFont(),.9*K);
        DrawText(A->AtRootLimit()?TEXT("ROOT LIMIT  /  CLEAR A ROOT OR RAISE LIMIT"):A->KeepCleared?TEXT("KEEP CLEARED  /  LMB TO REPLANT"):TEXT("AUTO RECOVER  /  ORGANIC VARIATION"),Ivory,64*K,H-83*K,GEngine->GetSmallFont(),.9*K);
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
    DrawText(A->Garden ? TEXT("LMB Plant    RMB Remove    B Recovery mode    Arrows Move inhibitor    A Toggle") : TEXT("LMB Plant & restart    RMB Remove    B Recovery mode    Arrows Move inhibitor    A Toggle"), White,
             60 * S, H - 77 * S, GEngine->GetSmallFont(), 1 * S);
    DrawText(TEXT("1 / 2 / 3  Studies     SPACE  Pause     R  Reset     D  Inspect     J  JFA round     V  Grid size"),
             Muted, 60 * S, H - 48 * S, GEngine->GetSmallFont(), 1 * S);
    DrawText(A->Mode!=0?A->ViewName():A->AtRootLimit()?FString(TEXT("ROOT LIMIT / CLEAR OR RAISE")):A->KeepCleared?FString(TEXT("KEEP CLEARED / LMB REPLANT")):FString(TEXT("AUTO / ORGANIC RECOVERY")), Mint, W - 370 * S, H - 48 * S, GEngine->GetSmallFont(), .9 * S);
}

void AMyceliumDemo::AuditCheck(bool Value, const TCHAR *Label)
{
    AuditPassed &= Value;
    AuditReport += FString::Printf(TEXT("%s: %s\n"), Label, Value ? TEXT("PASS") : TEXT("FAIL"));
    UE_LOG(LogTemp, Display, TEXT("MYCELIUM_INPUT_ASSERT %s %s"), Label, Value ? TEXT("PASS") : TEXT("FAIL"));
}
float AMyceliumDemo::AuditCoverage(FIntPoint Cell)
{
    float Value = -1;
    auto State = RenderState;
    if(Cell.X<0) Cell=FIntPoint(Grid.X/2,Grid.Y/2);
    int32 N = Grid.X * Grid.Y, Index = Cell.Y * Grid.X + Cell.X;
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
    if(RootAudit){AuditRootFrame();return;}
    if(SurfaceAudit){AuditSurfaceFrame();return;}
    if(RecoveryAudit){AuditRecoveryFrame();return;}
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

void AMyceliumDemo::AuditRecoveryFrame()
{
    auto PC=GetWorld()->GetFirstPlayerController(); if(!PC)return;
    auto Key=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    auto Point=[&](float U){PC->ProjectWorldLocationToScreen(FVector((U-.5f)*1200,0,0),AuditScreen);};
    auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/recovery-%s.png"),Name),true,false);};
    if(Frame==10)Point(.5f);
    if(Frame==30||Frame==760)Key(EKeys::LeftMouseButton,true);
    if(Frame==32||Frame==762)Key(EKeys::LeftMouseButton,false);
    if(Frame==300){AuditCheck(AuditCoverage()>.9f,TEXT("recovery fixture mature before editing"));Shot(TEXT("before"));}
    if(Frame==310||Frame==920||Frame==1500||Frame==1700)Key(EKeys::B,true);
    if(Frame==312||Frame==922||Frame==1502||Frame==1702)Key(EKeys::B,false);
    if(Frame==316)AuditCheck(KeepCleared,TEXT("B selects persistent removal"));
    if(Frame==320||Frame==470||Frame==930||Frame==1220||Frame==1510)Key(EKeys::RightMouseButton,true);
    if(Frame==440){AuditCheck(AuditCoverage()<.01f,TEXT("persistent brush retreats GPU coverage"));Shot(TEXT("removed"));}
    if(Frame==450||Frame==600||Frame==1050||Frame==1340||Frame==1640)Key(EKeys::RightMouseButton,false);
    if(Frame==460)Point(.85f);
    if(Frame==750)
    {
        AuditCheck(AuditCoverage()<.001f,TEXT("released persistent region stays empty for five seconds"));
        AuditCheck(AuditCoverage(FIntPoint(163,64))<.001f,TEXT("separate cleared island stays empty"));
        AuditCheck(AuditCoverage(FIntPoint(32,32))>.9f,TEXT("removal leaves outside mature coverage intact"));
        Point(.5f); Shot(TEXT("held"));
    }
    if(Frame==764)
    {
        AuditCheck(Seeds.Num()==4&&ActiveRoots()==4,TEXT("left button replaces held root and reclaims its capacity"));
        AuditCheck(AuditCoverage()<.1f,TEXT("replant starts small instead of restoring instantly"));
        AuditCheck(Recovery[64*Grid.X+163].X>0,TEXT("replant does not unlock disconnected cleared island"));
        AuditCheck(Recovery[64*Grid.X+114].Y>Recovery[64*Grid.X+96].Y+.5f,TEXT("replant schedules outward growth from clicked cell"));
    }
    if(Frame==820)Shot(TEXT("replant-young"));
    if(Frame==900)
    {
        AuditCheck(AuditCoverage()>.9f,TEXT("replanted center regrows on real GPU"));
        AuditCheck(AuditCoverage(FIntPoint(163,64))<.001f,TEXT("other island still empty after replant matures"));
        if(Garden)AuditVines(2); Shot(TEXT("replant-mature"));
    }
    if(Frame==904&&Garden)SetRootLimitText(TEXT("4"));
    if(Frame==905&&Garden){Point(.85f);Key(EKeys::LeftMouseButton,true);}
    if(Frame==907&&Garden)Key(EKeys::LeftMouseButton,false);
    if(Frame==915&&Garden){AuditCheck(Seeds.Num()==4&&AtRootLimit()&&Recovery[64*Grid.X+163].X>0,TEXT("root limit gives feedback without unlocking unplanted island"));Point(.5f);}
    if(Frame==918)SetRootLimitText(TEXT("5"));
    if(Frame==924)AuditCheck(!KeepCleared,TEXT("B returns to automatic recovery"));
    if(Frame==1100||Frame==1390)
    {
        TArray<float> Samples;
        for(int32 X=88;X<=104;X+=4)Samples.Add(AuditCoverage(FIntPoint(X,64)));
        if(Frame==1100){FirstRecoverySamples=Samples;Shot(TEXT("organic-a"));}
        else
        {
            float Difference=0,Min=1,Max=0;
            for(int32 I=0;I<Samples.Num();++I){Difference+=FMath::Abs(Samples[I]-FirstRecoverySamples[I]);Min=FMath::Min(Min,Samples[I]);Max=FMath::Max(Max,Samples[I]);}
            AuditReport+=FString::Printf(TEXT("organic_gpu_sample_difference=%.6f spatial_range=%.6f\n"),Difference,Max-Min);
            AuditCheck(Difference>.01f,TEXT("successive removal strokes produce different GPU recovery"));
            AuditCheck(Max-Min>.01f,TEXT("organic recovery has spatial timing variation"));Shot(TEXT("organic-b"));
        }
    }
    if(Frame==1200||Frame==1490)AuditCheck(AuditCoverage()>.9f,TEXT("organic auto recovery still reaches maturity"));
    if(Frame==1680){AuditCheck(AuditCoverage()<.001f,TEXT("hold mode works again after automatic recovery"));Shot(TEXT("held-again"));}
    if(Frame==1870)AuditCheck(AuditCoverage()>.9f,TEXT("switching to auto releases previously held region"));
    if(Frame==1880)Key(EKeys::B,true);
    if(Frame==1882)Key(EKeys::B,false);
    if(Frame==1890)Key(EKeys::R,true);
    if(Frame==1892)Key(EKeys::R,false);
    if(Frame==1896)
    {
        bool Clean=true;for(auto V:Recovery)Clean&=V.Equals(FVector4f(0,0,0,0));
        AuditCheck(Clean&&Seeds.Num()==3&&Clock.Tick<20&&KeepCleared,TEXT("reset clears edits and seeds while retaining selected mode"));
        Key(EKeys::SpaceBar,true);
    }
    if(Frame==1898)Key(EKeys::SpaceBar,false);
    if(Frame==1900){AuditPausedTick=Clock.Tick;Key(EKeys::RightMouseButton,true);}
    if(Frame==1930)
    {
        bool Clean=true;for(auto V:Recovery)Clean&=V.Equals(FVector4f(0,0,0,0));
        AuditCheck(Paused&&Clock.Tick==AuditPausedTick&&Clean,TEXT("paused right brush does not alter edit state"));
        Key(EKeys::RightMouseButton,false);
        Key(EKeys::SpaceBar,true);
    }
    if(Frame==1932)Key(EKeys::SpaceBar,false);
    if(Frame==1940){Point(.5f);Key(EKeys::RightMouseButton,true);}
    if(Frame==1950)Key(EKeys::RightMouseButton,false);
    if(Frame==1960){Point(.1f);Key(EKeys::LeftMouseButton,true);}
    if(Frame==1962)Key(EKeys::LeftMouseButton,false);
    if(Frame==1968)AuditCheck(Seeds.Num()==4&&Recovery[64*Grid.X+96].X>0,TEXT("planting outside a cleared island preserves its hold"));
    // The user regression: fill to the cap, erase roots, then plant again without reset.
    if(Frame==1980)
    {
        ResetField(3); KeepCleared=true;
        AuditCheck(SetRootLimitText(TEXT("5")),TEXT("runtime root limit accepts integer"));
        AuditCheck(!SetRootLimitText(TEXT("0"))&&!SetRootLimitText(TEXT("33"))&&!SetRootLimitText(TEXT("1.5"))&&!SetRootLimitText(TEXT("abc"))&&RootLimit==5,TEXT("runtime limit rejects invalid or out-of-range input"));
        PC->ProjectWorldLocationToScreen(FVector((float(Seeds[0].X)/Grid.X-.5f)*1200,(float(Seeds[0].Y)/Grid.Y-.5f)*800,0),AuditScreen);
    }
    if(Frame>=1981)PC->ProjectWorldLocationToScreen(FVector((float(Seeds[0].X)+.5f)/Grid.X*1200-600,(float(Seeds[0].Y)+.5f)/Grid.Y*800-400,0),AuditScreen);
    if(Frame==1990||Frame==2000||Frame==2010||Frame==2020||Frame==2030)Key(EKeys::LeftMouseButton,true);
    if(Frame==1992||Frame==2002||Frame==2012||Frame==2022||Frame==2032)Key(EKeys::LeftMouseButton,false);
    if(Frame==2040)
    {
        AuditCheck(ActiveRoots()==5&&AtRootLimit(),TEXT("five roots fill the configured cap and reject sixth"));
        AuditCycleRootId=NextSeedId;
        AuditCheck(SetRootLimitText(TEXT("2"))&&Seeds.Num()==5,TEXT("lowering limit preserves every existing root"));
        Key(EKeys::RightMouseButton,true);
    }
    if(Frame==2170)Key(EKeys::RightMouseButton,false);
    if(Frame==2180)
    {
        AuditCheck(ActiveRoots()==0,TEXT("erasing all root origins releases every occupied slot"));
        AuditCheck(AuditCoverage(FIntPoint(Seeds[0].X,Seeds[0].Y))<.001f,TEXT("erased root region is empty on GPU"));
        Key(EKeys::LeftMouseButton,true);
    }
    if(Frame==2182)Key(EKeys::LeftMouseButton,false);
    if(Frame==2190)AuditCheck(Seeds.Num()==1&&ActiveRoots()==1&&Seeds[0].Id==AuditCycleRootId,TEXT("plant after full erase recycles capacity with unique root identity"));
    if(Frame==2300)
    {
        AuditCheck(AuditCoverage(FIntPoint(Seeds[0].X,Seeds[0].Y))>.9f,TEXT("recycled root grows on real GPU in passage study"));
        Key(EKeys::RightMouseButton,true);
    }
    if(Frame==2420)Key(EKeys::RightMouseButton,false);
    if(Frame==2430){AuditCheck(ActiveRoots()==0,TEXT("second erase releases reused slot"));Key(EKeys::LeftMouseButton,true);}
    if(Frame==2432)Key(EKeys::LeftMouseButton,false);
    if(Frame==2440)
    {
        AuditCheck(Seeds.Num()==1&&ActiveRoots()==1&&Seeds[0].Id>AuditCycleRootId,TEXT("second replant succeeds without reset"));
        // Exercise the same commit delegate as the visible input box.
        RootLimitInput->SetText(FText::FromString(TEXT("8")));
        FSlateApplication::Get().SetKeyboardFocus(RootLimitInput);
        FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(EKeys::Enter,FModifierKeysState(),0,false,0,0));
    }
    if(Frame>=2450&&Frame<=2510&&Frame%10==0)Key(EKeys::LeftMouseButton,true);
    if(Frame>=2452&&Frame<=2512&&Frame%10==2)Key(EKeys::LeftMouseButton,false);
    if(Frame==2520)AuditCheck(RootLimit==8&&ActiveRoots()==8,TEXT("raising runtime limit permits planting beyond old five-root cap"));
    if(Frame==2700)
    {
        if(Garden)
        {
            TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
            bool Read=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
            int Roots=0,Alive=0;bool Beyond=false;
            for(int I=0;I<Garden->Nodes.Num();++I)if(Garden->Nodes[I].Z<0){++Roots;if(Read&&Pixels.IsValidIndex(I)&&Pixels[I].R>.9f){++Alive;Beyond|=I>=8192;}}
            AuditCheck(Roots>=8&&Alive==Roots,TEXT("all eight roots have mature GPU-connected render nodes"));
            AuditCheck(Garden->Nodes.Num()>8192&&Beyond,TEXT("expanded atlas renders live nodes beyond old 8192 ceiling"));
            AuditCheck(Garden->GeneratedLeaves==Garden->LeafTransforms.Num(),TEXT("expanded roots retain exact PCG instance count"));
        }
        AuditCheck(SetRootLimitText(TEXT("32"))&&RootLimit==32,TEXT("maximum runtime limit accepted"));
        Shot(TEXT("capacity"));
    }
    if(Frame==2710)
    {
        // Stress the advertised maximum in one assembly; normal controller planting was
        // already exercised above, so avoid 24 redundant expensive geometry rebuilds.
        const auto Origin=Seeds[0];
        while(Seeds.Num()<RootLimit)Seeds.Add({Origin.X,Origin.Y,NextSeedId++,Garden?int32(Clock.Tick)+Seeds.Num():0});
        if(Garden)Garden->Rebuild(Grid,Seeds,Obstacles);
        PreserveCoverage=true;Dirty=true;
    }
    if(Frame==3050)
    {
        AuditCheck(ActiveRoots()==32,TEXT("maximum capacity retains thirty-two active roots"));
        if(Garden)
        {
            TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
            bool Read=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
            int Represented=0;bool Connected=true;
            for(const auto& Seed:Seeds)
            {
                bool Found=false;
                for(int I=0;I<Garden->Nodes.Num();++I){const auto N=Garden->Nodes[I];
                    if(N.Z<0&&FMath::IsNearlyEqual(N.W,Seed.Pad/60.f,.001f)&&Read&&Pixels.IsValidIndex(I)&&Pixels[I].R>.9f)Found=true;
                    if(N.Z>=0&&Read&&Pixels.IsValidIndex(I))Connected &= int(N.Z)<I&&Pixels[I].R<=Pixels[int(N.Z)].R+.002f;
                }
                Represented+=Found;
            }
            AuditCheck(Read&&Pixels.Num()==65536&&Represented==32&&Garden->Nodes.Num()<=65536,TEXT("all thirty-two roots have live GPU render nodes within atlas capacity"));
            AuditCheck(Connected&&Garden->GeneratedLeaves==Garden->LeafTransforms.Num()&&Garden->GeneratedLeaves>0,TEXT("maximum capacity preserves ancestry and exact PCG leaf count"));
            AuditReport+=FString::Printf(TEXT("capacity32 nodes=%d leaves=%d represented_roots=%d\n"),Garden->Nodes.Num(),Garden->GeneratedLeaves,Represented);
        }
        Shot(TEXT("capacity-max"));
    }
    if(Frame==3070)
    {
        FFileHelper::SaveStringToFile(AuditReport,*(FPaths::ProjectSavedDir()/TEXT("JFA/recovery-audit.txt")));
        UE_LOG(LogTemp,Display,TEXT("MYCELIUM_RECOVERY_COMPLETE %s"),AuditPassed?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,AuditPassed?0:1);
    }
}

void AMyceliumDemo::AuditVines(int32 Phase)
{
 TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
 bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
 AuditCheck(Ready&&Pixels.Num()==65536,TEXT("plant state actual GPU texture readback"));
 if(!Ready||Pixels.Num()!=65536)return;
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

void AMyceliumDemo::AuditSurfaceFrame()
{
    auto PC=GetWorld()->GetFirstPlayerController();if(!PC||!Garden)return;
    const auto& A=Garden->SurfaceAtlas;const int W=Grid.X/2;
    auto Key=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    auto CellAt=[&](int Chart,double U,double V){return FIntPoint(Chart*W+int(U*W),int(V*Grid.Y));};
    auto Point=[&](FIntPoint Cell){PC->ProjectWorldLocationToScreen(A.Frames[Cell.Y*Grid.X+Cell.X].Position,AuditScreen);};
    auto Shot=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/surface-input-%s.png"),Name),true,false);};
    auto Root=CellAt(0,.22,.10);
    if(Frame==10)
    {
        AuditCheck(Garden->SurfaceGrowth&&A.Frames.Num()==Grid.X*Grid.Y,TEXT("surface mode has matching atlas"));
        Point(Root);FVector2D Hit;AuditCheck(MouseCell(Hit)&&int(Hit.X)==Root.X&&int(Hit.Y)==Root.Y,TEXT("camera picks exact floor root on supporting geometry"));
        SetRootLimitText(TEXT("3"));Key(EKeys::LeftMouseButton,true);
    }
    if(Frame==12)Key(EKeys::LeftMouseButton,false);
    if(Frame==16)AuditCheck(ActiveRoots()==3&&AtRootLimit(),TEXT("surface planting respects runtime cap"));
    if(Frame==720)
    {
        AuditCheck(AuditCoverage(Root)>.9f,TEXT("real GPU surface root mature"));
        AuditCheck(AuditCoverage(CellAt(0,.45,.80))>.9f,TEXT("growth reaches vertical wall from floor"));
        AuditCheck(Garden->GeneratedLeaves==Garden->LeafTransforms.Num()&&Garden->GeneratedLeaves>0,TEXT("surface PCG matches intended instances"));
        Shot(TEXT("before"));Key(EKeys::B,true);
    }
    if(Frame==722)Key(EKeys::B,false);
    if(Frame==730){Point(Root);Key(EKeys::RightMouseButton,true);}
    if(Frame==820){Key(EKeys::RightMouseButton,false);Shot(TEXT("removed"));}
    if(Frame==950)
    {
        AuditCheck(KeepCleared&&AuditCoverage(Root)<.001f,TEXT("surface keep-cleared survives mouse release"));
        AuditCheck(ActiveRoots()==2,TEXT("clearing surface root releases capacity"));
        AuditCheck(AuditCoverage(CellAt(0,.72,.70))>.9f,TEXT("independent wall remains mature"));
        Shot(TEXT("held"));Point(Root);Key(EKeys::LeftMouseButton,true);
    }
    if(Frame==952)Key(EKeys::LeftMouseButton,false);
    if(Frame==956)
    {
        AuditCheck(ActiveRoots()==3&&Seeds.Num()==3,TEXT("surface replant recycles slot at cap"));
        AuditCheck(AuditCoverage(Root)<.25f,TEXT("surface replant starts locally instead of restoring instantly"));
    }
    if(Frame==1120)
    {
        AuditCheck(AuditCoverage(Root)>.9f,TEXT("replanted root matures on GPU"));Shot(TEXT("replanted"));
        Point(Root);Key(EKeys::RightMouseButton,true);
    }
    if(Frame==1190)Key(EKeys::RightMouseButton,false);
    if(Frame==1240){AuditCheck(ActiveRoots()==2,TEXT("second removal reclaims capacity again"));Key(EKeys::LeftMouseButton,true);}
    if(Frame==1242)Key(EKeys::LeftMouseButton,false);
    if(Frame==1260)
    {
        AuditCheck(ActiveRoots()==3&&Seeds.Num()==3,TEXT("second plant at cap succeeds without reset"));
        AuditCheck(SetRootLimitText(TEXT("8"))&&!SetRootLimitText(TEXT("33")),TEXT("surface numeric limit accepts 8 rejects 33"));
        auto Wall=CellAt(0,.38,.65);Point(Wall);FVector2D Hit;
        AuditCheck(MouseCell(Hit)&&int(Hit.X)==Wall.X&&int(Hit.Y)==Wall.Y,TEXT("camera picks vertical wall"));
        Key(EKeys::LeftMouseButton,true);
    }
    if(Frame==1262)Key(EKeys::LeftMouseButton,false);
    if(Frame==1270)
    {
        AuditCheck(ActiveRoots()==4,TEXT("left mouse plants directly on vertical wall"));
        // Explicit internal brush test exercises the hidden periodic seam, separately from camera picking.
        auto Seam=CellAt(1,0,.45);PreviousBrushValid=false;PaintRemoval(FVector2D(Seam));
        AuditCheck(Recovery[Seam.Y*Grid.X+Grid.X-1].X>0,TEXT("surface brush crosses trunk periodic seam"));
        AuditCheck(Recovery[Seam.Y*Grid.X+W-1].X==0,TEXT("atlas neighboring wall does not receive trunk brush"));
    }
    if(Frame==1280){auto Tree=CellAt(1,.25,.55);Point(Tree);FVector2D Hit;AuditCheck(MouseCell(Hit)&&int(Hit.X)==Tree.X&&int(Hit.Y)==Tree.Y,TEXT("camera picks visible trunk surface"));Key(EKeys::LeftMouseButton,true);}
    if(Frame==1282)Key(EKeys::LeftMouseButton,false);
    if(Frame==1290)AuditCheck(ActiveRoots()==5,TEXT("left mouse plants directly on trunk"));
    if(Frame==1370)
    {
        AuditCheck(AuditCoverage(FIntPoint(Grid.X-1,int(.45*Grid.Y)))<.001f,TEXT("seam removal reaches actual GPU state"));
        Key(EKeys::B,true);
    }
    if(Frame==1372)Key(EKeys::B,false);
    if(Frame==1500)
    {
        AuditCheck(!KeepCleared&&AuditCoverage(FIntPoint(Grid.X-1,int(.45*Grid.Y)))>.9f,TEXT("auto recovery restores periodic trunk region"));
        ResetField(3);
    }
    if(Frame==2650)
    {
        TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
        bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);
        bool Connected=Ready&&Pixels.Num()==65536,Clear=true;int Wall=0,Tree=0;
        for(int I=0;I<Garden->Nodes.Num();++I)
        {
            auto N=Garden->Nodes[I];int X=int(N.X),Y=int(N.Y),P=int(N.Z);Clear&=!Obstacles[Y*Grid.X+X];
            if(Ready&&Pixels.Num()==65536){if(P>=0)Connected&=P<I&&Pixels[I].R<=Pixels[P].R+.002f;
                if(Pixels[I].R>.9f&&Y>Grid.Y*.65){if(X<W)++Wall;else ++Tree;}}
        }
        AuditCheck(Clear&&Connected,TEXT("surface obstacle stems obey cells and GPU ancestor connection"));
        AuditCheck(Wall>0&&Tree>0,TEXT("single floor seed reaches upper wall and tree through physical portal"));
        AuditCheck(AuditCoverage(CellAt(0,.80,.81))==0,TEXT("sealed wall island stays unreachable"));
        Shot(TEXT("passage"));
        AuditReport+=FString::Printf(TEXT("upper_wall_nodes=%d upper_tree_nodes=%d\n"),Wall,Tree);
    }
    if(Frame==2670)
    {
        FFileHelper::SaveStringToFile(AuditReport,*(FPaths::ProjectSavedDir()/TEXT("JFA/surface-input.txt")));
        UE_LOG(LogTemp,Display,TEXT("MYCELIUM_SURFACE_COMPLETE %s"),AuditPassed?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,AuditPassed?0:1);
    }
}

void AMyceliumDemo::AuditRootFrame()
{
    auto PC=GetWorld()->GetFirstPlayerController();if(!PC||!Garden)return;
    const auto& A=Garden->SurfaceAtlas;int W=Grid.X/2,Chart=RootAudit==2?1:0;
    FIntPoint Cell(Chart*W+int((Chart?.25:.43)*W),int((Chart?.52:.60)*Grid.Y));
    const auto& F=A.Frames[Cell.Y*Grid.X+Cell.X];
    auto Key=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down?IE_Pressed:IE_Released,Down?1.f:0.f));};
    auto Camera=[&](bool Side){auto Previous=PC->GetViewTarget()->FindComponentByClass<UCameraComponent>();auto Cam=GetWorld()->SpawnActor<ACameraActor>();if(Previous){Cam->GetCameraComponent()->PostProcessSettings=Previous->PostProcessSettings;Cam->GetCameraComponent()->PostProcessBlendWeight=Previous->PostProcessBlendWeight;}FVector Target=F.Position+F.TangentV*65;
        Cam->SetActorLocation(Target+F.Normal*(Side?180:340)+F.TangentU*(Side?260:65)+F.TangentV*25);
        Cam->SetActorRotation((Target-Cam->GetActorLocation()).Rotation());Cam->GetCameraComponent()->SetFieldOfView(44);PC->SetViewTarget(Cam);};
    auto Shot=[&](const TCHAR* Stage){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/root-%d-%s.png"),RootAudit,Stage),true,false);};
    if(Frame==10){Seeds.Reset();NextSeedId=10;Garden->Rebuild(Grid,Seeds,Obstacles);Dirty=true;PreserveCoverage=false;Camera(false);}
    if(Frame==20){PC->ProjectWorldLocationToScreen(F.Position,AuditScreen);FVector2D Hit;
        AuditCheck(MouseCell(Hit)&&int(Hit.X)==Cell.X&&int(Hit.Y)==Cell.Y,TEXT("isolated root camera picks intended surface"));Key(EKeys::LeftMouseButton,true);}
    if(Frame==22)Key(EKeys::LeftMouseButton,false);
    if(Frame==40)
    {
        AuditCheck(Seeds.Num()==1,TEXT("isolated specimen created through left mouse"));
        int Roots=0;bool Ordered=true,Spaced=true;TArray<int> ChildCounts;ChildCounts.Init(0,Garden->Nodes.Num());
        for(int I=0;I<Garden->Nodes.Num();++I){auto N=Garden->Nodes[I];int P=int(N.Z);if(P<0)++Roots;else{Ordered&=P<I&&N.W>=Garden->Nodes[P].W;if(P>=0&&P<I)++ChildCounts[P];}}
        auto Section=Garden->Vines->GetProcMeshSection(0);
        bool Contact=Section&&Section->ProcVertexBuffer.Num()>=13;
        if(Contact){FVector Center=FVector::ZeroVector;for(int K=0;K<12;++K)Center+=Section->ProcVertexBuffer[K].Position;Center/=12;
            float Radius=FVector::Distance(Section->ProcVertexBuffer[0].Position,Center);
            float Gap=FVector::DotProduct(Center-F.Position,F.Normal)-Radius;
            AuditReport+=FString::Printf(TEXT("root_radius_cm=%.6f root_gap_cm=%.6f nodes=%d\n"),Radius,Gap,Garden->Nodes.Num());Contact=Radius<.25&&Gap>=-.01&&Gap<.08;
            for(int I=0;I<ChildCounts.Num();++I)if(ChildCounts[I]>1){FVector P=Section->ProcVertexBuffer[I*13].Position;Spaced&=FVector::Distance(P,F.Position)>25&&ChildCounts[I]<=2;}}
        AuditCheck(Roots==1,TEXT("one biological root per click instead of five spokes"));
        AuditCheck(Contact,TEXT("narrow root collar touches support within 0.08 cm"));
        AuditCheck(Spaced,TEXT("lateral buds stagger away from root without shared fans"));
        AuditCheck(Ordered,TEXT("all lateral descendants share ordered parent birth and ancestry"));
    }
    if(Frame==60)Shot(TEXT("young"));
    if(Frame==200)Shot(TEXT("developing"));
    if(Frame==620)
    {
        TArray<FLinearColor> Pixels;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);
        bool Ready=PlantState->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Pixels,Flags);int Visible=0;bool Connected=Ready&&Pixels.Num()==65536;
        if(Connected)for(int I=0;I<Garden->Nodes.Num();++I){auto N=Garden->Nodes[I];if(Pixels[I].R>.9f)++Visible;if(N.Z>=0)Connected&=Pixels[I].R<=Pixels[int(N.Z)].R+.002f;}
        AuditCheck(Connected&&Visible>30,TEXT("isolated root matures with real GPU ancestor connection"));Shot(TEXT("mature"));
    }
    if(Frame==650)Camera(true);
    if(Frame==710)Shot(TEXT("side"));
    if(Frame==730){FFileHelper::SaveStringToFile(AuditReport,*(FPaths::ProjectSavedDir()/FString::Printf(TEXT("JFA/root-%d-input.txt"),RootAudit)));
        UE_LOG(LogTemp,Display,TEXT("MYCELIUM_ROOT_COMPLETE %s"),AuditPassed?TEXT("PASS"):TEXT("FAIL"));FPlatformMisc::RequestExitWithStatus(false,AuditPassed?0:1);}
}
