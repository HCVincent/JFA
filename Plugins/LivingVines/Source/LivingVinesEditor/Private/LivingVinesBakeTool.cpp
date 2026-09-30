#include "LivingVinesBakeTool.h"
#include "LivingVineField.h"
#include "Materials/MaterialInterface.h"
ALivingVinesBakeTool::ALivingVinesBakeTool() {
  bIsEditorOnlyActor = true;
  StaticStem = LoadObject<UMaterialInterface>(
      nullptr, TEXT("/LivingVines/Materials/M_LV_BakedStem.M_LV_BakedStem"));
  StaticLeaf = LoadObject<UMaterialInterface>(
      nullptr, TEXT("/LivingVines/Materials/M_LV_BakedLeaf.M_LV_BakedLeaf"));
}
void ALivingVinesBakeTool::Bake() {
  LastBakedMesh = ULivingVinesStaticBaker::BakeField(
      SourceField, AssetPath, SimpleCollision, StaticStem, StaticLeaf, Result,
      Error);
  if (!LastBakedMesh) {
    UE_LOG(LogTemp, Error, TEXT("LIVING_BAKE_FAILED %s"), *Error);
  } else {
    UE_LOG(LogTemp, Display, TEXT("LIVING_BAKE_SAVED %s stems=%d leaves=%d"),
           *AssetPath, Result.StemTriangles, Result.VisibleLeaves);
  }
}
