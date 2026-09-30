#if WITH_EDITOR
#include "Channels/MovieSceneFloatChannel.h"
#include "LevelSequence.h"
#include "LivingVineTimeline.h"
#include "Misc/AutomationTest.h"
#include "MovieScene.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Tracks/MovieSceneFloatTrack.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFATimelineAsset,
                                 "JFA.Timeline.SavedRecipeAndSequence",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)
bool FJFATimelineAsset::RunTest(const FString &) {
  auto Take = LoadObject<ULivingVineTimeline>(
      nullptr, TEXT("/LivingVines/Art/Timelines/DA_GardenTake.DA_GardenTake"));
  TestNotNull(TEXT("saved recipe loads without a source actor"), Take);
  if (!Take)
    return false;
  FString Error;
  TestTrue(TEXT("cold saved recipe validates"), Take->Validate(Error));
  TestEqual(TEXT("duration persists at 60 fixed ticks per second"),
            Take->DurationTicks, 1080);
  TestEqual(TEXT("all interaction events persist"), Take->Events.Num(), 10);
  TestTrue(TEXT("preset is owned by recipe and preserves its settings"),
           Take->Preset && Take->Preset->GetOuter() == Take);
  TestTrue(TEXT("resolved direction and exclusion guides persist"),
           Take->Guides.Num() > 0);
  auto Copy = DuplicateObject<ULivingVineTimeline>(Take, GetTransientPackage());
  Copy->FormatVersion = 99;
  TestFalse(TEXT("unknown format rejected"), Copy->Validate(Error));
  Copy->FormatVersion = 1;
  Copy->ValidCapture = false;
  TestFalse(TEXT("overflowed recording cannot masquerade as complete"),
            Copy->Validate(Error));
  Copy->ValidCapture = true;
  auto Events = Copy->Events;
  Copy->Events[1].Tick = -1;
  TestFalse(TEXT("unordered events rejected"), Copy->Validate(Error));
  Copy->Events = Events;
  Copy->Events[0].Value = NAN;
  TestFalse(TEXT("nonfinite event rejected"), Copy->Validate(Error));
  Copy->Events = Events;
  Copy->RootLimit = 33;
  TestFalse(TEXT("root budget rejected"), Copy->Validate(Error));
  Copy->RootLimit = Take->RootLimit;
  Copy->DurationTicks = 36001;
  TestFalse(TEXT("oversized replay budget rejected"), Copy->Validate(Error));
  Copy->DurationTicks = 1080;
  Copy->FieldTransform.SetScale3D(FVector(1, 2, 1));
  TestFalse(TEXT("nonuniform transform rejected"), Copy->Validate(Error));
  Copy->FieldTransform = Take->FieldTransform;
  TestTrue(TEXT("repairing invalid values restores valid saved recipe"),
           Copy->Validate(Error));
  auto Sequence = LoadObject<ULevelSequence>(
      nullptr,
      TEXT("/LivingVines/Examples/Sequences/LS_GardenTake.LS_GardenTake"));
  TestNotNull(TEXT("saved native LevelSequence loads"), Sequence);
  if (!Sequence)
    return false;
  auto Scene = Sequence->GetMovieScene();
  TestEqual(TEXT("one field binding"), Scene->GetPossessableCount(), 1);
  if (Scene->GetPossessableCount() != 1)
    return false;
  auto Track = Scene->FindTrack<UMovieSceneFloatTrack>(
      Scene->GetPossessable(0).GetGuid(), TEXT("SequenceTime"));
  TestNotNull(TEXT("ordinary float property track"), Track);
  if (!Track)
    return false;
  TestEqual(TEXT("exact native property path"), Track->GetPropertyPath().ToString(),
            FString(TEXT("SequenceTime")));
  TestEqual(TEXT("single animation section"), Track->GetAllSections().Num(), 1);
  if (Track->GetAllSections().Num() != 1)
    return false;
  auto Section = Cast<UMovieSceneFloatSection>(Track->GetAllSections()[0]);
  TestNotNull(TEXT("float section persisted"), Section);
  if (!Section)
    return false;
  auto Channel =
      Section->GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
  auto Keys = Channel->GetData();
  TestEqual(TEXT("start and end keys persist"), Keys.GetTimes().Num(), 2);
  if (Keys.GetTimes().Num() == 2) {
    TestEqual(TEXT("start tick"), Keys.GetTimes()[0].Value, 0);
    TestEqual(TEXT("end tick"), Keys.GetTimes()[1].Value, 1080);
    TestEqual(TEXT("end time"), Keys.GetValues()[1].Value, 18.f);
  }
  return true;
}
#endif
