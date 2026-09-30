#include "LivingVinesTimelineTool.h"
#include "LivingVineField.h"
#include "LivingVinesTimelineAssets.h"
void ALivingVinesTimelineTool::StartRecording() {
  Error.Reset();
  if (!SourceField || !SourceField->BeginRecording())
    Error = SourceField ? SourceField->TimelineError
                        : TEXT("Choose a source field.");
  else
    PendingTake = nullptr;
}
void ALivingVinesTimelineTool::FinishAndSave() {
  Error.Reset();
  if (!SourceField) {
    Error = TEXT("Choose a source field.");
    return;
  }
  if (SourceField->IsRecording())
    PendingTake = SourceField->EndRecording();
  auto R = PendingTake.Get();
  if (!R) {
    Error = TEXT("Start recording before finishing a take.");
    return;
  }
  SavedTake = ULivingVinesTimelineAssets::SaveRecording(R, NewAssetPath, Error);
}
