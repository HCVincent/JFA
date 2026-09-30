#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "LivingVineField.h"
#include "LivingVinesAudit.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "TextureResource.h"
#include "VineDevelopment.h"
namespace {
TArray<FFloat16Color> ReadState(ALivingVineField *F) {
  TArray<FFloat16Color> V;
  FlushRenderingCommands();
  if (F && F->GetPlantStateTexture())
    F->GetPlantStateTexture()
        ->GameThread_GetRenderTargetResource()
        ->ReadFloat16Pixels(V);
  return V;
}
FVector Center(ALivingVineField *F, int I) {
  auto S = F->Vines->GetProcMeshSection(0);
  FVector P = FVector::ZeroVector;
  if (!S || S->ProcVertexBuffer.Num() < (I + 1) * 13)
    return P;
  for (int K = 0; K < 12; ++K)
    P += S->ProcVertexBuffer[I * 13 + K].Position;
  return P / 12;
}
} // namespace
void ALivingVinesAudit::QualityTick() {
  auto Wide = [&]() {
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
      if (It->ActorHasTag(TEXT("QualityWide")))
        GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
  };
  auto Macro = [&](FVector Local, float Distance) {
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
      if (It->ActorHasTag(TEXT("QualityMacro"))) {
        auto T = A->GetActorTransform().TransformPosition(Local);
        FVector P = T + FVector(22, -Distance, 12);
        It->SetActorLocation(P);
        It->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(P, T));
        GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
      }
  };
  auto Shot = [&](const TCHAR *Name) {
    FScreenshotRequest::RequestScreenshot(
        FPaths::ProjectSavedDir() /
            FString::Printf(TEXT("LivingVinesQuality/%s.png"), Name),
        false, false);
  };
  auto LeafState = [&]() {
    auto V = ReadState(A);
    int I = A->LeafNodes.IsEmpty() ? -1 : A->LeafNodes[0];
    return V.IsValidIndex(I) ? V[I] : FFloat16Color(FLinearColor::Black);
  };
  if (Frame > 420 && Frame < 1200)
    FrameTimings +=
        FString::Printf(TEXT("%d,%.6f\n"), Frame,
                        FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
  if (Frame == 10) {
    for (TActorIterator<ALivingVineField> It(GetWorld()); It; ++It) {
      if (It->ActorHasTag(TEXT("AreaA")))
        A = *It;
      if (It->ActorHasTag(TEXT("AreaB")))
        B = *It;
    }
    Check(A && B, TEXT("saved quality fields loaded"));
    if (!A || !B) {
      FPlatformMisc::RequestExitWithStatus(false, 1);
      return;
    }
    Check(A->PlantDevelopment && B->PlantDevelopment,
          TEXT("quality is opt-in and enabled for new study"));
    Check(A->SupportData && B->SupportData,
          TEXT("cinematic fields use baked ordinary support"));
    Check(A->LeafMesh && B->LeafMesh && A->LeafMesh != B->LeafMesh,
          TEXT("distinct lobed and cordate real geometry"));
    Check(A->LeafMesh->GetBounds().BoxExtent.Z > .15 &&
              A->LeafMesh->GetBounds().BoxExtent.X > 5,
          TEXT("default leaves are curved with physical petioles"));
    Check(
        A->LeafMaterial && A->StemMaterial &&
            A->LeafMaterial->GetPathName().StartsWith(TEXT("/LivingVines/")) &&
            A->StemMaterial->GetPathName().StartsWith(TEXT("/LivingVines/")),
        TEXT("quality materials are plugin-contained"));
    A->ResetSimulation();
    B->ResetSimulation();
    int BestA = 0, BestB = 0;
    auto FindRoot = [](ALivingVineField *F) {
      int Best = 0;
      for (int I = 0; I < F->SurfaceAtlas.MeshTriangles.Num(); ++I) {
        auto P = F->SurfaceAtlas.Frames[I].Position,
             Q = F->SurfaceAtlas.Frames[Best].Position;
        if (P.Z + FMath::Abs(P.X) * .4 < Q.Z + FMath::Abs(Q.X) * .4)
          Best = I;
      }
      return Best;
    };
    BestA = FindRoot(A);
    BestB = FindRoot(B);
    Check(A->SupportNodeToWorld(BestA, PointA) &&
              B->SupportNodeToWorld(BestB, PointB),
          TEXT("quality roots resolve onto transformed support"));
    Check(A->PlantAtWorldPosition(PointA) && B->PlantAtWorldPosition(PointB),
          TEXT("quality plant Blueprint boundary succeeds"));
    int Roots = 0, Longest = 0;
    bool Ordered = true;
    for (int I = 0; I < A->Nodes.Num(); ++I) {
      Roots += A->Nodes[I].Z < 0;
      Ordered &= A->Nodes[I].Z < I;
      int N = 0;
      for (int J = I; J >= 0 && N <= 512; J = int(A->Nodes[J].Z))
        ++N;
      Longest = FMath::Max(Longest, N);
    }
    Check(Roots == 1, TEXT("one attached leader at clicked root"));
    Check(Ordered && Longest < 512,
          TEXT("quality branches keep ordered bounded ancestry"));
    Check(A->DevelopmentKeys.Num() == A->Nodes.Num(),
          TEXT("each node has persistent per-root development identity"));
    auto N = A->Nodes;
    auto K = A->DevelopmentKeys;
    auto L = A->LeafTransforms;
    A->ResetSimulation();
    A->PlantAtWorldPosition(PointA);
    bool Same = N == A->Nodes && K == A->DevelopmentKeys &&
                L.Num() == A->LeafTransforms.Num();
    for (int I = 0; Same && I < L.Num(); ++I)
      Same &= L[I].Equals(A->LeafTransforms[I], 0);
    Check(Same, TEXT("fixed seed reproduces geometry and identities exactly"));
    Check(A->LeafTransforms.Num() > 40,
          TEXT("lush preset has layered physical leaf assembly"));
    JFA::FSurfaceHit H;
    FVector R = Center(A, 0);
    Check(A->SurfaceAtlas.ClosestPoint(R, H) && H.Distance < .6,
          TEXT("root collar is attached and restrained"));
    int NearRootChildren = 0;
    for (int I = 1; I < A->Nodes.Num(); ++I)
      NearRootChildren += A->Nodes[I].Z == 0;
    Check(NearRootChildren == 1,
          TEXT("base retains one continuation without radial fan"));
    bool Continuous = true;
    auto Sec = A->Vines->GetProcMeshSection(0);
    for (int I = 1; I < A->Nodes.Num(); ++I) {
      int Parent = int(A->Nodes[I].Z);
      if (Parent >= 0 && Parent < I - 1)
        Continuous &=
            FVector::Distance(Center(A, I), Center(A, Parent)) < .0001;
    }
    Check(Continuous, TEXT("every lateral starts inside its mother stem"));
    Check(A->LeafUnfoldSeconds >= .1f && A->LeafWindAmplitude <= .75f,
          TEXT("development parameters keep documented physical bounds"));
  }
  if (!A || !B)
    return;
  if (Frame == 40) {
    A->ResetSimulation();
    B->ResetSimulation();
    for (auto F : {A.Get(), B.Get()})
      for (auto P : F->InitialPlantLocations)
        F->PlantAtWorldPosition(F->GetActorTransform().TransformPosition(P));
    Check(A->GetActiveRootCount() == 3 && B->GetActiveRootCount() == 3,
          TEXT("three independent roots per cinematic field"));
    Wide();
  }
  if (Frame == 70)
    Shot(TEXT("young"));
  if (Frame == 85) {
    Macro(A->LeafTransforms[0].GetLocation() +
              A->LeafTransforms[0].GetRotation().RotateVector(FVector(6, 0, 0)),
          50);
  }
  if (Frame == 90) {
    auto S = LeafState();
    UE_LOG(LogTemp, Display, TEXT("LIVING_QUALITY_YOUNG life=%.7f open=%.7f"),
           S.R.GetFloat(), S.A.GetFloat());
    Check(S.A.GetFloat() > 0 && S.A.GetFloat() < .85,
          TEXT("birth age retains a visibly folded young leaf"));
    Shot(TEXT("leaf-young"));
  }
  if (Frame == 150) {
    auto S = LeafState();
    Check(S.A.GetFloat() > .3 && S.A.GetFloat() < 1,
          TEXT("leaf progressively unfolds after establishment"));
    Shot(TEXT("leaf-unfolding"));
  }
  if (Frame == 300) {
    auto S = LeafState();
    Check(S.R.GetFloat() > .9,
          TEXT("leaf establishes on actual connected GPU state"));
    Check(S.A.GetFloat() > .99,
          TEXT("established leaf reaches mature unfolded pose"));
    Check(A->GeneratedLeaves == A->LeafTransforms.Num() &&
              B->GeneratedLeaves == B->LeafTransforms.Num(),
          TEXT("quality PCG sources assemble all real mesh leaves"));
    Shot(TEXT("leaf-mature"));
    A->SetPaused(true);
    PausedTime = A->GetSimulationTime();
    QualityPauseState = ReadState(A);
  }
  if (Frame == 330) {
    auto V = ReadState(A);
    bool Same = V.Num() == QualityPauseState.Num() && V.Num() > 0;
    for (int I = 0; Same && I < V.Num(); ++I)
      Same &= FMemory::Memcmp(&V[I], &QualityPauseState[I],
                              sizeof(FFloat16Color)) == 0;
    Check(Same && A->GetSimulationTime() == PausedTime,
          TEXT("pause freezes actual GPU life and unfolded age"));
    FVector P(8, 3, .4);
    auto X = LivingVinesDevelopment::LeafPosition(P, FVector2D(.7, .8), 1, 1,
                                                  PausedTime, .35f, .7f),
         Y = LivingVinesDevelopment::LeafPosition(P, FVector2D(.7, .8), 1, 1,
                                                  PausedTime + 1, .35f, .7f);
    Check(FVector::Distance(X, Y) > .01,
          TEXT("bounded leaf flutter varies with simulation time"));
    A->SetPaused(false);
    Macro(Center(A, 0) + FVector(0, 0, 6), 65);
  }
  if (Frame == 360)
    Shot(TEXT("root-macro"));
  if (Frame == 380)
    Wide();
  if (Frame == 400)
    Shot(TEXT("developing"));
  if (Frame == 1200) {
    Check(RootLife(A) > .9 && RootLife(B) > .9,
          TEXT("cinematic study remains live at maturity"));
    Shot(TEXT("mature"));
  }
  if (Frame == 1220) {
    A->SetRecoveryMode(true);
    A->ClearAtWorldPosition(PointA, 10000);
  }
  if (Frame == 1400) {
    Check(RootLife(A) < .01 && A->GetActiveRootCount() == 0,
          TEXT("held removal clears quality root and releases all capacity"));
    Check(RootLife(B) > .9,
          TEXT("quality clearing preserves the other living field"));
    auto S = LeafState();
    Check(S.A.GetFloat() == 0,
          TEXT("retreat resets unfolded age instead of retaining mature leaf"));
    Shot(TEXT("cleared"));
  }
  if (Frame == 1402) {
    A->ResetSimulation();
    A->SetPaused(true);
  }
  if (Frame == 1408) {
    auto V = ReadState(A);
    bool Empty = V.Num() > 0;
    for (auto S : V)
      Empty &= S.R.GetFloat() == 0 && S.A.GetFloat() == 0;
    Check(Empty, TEXT("empty reset clears the actual plant state atlas"));
    Check(A->Nodes.IsEmpty() && A->GeneratedLeaves == 0,
          TEXT("reset removes quality geometry and PCG instances"));
    A->SetPaused(false);
    A->SetRootLimit(1);
  }
  if (Frame == 1410)
    Check(
        A->PlantAtWorldPosition(PointA),
        TEXT(
            "quality can replant after full removal and live capacity change"));
  if (Frame == 1420) {
    Check(RootLife(A) < .5, TEXT("quality replant starts progressively"));
    Shot(TEXT("replant-young"));
  }
  if (Frame == 1590) {
    Check(RootLife(A) > .9, TEXT("quality replanted root establishes"));
    A->ClearAtWorldPosition(PointA, 10000);
  }
  if (Frame == 1750) {
    Check(RootLife(A) < .01, TEXT("second quality clear remains held"));
    A->SetRecoveryMode(false);
  }
  if (Frame == 2320) {
    Check(RootLife(A) > .9,
          TEXT("automatic recovery restores attached quality plant"));
    auto S = LeafState();
    Check(S.A.GetFloat() > .99,
          TEXT("recovered leaf unfolds from its new establishment age"));
    Shot(TEXT("recovered"));
  }
  if (Frame == 2380) {
    A->SetRootLimit(3);
    A->ResetSimulation();
    A->SetRecoveryMode(true);
    PointA =
        A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);
    auto Other =
        A->GetActorTransform().TransformPosition(A->InitialPlantLocations[2]);
    Check(A->PlantAtWorldPosition(PointA) && A->PlantAtWorldPosition(Other),
          TEXT("two roots establish for identity relocation test"));
  }
  if (Frame == 2700)
    A->ClearAtWorldPosition(PointA, 25);
  if (Frame == 2798) {
    auto V = ReadState(A);
    for (int I : A->LeafNodes)
      if (A->DevelopmentKeys[I].X == 1 && V[I].R.GetFloat() > .9f) {
        QualityRetainedKey = A->DevelopmentKeys[I];
        QualityRetainedAge = V[I].B.GetFloat();
        break;
      }
    Check(QualityRetainedKey.X == 1 && QualityRetainedAge > 2.8f,
          TEXT("surviving root has mature real GPU leaf before compaction"));
  }
  if (Frame == 2800)
    Check(A->GetActiveRootCount() == 1 && A->PlantAtWorldPosition(PointA),
          TEXT("held root is recycled while another root survives"));
  if (Frame == 2810) {
    auto V = ReadState(A);
    int I = A->DevelopmentKeys.Find(QualityRetainedKey);
    Check(I >= 0 && A->DevelopmentKeys[0].X == 1 && V[I].R.GetFloat() > .9f &&
              V[I].B.GetFloat() >= QualityRetainedAge &&
              V[I].A.GetFloat() > .99f,
          TEXT("actual node compaction preserves surviving leaf age and "
               "unfolded pose"));
  }
  if (Frame == 2820) {
    IFileManager::Get().MakeDirectory(
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesQuality")), true);
    FFileHelper::SaveStringToFile(
        Report,
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesQuality/audit.txt")));
    FFileHelper::SaveStringToFile(
        A->GetGpuTimingSamples(),
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesQuality/core-gpu.csv")));
    FFileHelper::SaveStringToFile(FrameTimings,
                                  *(FPaths::ProjectSavedDir() /
                                    TEXT("LivingVinesQuality/frame-gpu.csv")));
    UE_LOG(LogTemp, Display, TEXT("LIVING_QUALITY_COMPLETE %s checks=%d"),
           Passed ? TEXT("PASS") : TEXT("FAIL"), Checks);
    FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
  }
}
