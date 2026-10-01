#include "LivingVineField.h"
#include "Engine/TextureRenderTarget2D.h"
#include "JFAScene.h"
#include "MyceliumRender.h"
#include "PCGComponent.h"
#include "RenderingThread.h"
#include "TextureResource.h"
namespace {
uint64 GrowthNodeKey(FVector2f K){return (uint64(uint32(K.X))<<32)|uint32(K.Y);}
float SpatialEditLife(FVector4f E,float Time){
 if(E.Z<=0)return 1;
 if(E.X>0)return FMath::Exp(-6*FMath::Max(0.f,Time-E.W));
 const float Cut=FMath::Exp(-6*FMath::Max(0.f,FMath::Min(Time,E.Y)-E.W));
 return 1-(1-Cut)*FMath::Exp(-E.Z*FMath::Max(0.f,Time-E.Y));
}
}

ALivingVineField::ALivingVineField() {
  PrimaryActorTick.bCanEverTick = true;
  SurfaceGrowth = true;
}
void ALivingVineField::BeginPlay() {
  SimulationEnding = false;
  Super::BeginPlay();
  EnsureSimulationReady();
  if (Timeline)
    SeekTimeline(SequenceTime);
  else
    for (const FVector &P : InitialPlantLocations)
      PlantAtWorldPosition(GetActorTransform().TransformPosition(P));
}
bool ALivingVineField::EnsureSimulationReady() {
  if (SimulationEnding)
    return false;
  if (Ready)
    return true;
  if (SupportData)
    SurfaceGrowth = true;
  Grid = SurfaceGrowth ? FIntPoint(128, 96) : FIntPoint(192, 128);
  RootLimit = FMath::Clamp(RootLimit, 1, 32);
  GrowthSpeed = FMath::Clamp(GrowthSpeed, .05f, 4.f);
  SurfacePickTolerance = FMath::Clamp(SurfacePickTolerance, .1f, 100.f);
  RenderState = MakeShared<FMyceliumRenderState, ESPMode::ThreadSafe>();
  auto Texture = [this](int X, int Y) {
    auto T = NewObject<UTextureRenderTarget2D>(this);
    T->bCanCreateUAV = true;
    T->RenderTargetFormat = RTF_RGBA16f;
    T->InitAutoFormat(X, Y);
    T->UpdateResourceImmediate(true);
    return T;
  };
  DebugTexture = Texture(128, 96);
  BindState(Texture(8192, 8));
  Ready = true;
  ResetSimulation();
  return Ready;
}
void ALivingVineField::EndPlay(const EEndPlayReason::Type Reason) {
  SimulationEnding = true;
  Ready = false;
  Foliage->CleanupLocalImmediate(true);
  FlushRenderingCommands();
  RenderState.Reset();
  Super::EndPlay(Reason);
}
void ALivingVineField::ResetSimulation() {
  if ((Recording || LoadedTimeline) && !ApplyingTimeline) {
    TimelineError =
        TEXT("Finish recording or leave timeline playback before resetting.");
    return;
  }
  if (!Ready)
    return;
  if (!RefreshArtDirection()) {
    UE_LOG(LogTemp, Error, TEXT("LIVING_ART_INVALID %s"), *ArtDirectionError);
    Ready = false;
    return;
  }
  ArtSeed = RandomSeed;
  Clock.Reset();
  Seeds.Reset();
  SpatialRecovery.Reset();
  RootPositions.Reset();
  NextSeedId = 0;
  Random.Initialize(RandomSeed);
  StrokeSeed = Random.GetUnsignedInt();
  EndClearStroke();
  Obstacles.Init(0, Grid.X * Grid.Y);
  Recovery.Init(FVector4f(0, 0, 0, 0), Grid.X * Grid.Y);
  if (SupportData) {
    FVector Scale = GetActorScale3D();
    if (Scale.X <= 0 || !FMath::IsNearlyEqual(Scale.X, Scale.Y, .0001) ||
        !FMath::IsNearlyEqual(Scale.X, Scale.Z, .0001)) {
      SupportError =
          TEXT("Baked support requires positive uniform actor scale. Bake "
               "nonuniform scaling into the proxy mesh.");
      Ready = false;
      UE_LOG(LogTemp, Error, TEXT("LIVING_SUPPORT_INVALID %s"), *SupportError);
      return;
    }
    if (!LoadSupportSurface()) {
      Ready = false;
      return;
    }
    Grid = SurfaceAtlas.Size;
    Obstacles.Init(0, Grid.X * Grid.Y);
    Recovery.Init(FVector4f(0, 0, 0, 0), Grid.X * Grid.Y);
    for (int I = SurfaceAtlas.ActiveNodes; I < Obstacles.Num(); ++I)
      Obstacles[I] = 1;
  } else if (SurfaceGrowth) {
    SurfaceAtlas.Build(Grid);
    BuildSurfaceSupport();
  }
  if (ResolvedArt)
    LivingVinesArt::ConstrainSupport(SurfaceAtlas, Obstacles, ActiveGuides);
  Rebuild(Grid, Seeds, Obstacles);
  Dirty = RecoveryDirty = true;
  PreserveCoverage = false;
}
float ALivingVineField::GetSimulationTime() const {
  return float(Clock.Tick / 60.);
}
int32 ALivingVineField::GetActiveRootCount() const {
  int Count = 0;
  for (auto S : Seeds)
    if (Recovery.IsValidIndex(S.Y * Grid.X + S.X) &&
        Recovery[S.Y * Grid.X + S.X].X <= 0)
      ++Count;
  return Count;
}
bool ALivingVineField::SetRootLimit(int32 Value) {
  if (Timeline && !Recording && !ApplyingTimeline)
    return false;
  if (Value < 1 || Value > 32)
    return false;
  RootLimit = Value;
  RecordEvent(ELivingVineEventKind::RootLimit, FVector::ZeroVector, Value);
  return true;
}
bool ALivingVineField::SetGrowthSpeed(float Value) {
  if (!FMath::IsFinite(Value) || Value < .05f || Value > 4)
    return false;
  GrowthSpeed = Value;
  return true;
}
void ALivingVineField::SetPaused(bool Value) { Paused = Value; }
bool ALivingVineField::SurfacePointToWorld(int32 Chart, FVector2D UV,
                                           FVector &WorldPosition) const {
  if (SupportData)
    return false;
  if (UV.ContainsNaN() || UV.X < 0 || UV.Y < 0 || UV.X >= 1 || UV.Y >= 1 ||
      Chart < 0 || Chart > (SurfaceGrowth ? 1 : 0))
    return false;
  FVector Local = SurfaceGrowth
                      ? SurfaceAtlas.Evaluate(Chart, UV.X, UV.Y).Position
                      : FVector((UV.X - .5) * 1200, (UV.Y - .5) * 800, 0);
  WorldPosition = GetActorTransform().TransformPosition(Local);
  return true;
}
int32 ALivingVineField::PositionCell(FVector WorldPosition) const {
  if (!Ready || WorldPosition.ContainsNaN())
    return INDEX_NONE;
  FVector P = GetActorTransform().InverseTransformPosition(WorldPosition);
  if (ResolvedArt && !LivingVinesArt::SegmentAllowed(P, P, 0, ActiveGuides))
    return INDEX_NONE;
  if (!SurfaceGrowth) {
    if (FMath::Abs(P.Z) * GetActorScale3D().GetAbs().Z > SurfacePickTolerance)
      return INDEX_NONE;
    int X = FMath::FloorToInt((P.X / 1200 + .5) * Grid.X),
        Y = FMath::FloorToInt((P.Y / 800 + .5) * Grid.Y);
    return X >= 0 && Y >= 0 && X < Grid.X && Y < Grid.Y ? Y * Grid.X + X
                                                        : INDEX_NONE;
  }
  if (SurfaceAtlas.GenericMesh) {
    JFA::FSurfaceHit Hit;
    return SurfaceAtlas.ClosestPoint(P, Hit) &&
                   Hit.Distance * GetActorScale3D().X <= SurfacePickTolerance
               ? Hit.Cell
               : INDEX_NONE;
  }
  int Best = INDEX_NONE;
  double Distance = FMath::Square(double(SurfacePickTolerance));
  for (int I = 0; I < SurfaceAtlas.Frames.Num(); ++I) {
    double D = FVector::DistSquared(
        WorldPosition,
        GetActorTransform().TransformPosition(SurfaceAtlas.Frames[I].Position));
    if (D < Distance) {
      Distance = D;
      Best = I;
    }
  }
  return Best;
}
bool ALivingVineField::RaycastSurface(FVector O, FVector D,
                                      FVector &WorldPosition) const {
  if (!Ready || O.ContainsNaN() || D.ContainsNaN() || D.IsNearlyZero())
    return false;
  const auto T = GetActorTransform();
  O = T.InverseTransformPosition(O);
  D = T.InverseTransformVector(D).GetSafeNormal();
  if (SurfaceGrowth) {
    JFA::FSurfaceHit Hit;
    if (!SurfaceAtlas.Raycast(O, D, Hit))
      return false;
    WorldPosition = T.TransformPosition(Hit.Position);
    return true;
  }
  if (FMath::Abs(D.Z) < 1.e-6 || -O.Z / D.Z < 0)
    return false;
  WorldPosition = T.TransformPosition(O + D * (-O.Z / D.Z));
  return PositionCell(WorldPosition) != INDEX_NONE;
}
bool ALivingVineField::RaycastGrowth(FVector O,FVector D,FVector& P) const {
  bool Hit=RaycastSurface(O,D,P);
  if(!Ready||O.ContainsNaN()||D.ContainsNaN()||D.IsNearlyZero()||
     !ResolvedArt||!ResolvedArt->NaturalCanopy||NodeSpheres.Num()!=Nodes.Num())return Hit;
  const auto T=GetActorTransform();const FVector LocalO=T.InverseTransformPosition(O),LocalD=T.InverseTransformVector(D).GetSafeNormal();
  double Best=Hit?FVector::Distance(LocalO,T.InverseTransformPosition(P)):100000.;
  for(int I=0;I<Nodes.Num();++I){
    if(Nodes[I].X>=0||int(Nodes[I].Z)<0)continue;
    bool Visible=true;for(int N=I,Depth=0;N>=0&&Depth<512;N=int(Nodes[N].Z),++Depth){
      if(GetSimulationTime()<Nodes[N].W+.15f){Visible=false;break;}
      if(auto E=SpatialRecovery.Find(GrowthNodeKey(DevelopmentKeys[N])))if(SpatialEditLife(*E,GetSimulationTime())<.05f){Visible=false;break;}
      if(Nodes[N].X>=0){int C=int(Nodes[N].Y)*Grid.X+int(Nodes[N].X);if(Recovery.IsValidIndex(C)&&Recovery[C].X>0){Visible=false;break;}}
    }
    if(!Visible)continue;
    FVector A(NodeSpheres[int(Nodes[I].Z)]),B(NodeSpheres[I]),Q,R;
    FMath::SegmentDistToSegmentSafe(LocalO,LocalO+LocalD*Best,A,B,Q,R);
    double Dist=FVector::Distance(LocalO,Q);
    if(Dist<Best&&FVector::Distance(Q,R)<NodeSpheres[I].W+2.5){Best=Dist;P=T.TransformPosition(R);Hit=true;}
  }
  return Hit;
}
float ALivingVineField::RecoveryNoise(int32 X, int32 Y) const {
  auto Hash = [this](int A, int B) {
    uint32 H = uint32(A) * 0x8da6b343u ^ uint32(B) * 0xd8163841u ^ StrokeSeed;
    H ^= H >> 16;
    H *= 0x7feb352du;
    H ^= H >> 15;
    H *= 0x846ca68bu;
    H ^= H >> 16;
    return float(H & 0xffffffu) / 16777215.f;
  };
  float Scale = 4.f * Grid.X / 192.f, U = X / Scale, V = Y / Scale;
  int A = FMath::FloorToInt(U), B = FMath::FloorToInt(V);
  U -= A;
  V -= B;
  U = U * U * (3 - 2 * U);
  V = V * V * (3 - 2 * V);
  return FMath::Lerp(FMath::Lerp(Hash(A, B), Hash(A + 1, B), U),
                     FMath::Lerp(Hash(A, B + 1), Hash(A + 1, B + 1), U), V);
}
TArray<float> ALivingVineField::EditDistances(int Start, float Limit,
                                              bool HeldOnly) const {
  if (SurfaceGrowth)
    return JFA::SurfaceEditDistances(SurfaceAtlas, Start, Obstacles, Limit,
                                     HeldOnly ? &Recovery : nullptr);
  TArray<float> D;
  D.Init(MAX_flt, Grid.X * Grid.Y);
  TArray<int> Queue;
  Queue.Add(Start);
  D[Start] = 0;
  for (int H = 0; H < Queue.Num(); ++H) {
    int I = Queue[H], X = I % Grid.X, Y = I / Grid.X;
    for (auto Offset : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1),
                        FIntPoint(0, -1)}) {
      int NX = X + Offset.X, NY = Y + Offset.Y;
      if (NX < 0 || NY < 0 || NX >= Grid.X || NY >= Grid.Y)
        continue;
      int N = NY * Grid.X + NX;
      if (D[N] < MAX_flt || Obstacles[N] || (HeldOnly && Recovery[N].X <= 0) ||
          D[I] + 1 > Limit)
        continue;
      D[N] = D[I] + 1;
      Queue.Add(N);
    }
  }
  return D;
}
bool ALivingVineField::PlantAtWorldPosition(FVector P) {
  if (Timeline && !Recording && !ApplyingTimeline)
    return false;
  int I = PositionCell(P);
  if (I < 0 || Paused || Obstacles[I] || GetActiveRootCount() >= RootLimit)
    return false;
  for (auto S : Seeds)
    if (S.Y * Grid.X + S.X == I && Recovery[I].X <= 0)
      return false;
  bool Held = Recovery[I].X > 0;
  Seeds.RemoveAll([this](const JFA::FSeed &S) {
    if (Recovery[S.Y * Grid.X + S.X].X <= 0)
      return false;
    RootPositions.Remove(S.Id);
    return true;
  });
  int Id = NextSeedId++;
  Seeds.Add({I % Grid.X, I / Grid.X, Id, int32(Clock.Tick)});
  if (SurfaceAtlas.GenericMesh) {
    JFA::FSurfaceHit Hit;
    if (SurfaceAtlas.ClosestPoint(
            GetActorTransform().InverseTransformPosition(P), Hit, I))
      RootPositions.Add(Id, Hit.Position);
  }
  if (Held) {
    StrokeSeed = Random.GetUnsignedInt();
    auto D = EditDistances(I, MAX_flt, true);
    for (int K = 0; K < D.Num(); ++K)
      if (D[K] < MAX_flt)
        Recovery[K] = FVector4f(
            0,
            GetSimulationTime() + D[K] / (24.f * Grid.X / 192.f) +
                .15f * RecoveryNoise(K % Grid.X, K / Grid.X),
            2.6f + 2.2f * RecoveryNoise(K % Grid.X + 71, K / Grid.X + 39), 0);
    RecoveryDirty = true;
  }
  Rebuild(Grid, Seeds, Obstacles);
  Dirty = true;
  if(!SpatialRecovery.IsEmpty()){
    TSet<uint64> Present;for(auto K:DevelopmentKeys)Present.Add(GrowthNodeKey(K));
    for(auto It=SpatialRecovery.CreateIterator();It;++It)if(!Present.Contains(It.Key()))It.RemoveCurrent();
  }
  PreserveCoverage = true;
  OnPlanted.Broadcast(Id);
  RecordEvent(ELivingVineEventKind::Plant, P);
  return true;
}
void ALivingVineField::BeginClearStroke() {
  if (Timeline && !Recording && !ApplyingTimeline)
    return;
  StrokeActive = true;
  PreviousCell = INDEX_NONE;
  PreviousClearValid=false;
  StrokeSeed = Random.GetUnsignedInt();
  RecordEvent(ELivingVineEventKind::BeginStroke);
}
void ALivingVineField::EndClearStroke() {
  if (Timeline && !Recording && !ApplyingTimeline)
    return;
  StrokeActive = false;
  PreviousCell = INDEX_NONE;
  PreviousClearValid=false;
  RecordEvent(ELivingVineEventKind::EndStroke);
}
bool ALivingVineField::ClearAtWorldPosition(FVector P, float Radius) {
  if (Timeline && !Recording && !ApplyingTimeline)
    return false;
  if(!Ready||P.ContainsNaN()||Paused||!FMath::IsFinite(Radius)||Radius<=0||GetActorScale3D().GetAbsMin()<.001f)return false;
  int I = PositionCell(P);
  const bool Canopy=ResolvedArt&&ResolvedArt->NaturalCanopy&&NodeSpheres.Num()==Nodes.Num();
  const FVector LocalP=GetActorTransform().InverseTransformPosition(P);
  const float LocalRadius=Radius/GetActorScale3D().GetAbsMin();
  if(Canopy){JFA::FSurfaceHit H;if(!SurfaceAtlas.ClosestPoint(LocalP,H)||H.Distance>LocalRadius)I=INDEX_NONE;}
  TArray<int> SpatialHits;
  if(Canopy)for(int N=0;N<Nodes.Num();++N){
    if(Nodes[N].X>=0)continue;
    FVector Q,R;int Parent=int(Nodes[N].Z);
    FMath::SegmentDistToSegmentSafe(PreviousClearValid?PreviousClearPosition:LocalP,LocalP,
       Parent>=0?FVector(NodeSpheres[Parent]):FVector(NodeSpheres[N]),FVector(NodeSpheres[N]),Q,R);
    if(FVector::Distance(Q,R)<=LocalRadius+NodeSpheres[N].W)SpatialHits.Add(N);
  }
  if ((I<0&&SpatialHits.IsEmpty()) || (I>=0&&Obstacles[I]))
    return false;
  const bool OneShot = !StrokeActive;
  if (OneShot)
    BeginClearStroke();
  for(int N:SpatialHits){const auto K=DevelopmentKeys[N];const uint64 Key=GrowthNodeKey(K);
    auto Old=SpatialRecovery.Find(Key);const float Life=Old?SpatialEditLife(*Old,GetSimulationTime()):1;
    const float ClearStart=GetSimulationTime()+FMath::Loge(FMath::Max(.000001f,Life))/6;
    SpatialRecovery.Add(Key,
    FVector4f(KeepCleared?1:0,GetSimulationTime()+.6f+.7f*RecoveryNoise(int(K.X),int(K.Y)),
    2.6f+2.2f*RecoveryNoise(int(K.X)+71,int(K.Y)+39),ClearStart));}
  PreviousClearPosition=LocalP;PreviousClearValid=true;
  if(I<0){RecordEvent(ELivingVineEventKind::Clear,P,Radius/GetActorScale3D().X);if(OneShot)EndClearStroke();return true;}
  TArray<int> Stroke;
  Stroke.Add(I);
  if (PreviousCell >= 0) {
    auto D = EditDistances(PreviousCell);
    int K = I;
    while (K != PreviousCell && D[K] < MAX_flt) {
      int Best = INDEX_NONE;
      float Cost = D[K];
      if (SurfaceGrowth) {
        for (int S = 0; S < 8; ++S) {
          int N = SurfaceAtlas.Links[K * 8 + S].Target;
          if (N >= 0 && D[N] < Cost) {
            Cost = D[N];
            Best = N;
          }
        }
      } else {
        int X = K % Grid.X, Y = K / Grid.X;
        for (auto Off : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1),
                         FIntPoint(0, -1)}) {
          int NX = X + Off.X, NY = Y + Off.Y;
          if (NX >= 0 && NY >= 0 && NX < Grid.X && NY < Grid.Y) {
            int N = NY * Grid.X + NX;
            if (D[N] < Cost) {
              Cost = D[N];
              Best = N;
            }
          }
        }
      }
      if (Best < 0)
        break;
      K = Best;
      Stroke.Add(K);
    }
  }
  float WorldScale = GetActorScale3D().GetAbsMin();
  if (WorldScale < .001f) {
    EndClearStroke();
    return false;
  }
  float Cells =
      Radius / WorldScale /
      (SurfaceGrowth ? SurfaceAtlas.WorldUnitsPerCell : 1200.f / Grid.X);
  for (int Center : Stroke) {
    auto D = EditDistances(Center, Cells);
    for (int K = 0; K < D.Num(); ++K)
      if (D[K] <= Cells) {
        int X = K % Grid.X, Y = K / Grid.X;
        Recovery[K] =
            FVector4f(KeepCleared ? 1 : 0,
                      GetSimulationTime() + .05f + .4f * RecoveryNoise(X, Y),
                      2.6f + 2.2f * RecoveryNoise(X + 71, Y + 39), 0);
      }
  }
  RecoveryDirty = true;
  PreviousCell = I;
  RecordEvent(ELivingVineEventKind::Clear, P, Radius / GetActorScale3D().X);
  if (OneShot)
    EndClearStroke();
  return true;
}
void ALivingVineField::SetRecoveryMode(bool Value) {
  if (Timeline && !Recording && !ApplyingTimeline)
    return;
  KeepCleared = Value;
  RecordEvent(ELivingVineEventKind::RecoveryMode, FVector::ZeroVector,
              Value ? 1 : 0);
  if (Value || !Ready)
    return;
  StrokeSeed = Random.GetUnsignedInt();
  for(auto& Pair:SpatialRecovery)if(Pair.Value.X>0){auto& E=Pair.Value;E.X=0;E.Y=GetSimulationTime()+.1f+.5f*RecoveryNoise(int(Pair.Key>>32),int(Pair.Key));}
  for (int I = 0; I < Recovery.Num(); ++I)
    if (Recovery[I].X > 0)
      Recovery[I] = FVector4f(
          0,
          GetSimulationTime() + .05f +
              .4f * RecoveryNoise(I % Grid.X, I / Grid.X),
          2.6f + 2.2f * RecoveryNoise(I % Grid.X + 71, I / Grid.X + 39), 0);
  RecoveryDirty = true;
}
void ALivingVineField::Tick(float DeltaSeconds) {
  Super::Tick(DeltaSeconds);
  if (Timeline && !Recording) {
    if (FMath::Abs(SequenceTime - GetSimulationTime()) > 1.f / 120 &&
        !ApplyingTimeline)
      SeekTimeline(SequenceTime);
    return;
  }
  if (!Ready)
    return;
  if (Recording) {
    int Steps = Clock.Advance(DeltaSeconds * GrowthSpeed *
                                  (ResolvedArt ? ResolvedArt->GrowthRate : 1),
                              Paused, 256);
    if (Clock.Tick > 36000) {
      Steps -= int32(Clock.Tick - 36000);
      Clock.Tick = 36000;
      SetPaused(true);
      TimelineError = TEXT(
          "Recording reached600simulation seconds; finish and save the take.");
    }
    uint64 End = Clock.Tick;
    Clock.Tick -= Steps;
    for (int I = 0; I < Steps; ++I) {
      ++Clock.Tick;
      Submit(1);
    }
    check(Clock.Tick == End);
    if (!Steps)
      Submit(0);
    Recording->DurationTicks = int32(Clock.Tick);

  } else
    Submit(Clock.Advance(DeltaSeconds * GrowthSpeed *
                             (ResolvedArt ? ResolvedArt->GrowthRate : 1),
                         Paused, 8));
}
void ALivingVineField::Submit(int Steps) {
  if (!Ready || SimulationEnding || !RenderState)
    return;
  FMyceliumFrame F;
  F.Grid = Grid;
  F.Steps = Steps;
  F.EndTick = Clock.Tick;
  F.Dirty = Dirty;
  F.PartialDirty = Dirty;
  F.PreserveCoverage = PreserveCoverage;
  F.SurfaceMode = SurfaceGrowth;
  F.Inhibitor = FVector4f(-100, -100, 0, 0);
  F.VineNodes = Nodes;
  if(ResolvedArt&&ResolvedArt->NaturalCanopy){
    F.NodeRecovery.Reserve(DevelopmentKeys.Num());
    for(auto K:DevelopmentKeys){auto E=SpatialRecovery.Find(GrowthNodeKey(K));F.NodeRecovery.Add(E?*E:FVector4f(0,0,0,0));}
  }
  F.Development = PlantDevelopment;
  F.DevelopmentKeys = DevelopmentKeys;
  F.UnfoldSeconds = LeafUnfoldSeconds;
  SetDevelopmentTime(GetSimulationTime());
  F.RecoveryDirty = RecoveryDirty;
  if (RecoveryDirty)
    F.Recovery = Recovery;
  if (Dirty) {
    F.Obstacles = Obstacles;
    F.Seeds = Seeds;
    F.Exact = JFA::ExactNearest(Grid, Seeds).Distance;
    F.IterationBound = SurfaceGrowth
                           ? SurfaceAtlas.IterationBound(Obstacles, Seeds,
                                                         Grid.X / 192.f * .4f)
                           : JFA::ArrivalIterationBound(Grid, Obstacles);
    if (SurfaceGrowth)
      F.SurfaceLinks = SurfaceAtlas.Links;
  }
  Dirty = RecoveryDirty = PreserveCoverage = false;
  auto State = RenderState;
  auto Output = DebugTexture->GameThread_GetRenderTargetResource();
  auto Plant = StateTexture->GameThread_GetRenderTargetResource();
  ENQUEUE_RENDER_COMMAND(LivingVineFrame)(
      [State, Output, Plant, F = MoveTemp(F)](FRHICommandListImmediate &Cmd) {
        RenderMycelium(Cmd, *State, F, Output->GetRenderTargetTexture(),
                       Plant->GetRenderTargetTexture());
      });
}

bool ALivingVineField::SupportNodeToWorld(int32 Node, FVector &P) const {
  if (!Ready || !SurfaceAtlas.GenericMesh || Node < 0 ||
      Node >= SurfaceAtlas.ActiveNodes)
    return false;
  P = GetActorTransform().TransformPosition(SurfaceAtlas.Frames[Node].Position);
  return true;
}

FString ALivingVineField::GetGpuTimingSamples() const {
  FlushRenderingCommands();
  return RenderState ? RenderState->Timings : FString();
}

bool ALivingVineField::ApplyArtDirection() {
  if ((Timeline || Recording) && !ApplyingTimeline) {
    TimelineError = TEXT("Finish recording or leave timeline playback before "
                         "editing morphology.");
    return false;
  }
  if (!RefreshArtDirection())
    return false;
  if (!HasActorBegunPlay()) {
    PreviewGarden();
    return ArtDirectionError.IsEmpty();
  }
  Ready = true;
  ResetSimulation();
  if (!Ready)
    return false;
  for (const FVector &P : InitialPlantLocations)
    PlantAtWorldPosition(GetActorTransform().TransformPosition(P));
  return true;
}
bool ALivingVineField::SetArtPreset(ULivingVineArtPreset *P) {
  if (P) {
    FString E;
    if (!P->Validate(E)) {
      ArtDirectionError = E;
      return false;
    }
  }
  auto *Old = ArtPreset.Get();
  ArtPreset = P;
  if (ApplyArtDirection())
    return true;
  ArtPreset = Old;
  return false;
}
