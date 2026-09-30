#include "LivingVinesTimelineAssets.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "LivingVineTimeline.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
ULivingVineTimeline *
ULivingVinesTimelineAssets::SaveRecording(ULivingVineTimeline *Source,
                                          const FString &Path, FString &Error) {
  Error.Reset();
  if (!Source || !Source->Validate(Error)) {
    if (Error.IsEmpty())
      Error = TEXT("Finish a valid recording before saving.");
    return nullptr;
  }
  FString Reason;
  if (!FPackageName::IsValidLongPackageName(Path, true) ||
      !(Path.StartsWith(TEXT("/Game/")) ||
        Path.StartsWith(TEXT("/LivingVines/")))) {
    Error = TEXT("Choose a new /Game or /LivingVines asset package path. ") +
            Reason;
    return nullptr;
  }
  FString File = FPackageName::LongPackageNameToFilename(
      Path, FPackageName::GetAssetPackageExtension());
  if (FindObject<UPackage>(nullptr, *Path) ||
      FPackageName::DoesPackageExist(Path) ||
      IFileManager::Get().FileExists(*File)) {
    Error = TEXT("Existing timeline asset is preserved; choose a new path.");
    return nullptr;
  }
  auto Package = CreatePackage(*Path);
  auto Saved = DuplicateObject<ULivingVineTimeline>(
      Source, Package, *FPackageName::GetLongPackageAssetName(Path));
  Saved->SetFlags(RF_Public | RF_Standalone);
  Saved->ClearFlags(RF_Transient);
  Saved->Preset = DuplicateObject<ULivingVineArtPreset>(Source->Preset, Saved);
  Saved->Preset->ClearFlags(RF_Transient | RF_Standalone);
  FSavePackageArgs Args;
  Args.TopLevelFlags = RF_Public | RF_Standalone;
  if (!UPackage::SavePackage(Package, Saved, *File, Args)) {
    Error = TEXT("Timeline save failed.");
    return nullptr;
  }
  FAssetRegistryModule::AssetCreated(Saved);
  return Saved;
}
