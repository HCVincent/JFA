#include "Camera/CameraActor.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "LivingVineField.h"
#include "LivingVineTimeline.h"
#include "LivingVinesAudit.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "MovieScene.h"
#include "PCGComponent.h"
#include "Sections/MovieSceneFloatSection.h"
#include "TextureResource.h"
#include "Tracks/MovieSceneFloatTrack.h"
#if WITH_EDITOR
#include "LivingVinesTimelineAssets.h"
#endif
namespace {
TArray<FFloat16Color> TimelineState(ALivingVineField *F) {
  FlushRenderingCommands();
  TArray<FFloat16Color> V;
  if (F && F->GetPlantStateTexture())
    F->GetPlantStateTexture()
        ->GameThread_GetRenderTargetResource()
        ->ReadFloat16Pixels(V);
  return V;
}
} // namespace
void ALivingVinesAudit::TimelineTick() {
  auto Shot = [&](const TCHAR *Name) {
    FScreenshotRequest::RequestScreenshot(
        FPaths::ProjectSavedDir() /
            FString::Printf(TEXT("LivingVinesTimeline/%s.png"), Name),
        false, false);
  };
  auto Finish = [&]() {
    IFileManager::Get().MakeDirectory(
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesTimeline")), true);
    FFileHelper::SaveStringToFile(
        Report,
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesTimeline/audit.txt")));
    FFileHelper::SaveStringToFile(
        TimelineCSV,
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesTimeline/gpu.csv")));
    UE_LOG(LogTemp, Display, TEXT("LIVING_TIMELINE_COMPLETE %s checks=%d"),
           Passed ? TEXT("PASS") : TEXT("FAIL"), Checks);
    FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
  };
  auto Sample = [&]() {
    FTimelineSample S;
    S.Time = A->GetSimulationTime();
    S.State = TimelineState(A);
    S.Nodes = A->Nodes;
    S.Keys = A->DevelopmentKeys;
    S.Leaves = A->LeafTransforms;
    S.LeafNodes = A->LeafNodes;
    TimelineSamples.Add(S);
    Check(S.State.Num() == 65536,
          TEXT("recording samples actual complete GPU state atlas"));
  };
  auto Advance = [&](int Ticks) {
    for (int I = 0; I < Ticks; ++I)
      A->Tick(1.f / 60);
  };
  auto Compare = [&](int I) {
    auto &S = TimelineSamples[I];
    auto V = TimelineState(A);
    bool Same = V.Num() == S.State.Num();
    double Error = 0;
    if (Same)
      for (int K = 0; K < V.Num(); ++K) {
        auto P = V[K].GetFloats(), Q = S.State[K].GetFloats();
        Error = FMath::Max(
            Error,
            double(FMath::Max(
                FMath::Max(FMath::Abs(P.R - Q.R), FMath::Abs(P.G - Q.G)),
                FMath::Max(FMath::Abs(P.B - Q.B), FMath::Abs(P.A - Q.A)))));
      }
    Check(
        Same && Error == 0,
        TEXT(
            "replay GPU life birth age and unfolding match recording exactly"));
    Check(A->Nodes == S.Nodes && A->DevelopmentKeys == S.Keys &&
              A->LeafNodes == S.LeafNodes,
          TEXT("replay node geometry ancestry identities and leaf selection "
               "are exact"));
    bool Leaves = A->LeafTransforms.Num() == S.Leaves.Num();
    for (int K = 0; Leaves && K < S.Leaves.Num(); ++K)
      Leaves &= A->LeafTransforms[K].Equals(S.Leaves[K], 0);
    Check(Leaves,
          TEXT("replay local leaf transforms are exactly deterministic"));
    TimelineCSV += FString::Printf(TEXT("%.7f,%.9f,%d,%d\n"), S.Time, Error,
                                   A->Nodes.Num(), A->LeafTransforms.Num());
  };
  const bool Create =
      FParse::Param(FCommandLine::Get(), TEXT("LivingVinesTimelineCreate"));
  if (Frame == 10) {
    for (TActorIterator<ALivingVineField> It(GetWorld()); It; ++It) {
      if (It->ActorHasTag(TEXT("AreaA")))
        A = *It;
      if (It->ActorHasTag(TEXT("AreaB")))
        B = *It;
    }
    Check(A && B, TEXT("timeline source fields loaded"));
    if (!A || !B) {
      Finish();
      return;
    }
    A->SetActorTickEnabled(false);
    B->SetActorTickEnabled(false);
    B->ResetSimulation();
    B->SetPaused(true);
    B->Tick(0);
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
      if (It->ActorHasTag(TEXT("QualityWide")))
        GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
    for (auto Pair :
         {TPair<const TCHAR *, int>(TEXT("r.AntiAliasingMethod"), 1),
          {TEXT("r.Lumen.DiffuseIndirect.Allow"), 0},
          {TEXT("r.Lumen.Reflections.Allow"), 0},
          {TEXT("r.EyeAdaptationQuality"), 0},
          {TEXT("r.VolumetricFog.TemporalReprojection"), 0},
          {TEXT("r.Test.FreezeTemporalSequences"), 1}})
      IConsoleManager::Get().FindConsoleVariable(Pair.Key)->Set(Pair.Value,
                                                                ECVF_SetByCode);
    A->Timeline = nullptr;
    A->InitialPlantLocations = {A->InitialPlantLocations[0]};
    A->GrowthSpeed = 1;
    A->SetRecoveryMode(true);
    Check(A->BeginRecording(),
          TEXT("recording snapshots full morphology guides support transform "
               "and random seed"));
    PointA =
        A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);
  }
  if (!A)
    return;
  if (Frame == 30) {
    Advance(90);
    Sample();
    Shot(TEXT("record-young"));
  }
  if (Frame == 60) {
    Advance(390);
    Sample();
    Shot(TEXT("record-mature"));
  }
  if (Frame == 90) {
    Advance(1);
    Check(A->ClearAtWorldPosition(PointA + FVector(0, 0, 190), 90),
          TEXT("recorded partial clear accepted"));
    Advance(59);
    Sample();
    Shot(TEXT("record-partial"));
  }
  if (Frame == 120) {
    Advance(1);
    A->SetRecoveryMode(false);
    Advance(299);
    Sample();
    Shot(TEXT("record-recovered"));
  }
  if (Frame == 150) {
    Advance(1);
    A->SetRecoveryMode(true);
    Check(A->ClearAtWorldPosition(PointA, 10000),
          TEXT("recorded full clear accepted"));
    Advance(59);
    Sample();
    Shot(TEXT("record-empty"));
  }
  if (Frame == 180) {
    Advance(1);
    Check(A->PlantAtWorldPosition(PointA),
          TEXT("recorded replant reclaims cleared root capacity"));
    A->SetRootLimit(6);
    Advance(179);
    Sample();
    Shot(TEXT("record-replant"));
  }
  if (Frame == 210) {
    AuditTake = A->EndRecording();
    Check(AuditTake && AuditTake->DurationTicks == 1080 &&
              AuditTake->Events.Num() >= 10,
          TEXT("recorded recipe has fixed ticks and ordered plant clear mode "
               "limit events"));
    FString E;
    Check(AuditTake && AuditTake->Validate(E),
          TEXT("finished timeline schema valid"));
    if (!AuditTake) {
      Finish();
      return;
    }
    if (Create) {
#if WITH_EDITOR
      FString Path;
      FParse::Value(FCommandLine::Get(), TEXT("LivingVinesTimelineOutput="),
                    Path);
      if (Path.IsEmpty())
        Path = TEXT("/LivingVines/Art/Timelines/DA_GardenTake");
      auto Saved =
          ULivingVinesTimelineAssets::SaveRecording(AuditTake, Path, E);
      Check(Saved && E.IsEmpty(),
            TEXT("finished recording saved as persistent DataAsset"));
      if (Saved)
        AuditTake = Saved;
      Check(!ULivingVinesTimelineAssets::SaveRecording(AuditTake, Path, E) &&
                E.Contains(TEXT("preserved")),
            TEXT("existing recording asset is never overwritten"));
#else
      Check(false, TEXT("editor required for recording asset save"));
#endif
    } else {
      auto Loaded = LoadObject<ULivingVineTimeline>(
          nullptr,
          TEXT("/LivingVines/Art/Timelines/DA_GardenTake.DA_GardenTake"));
      Check(Loaded && Loaded->Events.Num() == AuditTake->Events.Num() &&
                Loaded->RandomSeed == AuditTake->RandomSeed,
            TEXT("cold saved recording loads without source actor references"));
      if (Loaded)
        AuditTake = Loaded;
    }
    Check(A->SetTimeline(AuditTake),
          TEXT("saved timeline applied to source field"));
    Check(A->SeekTimeline(18), TEXT("absolute forward seek succeeds"));
    Compare(5);
    Shot(TEXT("replay-replant"));
  }
  if (Frame == 240) {
    Check(A->SeekTimeline(1.5), TEXT("backward seek discards future coverage "
                                     "and reconstructs young plant"));
    Compare(0);
    Shot(TEXT("replay-young"));
  }
  if (Frame == 270) {
    A->GrowthSpeed = 4;
    A->SetPaused(false);
    Check(A->SeekTimeline(8),
          TEXT("absolute timeline ignores runtime speed and pause state"));
    Compare(1);
    Shot(TEXT("replay-mature"));
  }
  if (Frame == 300) {
    Check(A->SeekTimeline(9),
          TEXT("saved clear stroke and random seed replay"));
    Compare(2);
    Shot(TEXT("replay-partial"));
  }
  if (Frame == 330) {
    Check(A->SeekTimeline(14),
          TEXT("random recovery reproduces recorded motion"));
    Compare(3);
    Shot(TEXT("replay-recovered"));
  }
  if (Frame == 360) {
    Check(A->SeekTimeline(15), TEXT("saved full removal replay"));
    Compare(4);
    Shot(TEXT("replay-empty"));
  }
  if (Frame == 390) {
    Check(A->SeekTimeline(1.5) && A->SeekTimeline(18) && A->SeekTimeline(8),
          TEXT("repeated out of order jumps are accepted"));
    Compare(1);
    auto Before = TimelineState(A);
    int RootsBefore = A->GetActiveRootCount(), LimitBefore = A->RootLimit;
    bool ModeBefore = A->KeepCleared;
    A->SetPaused(false);
    Check(!A->PlantAtWorldPosition(PointA) &&
              !A->ClearAtWorldPosition(PointA, 10000) && !A->SetRootLimit(2) &&
              !A->ApplyArtDirection(),
          TEXT("playback rejects unrecorded planting clearing limit and "
               "morphology edits"));
    A->SetRecoveryMode(!ModeBefore);
    A->ResetSimulation();
    Check(A->GetActiveRootCount() == RootsBefore &&
              A->RootLimit == LimitBefore && A->KeepCleared == ModeBefore,
          TEXT("playback mode and reset guards preserve saved configuration"));
    Check(!A->SeekTimeline(-1) && !A->SeekTimeline(NAN),
          TEXT("invalid time inputs rejected"));
    Check(TimelineState(A).Num() == Before.Num() &&
              FMemory::Memcmp(TimelineState(A).GetData(), Before.GetData(),
                              Before.Num() * sizeof(FFloat16Color)) == 0,
          TEXT("failed seek preserves actual GPU state"));
  }
  if (Frame == 420) {
    auto Sequence = NewObject<ULevelSequence>(this);
    Sequence->Initialize();
    auto Scene = Sequence->GetMovieScene();
    Scene->SetTickResolutionDirectly(FFrameRate(60, 1));
    Scene->SetDisplayRate(FFrameRate(60, 1));
    Scene->SetPlaybackRange(0, 1081);
    FGuid Binding = Scene->AddPossessable(TEXT("Plant"), A->GetClass());
    Sequence->BindPossessableObject(Binding, *A, GetWorld());
    auto Track = Scene->AddTrack<UMovieSceneFloatTrack>(Binding);
    Track->SetPropertyNameAndPath(TEXT("SequenceTime"), TEXT("SequenceTime"));
    auto Section = NewObject<UMovieSceneFloatSection>(Track);
    Track->AddSection(*Section);
    Section->SetRange(TRange<FFrameNumber>::All());
    auto Channel =
        Section->GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
    Channel->AddLinearKey(FFrameNumber(0), 0);
    Channel->AddLinearKey(FFrameNumber(1080), 18);
    if (!Create) {
      Sequence = LoadObject<ULevelSequence>(
          nullptr,
          TEXT("/LivingVines/Examples/Sequences/LS_GardenTake.LS_GardenTake"));
      Check(Sequence && Sequence->GetMovieScene()->GetPossessableCount() == 1,
            TEXT("cold saved LevelSequence asset loads in the current world"));
      if (!Sequence) {
        Finish();
        return;
      }
    }
    ALevelSequenceActor *Actor = nullptr;
    AuditSequence = ULevelSequencePlayer::CreateLevelSequencePlayer(
        GetWorld(), Sequence, FMovieSceneSequencePlaybackSettings(), Actor);
    Check(AuditSequence != nullptr,
          TEXT("standard LevelSequence player and native Float track created"));
    if (AuditSequence)
      AuditSequence->SetPlaybackPosition(
          FMovieSceneSequencePlaybackParams(8.f, EUpdatePositionMethod::Jump));
    Check(FMath::IsNearlyEqual(A->GetSimulationTime(), 8.f),
          TEXT("Sequencer property setter drives actual simulation time"));
    Compare(1);
    Shot(TEXT("sequencer-mature"));
  }
  if (Frame == 450) {
    if (AuditSequence)
      AuditSequence->SetPlaybackPosition(
          FMovieSceneSequencePlaybackParams(1.5f, EUpdatePositionMethod::Jump));
    Check(FMath::IsNearlyEqual(A->GetSimulationTime(), 1.5f),
          TEXT("Sequencer backward jump reconstructs GPU state"));
    Compare(0);
    Shot(TEXT("sequencer-young"));
  }
  if (Frame == 470) {
    auto C = GetWorld()->SpawnActor<ALivingVineField>();
    C->SetActorTickEnabled(false);
    for (int Rate : {30, 120}) {
      Check(C->SetTimeline(AuditTake) && C->BeginRecording(),
            TEXT("variable frame-rate recording configured from saved recipe"));
      C->GrowthSpeed = 4;
      for (int I = 0; I < Rate * 2; ++I)
        C->Tick(1.f / Rate);
      auto V = TimelineState(C);
      auto &S = TimelineSamples[1];
      bool Same = V.Num() == S.State.Num() && C->Nodes == S.Nodes &&
                  C->DevelopmentKeys == S.Keys;
      if (Same)
        Same = FMemory::Memcmp(V.GetData(), S.State.GetData(),
                               V.Num() * sizeof(FFloat16Color)) == 0;
      Check(
          FMath::IsNearlyEqual(C->GetSimulationTime(), 8.f) && Same,
          TEXT(
              "30/120FPS at4x speed preserves exact per-tick GPU development"));
      C->EndRecording();
    }
    C->Destroy();
  }
  if (Frame == 480) {
    Check(B->GetActiveRootCount() == 0 && RootLife(B) == 0,
          TEXT("timeline leaves the independent field unchanged"));
    Finish();
  }
}
