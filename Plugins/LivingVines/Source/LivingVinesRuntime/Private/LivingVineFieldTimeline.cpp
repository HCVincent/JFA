#include "Engine/TextureRenderTarget2D.h"
#include "LivingVineField.h"
#include "PCGComponent.h"
#include "RenderingThread.h"
void ALivingVineField::RecordEvent(ELivingVineEventKind Kind, FVector P,
                                   float Value) {
  if (!Recording || ApplyingTimeline)
    return;
  if (Recording->Events.Num() >= 4096) {
    Recording->ValidCapture = false;
    TimelineError = TEXT(
        "Recording reached4096events; finish recording before adding more.");
    SetPaused(true);
    return;
  }
  FLivingVineTimelineEvent E;
  E.Tick = int32(Clock.Tick);
  E.Kind = Kind;
  E.LocalPosition = GetActorTransform().InverseTransformPosition(P);
  E.Value = Value;
  Recording->Events.Add(E);
  Recording->DurationTicks = E.Tick;
}
bool ALivingVineField::BeginRecording() {
  TimelineError.Reset();
  Recording = nullptr;
  Timeline = nullptr;
  LoadedTimeline = nullptr;
  if (!PlantDevelopment || !SupportData || !RefreshArtDirection() ||
      !ResolvedArt) {
    TimelineError = TEXT("Recording requires a developed field with valid "
                         "support and art preset.");
    return false;
  }
  if (!EnsureSimulationReady()) {
    TimelineError = ArtDirectionError + SupportError;
    return false;
  }
  auto R = NewObject<ULivingVineTimeline>(this);
  R->FieldTransform = GetActorTransform();
  R->Support = SupportData;
  R->DisplayMesh = DisplayMesh;
  R->Preset = DuplicateObject<ULivingVineArtPreset>(ResolvedArt, R);
  R->Guides = ActiveGuides;
  R->InitialRoots = InitialPlantLocations;
  R->RandomSeed = RandomSeed;
  R->RootLimit = RootLimit;
  R->KeepCleared = KeepCleared;
  R->LeafUnfoldSeconds = LeafUnfoldSeconds;
  R->Wind = LeafWindAmplitude;
  R->LeafScale = LeafScaleMultiplier;
  R->PickTolerance = SurfacePickTolerance;
  R->LeafMesh = LeafMesh;
  R->LeafMeshB = LeafMeshB ? LeafMeshB : LeafMesh;
  R->LeafVariants = LeafVariants;
  R->StemMaterial = StemMaterial;
  R->LeafMaterial = LeafMaterial;
  R->WallMaterial = WallMaterial;
  R->BarkMaterial = BarkMaterial;
  if (!R->Validate(TimelineError))
    return false;
  SetPaused(false);
  ResetSimulation();
  Submit(0);
  for (auto P : InitialPlantLocations)
    if (!PlantAtWorldPosition(GetActorTransform().TransformPosition(P))) {
      TimelineError = TEXT("Configured initial root could not be planted.");
      return false;
    }
  Submit(0);
  Recording = R;
  return true;
}
ULivingVineTimeline *ALivingVineField::EndRecording() {
  auto R = Recording.Get();
  if (R)
    R->DurationTicks = FMath::Min(int32(Clock.Tick), 36000);
  Recording = nullptr;
  SetPaused(true);
  return R;
}
bool ALivingVineField::SetTimeline(ULivingVineTimeline *Saved) {
  if (Saved && !Saved->Validate(TimelineError))
    return false;
  Recording = nullptr;
  Timeline = Saved;
  LoadedTimeline = nullptr;
  NextTimelineEvent = 0;
  if (!Saved)
    return true;
  return SeekTimeline(SequenceTime);
}
void ALivingVineField::SetSequenceTime(float Seconds) { SeekTimeline(Seconds); }
void ALivingVineField::AdvanceTimelineTicks(int32 Target) {
  while (Clock.Tick < uint64(Target)) {
    ++Clock.Tick;
    Submit(1);
  }
}
bool ALivingVineField::SeekTimeline(float Seconds) {
  TimelineError.Reset();
  if (SimulationEnding) {
    TimelineError = TEXT("Simulation is ending; timeline evaluation ignored.");
    return false;
  }
  if (ApplyingTimeline) {
    TimelineError = TEXT("Reentrant timeline seek.");
    return false;
  }
  if (!Timeline || Recording || !FMath::IsFinite(Seconds) || Seconds < 0 ||
      Seconds > 600 || !Timeline->Validate(TimelineError)) {
    if (TimelineError.IsEmpty())
      TimelineError = TEXT("Select a valid saved timeline and "
                           "seek0..600simulation seconds outside recording.");
    return false;
  }
  int32 Target = FMath::Min(FMath::FloorToInt(Seconds * 60 + 1.e-4f),
                            Timeline->DurationTicks);
  ApplyingTimeline = true;
  if (LoadedTimeline != Timeline || Target < int32(Clock.Tick)) {
    FlushRenderingCommands();
    SetActorTransform(Timeline->FieldTransform);
    SupportData = Timeline->Support;
    DisplayMesh = Timeline->DisplayMesh;
    ArtPreset = Timeline->Preset;
    LocalGuides = Timeline->Guides;
    UseSceneGuides = false;
    RandomSeed = Timeline->RandomSeed;
    RootLimit = Timeline->RootLimit;
    KeepCleared = Timeline->KeepCleared;
    InitialPlantLocations = Timeline->InitialRoots;
    PlantDevelopment = true;
    Cinematic = true;
    LeafUnfoldSeconds = Timeline->LeafUnfoldSeconds;
    LeafWindAmplitude = Timeline->Wind;
    LeafScaleMultiplier = Timeline->LeafScale;
    SurfacePickTolerance = Timeline->PickTolerance;
    if (LeafMesh != Timeline->LeafMesh || LeafMeshB != Timeline->LeafMeshB || LeafVariants != Timeline->LeafVariants ||
        LeafMaterial != Timeline->LeafMaterial) {
      Foliage->CleanupLocalImmediate(true);
      AssemblyGraph = nullptr;
    }
    LeafMesh = Timeline->LeafMesh;
    LeafMeshB = Timeline->LeafMeshB;
    LeafVariants = Timeline->LeafVariants;
    StemMaterial = Timeline->StemMaterial;
    LeafMaterial = Timeline->LeafMaterial;
    WallMaterial = Timeline->WallMaterial;
    BarkMaterial = Timeline->BarkMaterial;
    if (!EnsureSimulationReady()) {
      ApplyingTimeline = false;
      TimelineError = ArtDirectionError + SupportError;
      return false;
    }
    BindState(StateTexture);
    SetPaused(false);
    ResetSimulation();
    Submit(0);
    if (!Ready) {
      ApplyingTimeline = false;
      TimelineError = ArtDirectionError + SupportError;
      return false;
    }
    for (auto P : InitialPlantLocations)
      if (!PlantAtWorldPosition(GetActorTransform().TransformPosition(P))) {
        ApplyingTimeline = false;
        TimelineError =
            TEXT("Saved initial root cannot be recreated on its support.");
        return false;
      }
    LoadedTimeline = Timeline;
    NextTimelineEvent = 0;
  }
  SetPaused(false);
  while (Timeline->Events.IsValidIndex(NextTimelineEvent) &&
         Timeline->Events[NextTimelineEvent].Tick <= Target) {
    auto E = Timeline->Events[NextTimelineEvent++];
    AdvanceTimelineTicks(E.Tick);
    bool OK = true;
    FVector P = GetActorTransform().TransformPosition(E.LocalPosition);
    switch (E.Kind) {
    case ELivingVineEventKind::Plant:
      OK = PlantAtWorldPosition(P);
      break;
    case ELivingVineEventKind::BeginStroke:
      BeginClearStroke();
      break;
    case ELivingVineEventKind::Clear:
      OK = ClearAtWorldPosition(P, E.Value * GetActorScale3D().X);
      break;
    case ELivingVineEventKind::EndStroke:
      EndClearStroke();
      break;
    case ELivingVineEventKind::RecoveryMode:
      SetRecoveryMode(E.Value != 0);
      break;
    case ELivingVineEventKind::RootLimit:
      OK = SetRootLimit(FMath::RoundToInt(E.Value));
      break;
    }
    if (!OK) {
      ApplyingTimeline = false;
      SetPaused(true);
      TimelineError = FString::Printf(
          TEXT("Saved event%d at tick%d could not be replayed."),
          NextTimelineEvent - 1, E.Tick);
      return false;
    }
    Submit(0);
  }
  AdvanceTimelineTicks(Target);
  Submit(0);
  SetPaused(true);
  SequenceTime = Target / 60.f;
  ApplyingTimeline = false;
  return true;
}
