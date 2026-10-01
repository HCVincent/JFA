#include "LivingVineTimeline.h"
#include "LivingVineSupportData.h"
bool ULivingVineTimeline::Validate(FString &Error) const {
  Error.Reset();
  if (!ValidCapture) {
    Error = TEXT("Recording exceeded its event budget and cannot be replayed "
                 "completely.");
    return false;
  }
  if (FormatVersion != 1) {
    Error = TEXT("Unsupported LivingVines timeline format version.");
    return false;
  }
  JFA::FSurfaceAtlas CheckedAtlas;
  if (!Support || !Support->LoadAtlas(CheckedAtlas, Error) || !Preset ||
      !Preset->Validate(Error)) {
    if (Error.IsEmpty())
      Error =
          TEXT("Timeline requires valid baked support and saved art preset.");
    return false;
  }
  FVector S = FieldTransform.GetScale3D();
  if (FieldTransform.ContainsNaN() || S.X <= 0 ||
      !FMath::IsNearlyEqual(S.X, S.Y, .0001) ||
      !FMath::IsNearlyEqual(S.X, S.Z, .0001) ||
      !FieldTransform.GetRotation().IsNormalized()) {
    Error = TEXT("Timeline transform requires finite positive uniform scale "
                 "and a normalized rotation.");
    return false;
  }
  if (DurationTicks < 0 || DurationTicks > 36000 || Events.Num() > 4096 ||
      RootLimit < 1 || RootLimit > 32 || InitialRoots.Num() > RootLimit ||
      !LeafMesh || !LeafMeshB || !StemMaterial || !LeafMaterial || LeafVariants.Num()>6 || LeafVariants.Contains(nullptr)) {
    Error = TEXT("Invalid timeline duration, event/root budget or required "
                 "appearance assets.");
    return false;
  }
  if (!FMath::IsFinite(LeafUnfoldSeconds) || LeafUnfoldSeconds < .1f ||
      LeafUnfoldSeconds > 30 || !FMath::IsFinite(Wind) || Wind < 0 ||
      Wind > .75f || !FMath::IsFinite(LeafScale) || LeafScale < .05f ||
      LeafScale > 3 || !FMath::IsFinite(PickTolerance) || PickTolerance < .1f ||
      PickTolerance > 100) {
    Error = TEXT("Invalid saved development or pick parameters.");
    return false;
  }
  for (auto P : InitialRoots)
    if (P.ContainsNaN()) {
      Error = TEXT("Invalid initial root.");
      return false;
    }
  for (auto G : Guides)
    if (!G.Validate(Error))
      return false;
  int32 Previous = 0;
  for (auto E : Events) {
    if (E.Tick < Previous || E.Tick > DurationTicks ||
        E.LocalPosition.ContainsNaN() || !FMath::IsFinite(E.Value) ||
        uint8(E.Kind) > uint8(ELivingVineEventKind::RootLimit) ||
        (E.Kind == ELivingVineEventKind::Clear && E.Value <= 0) ||
        (E.Kind == ELivingVineEventKind::RecoveryMode && E.Value != 0 &&
         E.Value != 1) ||
        (E.Kind == ELivingVineEventKind::RootLimit &&
         (E.Value < 1 || E.Value > 32 ||
          E.Value != FMath::RoundToFloat(E.Value)))) {
      Error = TEXT("Invalid or unordered timeline event.");
      return false;
    }
    Previous = E.Tick;
  }
  return true;
}
