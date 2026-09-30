#include "HAL/FileManager.h"
#include "Math/Float16.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Rendering/StaticMeshVertexBuffer.h"
#include "VineDevelopment.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPlantDevelopmentGPU,
                                 "JFA.Development.BirthAgeAndPoseGPU",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)
bool FPlantDevelopmentGPU::RunTest(const FString &) {
  using namespace LivingVinesDevelopment;
  TArray<FVector2f> Keys = {{7, 0}, {7, 1}, {9, 0}, {7, 3}, {7, 4}};
  TArray<FVector4f> Previous = {FVector4f(7, 0, 2, 1), FVector4f(7, 1, 1, 1),
                                FVector4f(7, 2, 20, 1), FVector4f(7, 3, 3, 1),
                                FVector4f(7, 4, 0, 0)};
  TArray<FVector4f> States = {FVector4f(1, 1, 0, 1), FVector4f(1, 1, 0, 1),
                              FVector4f(1, 1, 0, 1), FVector4f(0, 0, 0, 1),
                              FVector4f(.2f, .2f, 0, 1)};
  auto R = ReadbackProbe(States, Previous, Keys, .5f, 2.8f);
  TestTrue(TEXT("real RHI age and pose readback"), R.Ready);
  if (!R.Ready)
    return false;
  const float Expected[] = {2.5f, 1.5f, .5f, 0, .5f};
  FString CSV = TEXT("node,age,open,pose_error_cm\n");
  for (int I = 0; I < Keys.Num(); ++I) {
    TestEqual(TEXT("birth age handles prior state, identity reuse and retreat"),
              R.Ages[I].Z, Expected[I]);
    TestTrue(TEXT("unfold is bounded"),
             R.States[I].W >= 0 && R.States[I].W <= 1);
    auto P = LeafPosition(FVector(8, 3, .4), FVector2D(.7, .8), R.States[I].W,
                          R.States[I].X, 1.3f, .35f, .7f);
    double E = FVector::Distance(
        P, FVector(R.Positions[I].X, R.Positions[I].Y, R.Positions[I].Z));
    TestTrue(TEXT("CPU bake pose matches HLSL pose within0.00002cm"),
             E < .00002);
    CSV += FString::Printf(TEXT("%d,%.8f,%.8f,%.9f\n"), I, R.Ages[I].Z,
                           R.States[I].W, E);
  }
  auto Paused = ReadbackProbe(R.States, R.Ages, Keys, 0, 2.8f);
  TestTrue(TEXT("paused readback available"), Paused.Ready);
  if (Paused.Ready)
    for (int I = 0; I < Keys.Num(); ++I)
      TestEqual(TEXT("pause does not advance existing age"), Paused.Ages[I].Z,
                R.Ages[I].Z);
  auto Mature = ReadbackProbe(R.States, R.Ages, Keys, 5, 2.8f);
  TestTrue(TEXT("mature readback"), Mature.Ready);
  if (Mature.Ready)
    TestEqual(TEXT("established leaves fully unfold"), Mature.States[0].W, 1.f);
  TArray<FVector2f> Reordered = Keys;
  Swap(Reordered[0], Reordered[1]);
  auto Moved =
      ReadbackProbe(States, Previous, Reordered, .5f, 2.8f, {1, 0, 2, 3, 4});
  TestTrue(TEXT("actual GPU identity remap available"), Moved.Ready);
  if (Moved.Ready) {
    TestEqual(TEXT("moving surviving node retains its prior age"),
              Moved.Ages[0].Z, 1.5f);
    TestEqual(TEXT("other remapped node retains independent age"),
              Moved.Ages[1].Z, 2.5f);
  }
  IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")),
                                    true);
  FFileHelper::SaveStringToFile(
      CSV, *(FPaths::ProjectSavedDir() / TEXT("JFA/development-gpu.csv")));
  return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPackedStemIdentityGPU,
                                 "JFA.Development.PackedStemIdentityGPU",
                                 EAutomationTestFlags::EditorContext |
                                     EAutomationTestFlags::EngineFilter)
bool FPackedStemIdentityGPU::RunTest(const FString &) {
  using namespace LivingVinesDevelopment;
  FStaticMeshVertexBuffer Buffer;
  Buffer.Init(65536, 2);
  TestFalse(TEXT("same half precision UV storage as ProceduralMeshComponent"),
            Buffer.GetUseFullPrecisionUVs());
  TArray<FVector2f> UVs;
  int Aliases = 0;
  for (int I = 0; I < 65536; ++I) {
    Buffer.SetVertexUV(I, 1, FVector2f(EncodeStemStateIndex(I)));
    UVs.Add(Buffer.GetVertexUV(I, 1));
    float Legacy = FFloat16((I + .5f) / 8192.f).GetFloat();
    Aliases += FMath::Abs(Legacy * 8192 - (I + .5f)) > .01f;
  }
  TestTrue(TEXT("legacy normalized UV loses texel centers at scale"),
           Aliases > 50000);
  auto R = ReadbackPackedIndices(UVs);
  TestEqual(TEXT("real GPU decoded complete 65536 node atlas"), R.Num(), 65536);
  if (R.Num() != 65536)
    return false;
  int Errors = 0;
  float MaxUVError = 0;
  for (int I = 0; I < 65536; ++I) {
    Errors += R[I].X != I;
    MaxUVError =
        FMath::Max(MaxUVError, FMath::Abs(R[I].Y - (I % 8192 + .5f) / 8192.f));
    MaxUVError =
        FMath::Max(MaxUVError, FMath::Abs(R[I].Z - (I / 8192 + .5f) / 8.f));
  }
  TestEqual(TEXT("no GPU identity alias across rows and byte boundaries"),
            Errors, 0);
  TestEqual(TEXT("exact texel centers after half precision storage"),
            MaxUVError, 0.f);
  FFileHelper::SaveStringToFile(
      FString::Printf(TEXT("count,legacy_center_aliases,packed_identity_errors,"
                           "max_uv_error\n65536,%d,%d,%.9f\n"),
                      Aliases, Errors, MaxUVError),
      *(FPaths::ProjectSavedDir() / TEXT("JFA/packed-stem-gpu.csv")));
  return true;
}
