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
  if (AutoDefaultMaterialPair && SourceField && SourceField->LeafMaterial) {
    const auto Source = SourceField->LeafMaterial->GetPathName();
    if (Source.StartsWith(TEXT("/LivingVines/Materials/M_LV_ClimbingLeaf."))) {
      StaticStem = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
      StaticLeaf = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_ClimbingBakedLeaf.M_LV_ClimbingBakedLeaf"));
    } else if (Source.StartsWith(TEXT("/LivingVines/Materials/M_LV_OrganizedLeaf."))) {
      StaticStem = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
      StaticLeaf = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_OrganizedBakedLeaf.M_LV_OrganizedBakedLeaf"));
    } else if (Source.StartsWith(TEXT("/LivingVines/Materials/M_LV_CanopyLeaf."))) {
      StaticStem = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
      StaticLeaf = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_CanopyBakedLeaf.M_LV_CanopyBakedLeaf"));
    } else if (Source.StartsWith(TEXT("/LivingVines/Materials/M_LV_NaturalIvyLeaf."))) {
      StaticStem = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
      StaticLeaf = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedLeaf.M_LV_NaturalIvyBakedLeaf"));
    } else if (Source.StartsWith(TEXT("/LivingVines/Materials/M_LV_BotanicalLeaf."))) {
      StaticStem = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_BakedStem.M_LV_BakedStem"));
      StaticLeaf = LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_BakedLeaf.M_LV_BakedLeaf"));
    }
  }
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
