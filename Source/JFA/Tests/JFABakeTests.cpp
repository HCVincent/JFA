#if WITH_EDITOR
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "LivingVinesStaticBaker.h"
#include "Materials/MaterialInterface.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFABakedAsset,
                                 "JFA.Bake.SavedSnapshotContract",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)
bool FJFABakedAsset::RunTest(const FString &) {
  auto &Registry =
      FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry")
          .Get();
  TArray<FAssetData> Assets;
  Registry.GetAssetsByPath(TEXT("/LivingVines/Art/Baked"), Assets, true);
  int Checked = 0;
  int32 Early = 0, Mature = 0, Partial = 0;
  for (auto A : Assets) {
    auto M = Cast<UStaticMesh>(A.GetAsset());
    if (!M)
      continue;
    ++Checked;
    auto RD = M->GetRenderData();
    TestNotNull(TEXT("saved snapshot has built render data"), RD);
    if (!RD || RD->LODResources.IsEmpty())
      return false;
    auto &L = RD->LODResources[0];
    TestTrue(TEXT("nonempty source-independent geometry"),
             L.GetNumTriangles() > 0);
    TestEqual(TEXT("stem and leaf material slots persist"),
              M->GetStaticMaterials().Num(), 2);
    bool Static = true;
    for (auto S : M->GetStaticMaterials()) {
      if (!S.MaterialInterface) {
        Static = false;
        continue;
      }
      TArray<FMaterialParameterInfo> P;
      TArray<FGuid> G;
      S.MaterialInterface->GetAllTextureParameterInfo(P, G);
      for (auto I : P) {
        UTexture *T = nullptr;
        S.MaterialInterface->GetTextureParameterValue(I, T);
        Static &=
            I.Name != TEXT("PlantState") && !Cast<UTextureRenderTarget2D>(T);
      }
    }
    TestTrue(TEXT("materials do not carry any live plant render target"),
             Static);
    auto Body = M->GetBodySetup();
    TestNotNull(TEXT("saved collision setup"), Body);
    if (Body) {
      TestEqual(TEXT("only mature example requests a simple box"),
                Body->AggGeom.BoxElems.Num(),
                M->GetName() == TEXT("SM_Mature") ? 1 : 0);
      TestEqual(
          TEXT("disabled collision cannot fall back to complex leaf triangles"),
          int(Body->CollisionTraceFlag), int(CTF_UseSimpleAsComplex));
    }
    bool Finite = true;
    auto &VB = L.VertexBuffers;
    int ChangedColors = 0;
    FColor First = VB.ColorVertexBuffer.VertexColor(0);
    for (uint32 I = 0; I < VB.PositionVertexBuffer.GetNumVertices(); ++I) {
      FVector P(VB.PositionVertexBuffer.VertexPosition(I)),
          N(VB.StaticMeshVertexBuffer.VertexTangentZ(I)),
          T(VB.StaticMeshVertexBuffer.VertexTangentX(I));
      Finite &= !P.ContainsNaN() && !N.ContainsNaN() && !T.ContainsNaN() &&
                FMath::Abs(N.Size() - 1) < .03 && T.Size() > .9;
      if (VB.ColorVertexBuffer.VertexColor(I) != First)
        ++ChangedColors;
    }
    TestTrue(
        TEXT("all saved positions normals and tangents are finite and usable"),
        Finite);
    TestTrue(TEXT("per-leaf maturity and color survive vertex serialization"),
             ChangedColors > 0);
    if (M->GetName() == TEXT("SM_Early"))
      Early = L.GetNumTriangles();
    if (M->GetName() == TEXT("SM_Mature"))
      Mature = L.GetNumTriangles();
    if (M->GetName() == TEXT("SM_Partial"))
      Partial = L.GetNumTriangles();
  }
  TestEqual(TEXT("exactly three accepted snapshots installed"), Checked, 3);
  TestTrue(TEXT("growth and actual clearing produce distinct saved amounts"),
           Mature > Early && Mature > Partial && Early > 0 && Partial > 0);
  FLivingVineBakeInfo Info;
  FString Error;
  TestNull(TEXT("missing source cannot produce an asset"),
           ULivingVinesStaticBaker::BakeField(nullptr,
                                              TEXT("/Game/InvalidBake"), false,
                                              nullptr, nullptr, Info, Error));
  TestFalse(TEXT("missing source explains the error"), Error.IsEmpty());
  return true;
}

#endif
