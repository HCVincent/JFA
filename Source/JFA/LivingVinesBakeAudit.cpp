#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "LivingVineField.h"
#include "LivingVinesAudit.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PhysicsEngine/BodySetup.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"
#include "TextureResource.h"
#if WITH_EDITOR
#include "LivingVinesStaticBaker.h"
#endif
void ALivingVinesAudit::BakeTick() {
  auto Shot = [&](const TCHAR *Name) {
    FScreenshotRequest::RequestScreenshot(
        FPaths::ProjectSavedDir() /
            FString::Printf(TEXT("LivingVinesBake/%s.png"), Name),
        false, false);
  };
  auto Finish = [&]() {
    IFileManager::Get().MakeDirectory(
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesBake")), true);
    FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectSavedDir() /
                                            TEXT("LivingVinesBake/audit.txt")));
    UE_LOG(LogTemp, Display, TEXT("LIVING_BAKE_COMPLETE %s checks=%d"),
           Passed ? TEXT("PASS") : TEXT("FAIL"), Checks);
    FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
  };
  auto MaterialsStatic = [&](UStaticMesh *M) {
    bool Good = M && M->GetStaticMaterials().Num() == 2;
    if (M)
      for (auto S : M->GetStaticMaterials()) {
        TArray<FMaterialParameterInfo> P;
        TArray<FGuid> G;
        if (!S.MaterialInterface)
          return false;
        S.MaterialInterface->GetAllTextureParameterInfo(P, G);
        for (auto I : P) {
          UTexture *T = nullptr;
          S.MaterialInterface->GetTextureParameterValue(I, T);
          Good &=
              I.Name != TEXT("PlantState") && !Cast<UTextureRenderTarget2D>(T);
        }
      }
    return Good;
  };
  if (!FParse::Param(FCommandLine::Get(), TEXT("LivingVinesBakeCreate"))) {
    if (Frame == 10) {
      int Plants = 0;
      for (TActorIterator<ALivingVineField> It(GetWorld()); It; ++It)
        ++Plants;
      Check(Plants == 0, TEXT("baked map has no simulation field"));
      int Meshes = 0;
      for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
        if (It->ActorHasTag(TEXT("BakedPlant"))) {
          auto M = It->GetStaticMeshComponent()->GetStaticMesh();
          Check(M && M->GetRenderData() &&
                    M->GetRenderData()->LODResources[0].GetNumTriangles() > 0,
                TEXT("saved baked mesh loaded with real render geometry"));
          Check(MaterialsStatic(M),
                TEXT("baked material slots carry no runtime state texture"));
          Check(It->GetActorScale3D().X > 0,
                TEXT("saved field transform retained"));
          ++Meshes;
        }
      Check(
          Meshes == 3,
          TEXT("early mature and partly cleared snapshots load independently"));
      for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
        if (It->ActorHasTag(TEXT("QualityWide")))
          GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
    }
    if (Frame == 120)
      Shot(TEXT("static-reopen"));
    if (Frame == 150)
      Finish();
    return;
  }
#if WITH_EDITOR
  FString Folder;
  FParse::Value(FCommandLine::Get(), TEXT("LivingVinesBakeOutput="), Folder);
  if (Folder.IsEmpty())
    Folder = TEXT("/LivingVines/Art/Baked/Run");
  auto Stem = LoadObject<UMaterialInterface>(
      nullptr, TEXT("/LivingVines/Materials/M_LV_BakedStem.M_LV_BakedStem"));
  auto Leaf = LoadObject<UMaterialInterface>(
      nullptr, TEXT("/LivingVines/Materials/M_LV_BakedLeaf.M_LV_BakedLeaf"));
  auto SetStatic = [&](bool On) {
    if (BakeView)
      BakeView->SetActorHiddenInGame(!On);
    if (A) {
      A->Vines->SetVisibility(!On);
      TArray<UInstancedStaticMeshComponent *> C;
      A->GetComponents(C);
      for (auto P : C)
        P->SetVisibility(!On);
    }
  };
  auto Macro = [&]() {
    if (A->LeafTransforms.IsEmpty())
      return;
    FVector T = A->GetActorTransform().TransformPosition(
        A->LeafTransforms[0].TransformPosition(FVector(6, 0, 0)));
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
      if (It->ActorHasTag(TEXT("QualityMacro"))) {
        It->GetCameraComponent()->SetFieldOfView(38);
        FVector P = T + FVector(22, -50, 12);
        It->SetActorLocation(P);
        It->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(P, T));
        GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
      }
  };
  auto Wide = [&]() {
    FVector T = A->GetActorTransform().TransformPosition(FVector(0, 0, 190));
    for (TActorIterator<ACameraActor> It(GetWorld()); It; ++It)
      if (It->ActorHasTag(TEXT("QualityMacro"))) {
        It->GetCameraComponent()->SetFieldOfView(54);
        FVector P = T + FVector(220, -1050, 130);
        It->SetActorLocation(P);
        It->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(P, T));
        GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);
      }
  };
  auto HideBoth = [&]() {
    if (BakeView)
      BakeView->SetActorHiddenInGame(true);
    A->Vines->SetVisibility(false);
    TArray<UInstancedStaticMeshComponent *> C;
    A->GetComponents(C);
    for (auto P : C)
      P->SetVisibility(false);
  };
  auto Bake = [&](const TCHAR *Name, bool Collision) {
    FLivingVineBakeInfo Info;
    FString Error;
    auto M = ULivingVinesStaticBaker::BakeField(
        A, Folder / TEXT("SM_") + Name, Collision, Stem, Leaf, Info, Error);
    Check(M && Error.IsEmpty(), TEXT("actual paused GPU snapshot saved"));
    if (!M) {
      UE_LOG(LogTemp, Error, TEXT("LIVING_BAKE_ERROR %s"), *Error);
      return Info;
    }
    Check(
        Info.StemTriangles > 0 && Info.VisibleLeaves > 0 &&
            Info.LeafTriangles == Info.VisibleLeaves * 800,
        TEXT(
            "snapshot includes visible stems and actual selected leaf meshes"));
    Check(MaterialsStatic(M),
          TEXT("new asset has two static material slots without PlantState"));
    Check(M->GetBodySetup() &&
              (M->GetBodySetup()->AggGeom.GetElementCount() > 0) == Collision,
          TEXT("requested collision choice is preserved"));
    Check(M->GetRenderData()->LODResources[0].GetNumTriangles() ==
              Info.StemTriangles + Info.LeafTriangles,
          TEXT("built asset triangles equal snapshot geometry"));
    if (BakeView)
      BakeView->Destroy();
    auto View = GetWorld()->SpawnActor<AStaticMeshActor>();
    View->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
    View->SetActorTransform(A->GetActorTransform());
    View->GetStaticMeshComponent()->SetStaticMesh(M);
    View->GetStaticMeshComponent()->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);
    BakeView = View;
    SetStatic(false);
    UE_LOG(LogTemp, Display,
           TEXT("LIVING_BAKE_SNAPSHOT %s leaves=%d stem_triangles=%d "
                "leaf_triangles=%d time=%.7f"),
           Name, Info.VisibleLeaves, Info.StemTriangles, Info.LeafTriangles,
           Info.SimulationTime);
    return Info;
  };
  if (Frame == 10) {
    // Isolate snapshot pose/color from representation-dependent Lumen cache
    // changes.
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Lumen.DiffuseIndirect.Allow"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Lumen.Reflections.Allow"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.AntiAliasingMethod"))
        ->Set(1, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.VolumetricFog.TemporalReprojection"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures"))
        ->Set(1, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.EyeAdaptationQuality"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Shadow.Virtual.Cache"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.VolumetricFog.Jitter"))
        ->Set(0, ECVF_SetByCode);
    IConsoleManager::Get()
        .FindConsoleVariable(TEXT("r.Test.FreezeTemporalSequences"))
        ->Set(1, ECVF_SetByCode);
    IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.MaxCSMResolution"))->Set(2048, ECVF_SetByCode);
    IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.MaxResolution"))->Set(2048, ECVF_SetByCode);
    IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.RadiusThreshold"))->Set(0, ECVF_SetByCode);
    IStreamingManager::Get().StreamAllResources(0);
    UE_LOG(
        LogTemp, Display,
        TEXT("LIVING_BAKE_ORACLE_SETTINGS FXAA=%d GI=%d reflections=%d "
             "fog_temporal=%d exposure=%d full_textures=%d"),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.AntiAliasingMethod"))
            ->GetInt(),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.Lumen.DiffuseIndirect.Allow"))
            ->GetInt(),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.Lumen.Reflections.Allow"))
            ->GetInt(),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.VolumetricFog.TemporalReprojection"))
            ->GetInt(),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.EyeAdaptationQuality"))
            ->GetInt(),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures"))
            ->GetInt());
    for (TActorIterator<ALivingVineField> It(GetWorld()); It; ++It) {
      if (It->ActorHasTag(TEXT("AreaA")))
        A = *It;
      if (It->ActorHasTag(TEXT("AreaB")))
        B = *It;
    }
    UE_LOG(
        LogTemp, Display,
        TEXT("LIVING_BAKE_SOURCE_MATERIALS stem=%s leaf=%s shadow_virtual=%d"),
        A ? *GetPathNameSafe(A->StemMaterial) : TEXT("missing"),
        A ? *GetPathNameSafe(A->LeafMaterial) : TEXT("missing"),
        IConsoleManager::Get()
            .FindConsoleVariable(TEXT("r.Shadow.Virtual.Enable"))
            ->GetInt());
    Check(A && B && Stem && Leaf,
          TEXT("source fields and static material assets loaded"));
    if (!A || !B || !Stem || !Leaf) {
      Finish();
      return;
    }
    // Protect a preexisting disk file even when Unreal has not loaded its
    // package.
    FString GuardPath = Folder / TEXT("SM_DiskGuard");
    FString GuardFile = FPackageName::LongPackageNameToFilename(
        GuardPath, FPackageName::GetAssetPackageExtension());
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(GuardFile), true);
    const FString Sentinel = TEXT("preserve existing unloaded disk contents");
    Check(FFileHelper::SaveStringToFile(Sentinel, *GuardFile),
          TEXT("preexisting unloaded disk fixture created"));
    FLivingVineBakeInfo GuardInfo;
    FString GuardError, After;
    Check(!ULivingVinesStaticBaker::BakeField(A, GuardPath, false, Stem, Leaf,
                                              GuardInfo, GuardError) &&
              GuardError.Contains(TEXT("preserved")),
          TEXT("unloaded existing disk path is rejected before baking"));
    Check(FFileHelper::LoadFileToString(After, *GuardFile) && After == Sentinel,
          TEXT("existing disk contents remain unchanged"));
    IFileManager::Get().Delete(*GuardFile);
    A->ResetSimulation();
    B->ResetSimulation();
    A->SetRecoveryMode(true);
    PointA =
        A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);
    Check(A->PlantAtWorldPosition(PointA),
          TEXT("bake source grows from a real transformed surface point"));
    FLivingVineBakeInfo I;
    FString E;
    Check(!ULivingVinesStaticBaker::BakeField(A, Folder / TEXT("SM_Unpaused"),
                                              false, Stem, Leaf, I, E) &&
              E.Contains(TEXT("Pause")),
          TEXT("moving source is rejected without creating an asset"));
  }
  if (!A || !B)
    return;
  if (Frame == 100) {
    A->SetPaused(true);
    B->SetPaused(true);
    Macro();
  }
  if (Frame == 110) {
    auto I = Bake(TEXT("Early"), false);
    BakeEarlyLeaves = I.VisibleLeaves;
    Check(BakeEarlyLeaves < A->GeneratedLeaves,
          TEXT("unborn leaf instances do not enter early snapshot"));
    FLivingVineBakeInfo Info;
    FString E;
    Check(!ULivingVinesStaticBaker::BakeField(A, Folder / TEXT("SM_Early"),
                                              false, Stem, Leaf, Info, E) &&
              E.Contains(TEXT("preserved")),
          TEXT("existing snapshot cannot be overwritten"));
    Check(!ULivingVinesStaticBaker::BakeField(
              A, Folder / TEXT("SM_BadMaterial"), false, A->StemMaterial, Leaf,
              Info, E),
          TEXT("runtime PlantState material is refused"));
  }
  if (Frame == 120)
    Shot(TEXT("early-dynamic"));
  if (Frame == 122)
    SetStatic(true);
  if (Frame == 150)
    Shot(TEXT("early-static"));
  if (Frame == 152) {
    if (BakeView)
      BakeView->SetActorHiddenInGame(true);
    A->Vines->SetVisibility(false);
    TArray<UInstancedStaticMeshComponent *> C;
    A->GetComponents(C);
    for (auto P : C)
      P->SetVisibility(false);
  }
  if (Frame == 180)
    Shot(TEXT("early-background"));
  if (Frame == 182) {
    SetStatic(false);
    A->SetPaused(false);
  }
  if (Frame == 900) {
    A->SetPaused(true);
    Macro();
  }
  if (Frame == 910) {
    auto I = Bake(TEXT("Mature"), true);
    BakeMatureLeaves = I.VisibleLeaves;
    Check(BakeMatureLeaves > BakeEarlyLeaves,
          TEXT("mature snapshot contains additional established foliage"));
  }
  if (Frame == 920)
    Shot(TEXT("mature-dynamic"));
  if (Frame == 922)
    SetStatic(true);
  if (Frame == 950)
    Shot(TEXT("mature-static"));
  if (Frame == 952) {
    if (BakeView)
      BakeView->SetActorHiddenInGame(true);
    A->Vines->SetVisibility(false);
    TArray<UInstancedStaticMeshComponent *> C;
    A->GetComponents(C);
    for (auto P : C)
      P->SetVisibility(false);
  }
  if (Frame == 980)
    Shot(TEXT("mature-background"));
  if (Frame == 982) {
    SetStatic(false);
    Wide();
  }
  if (Frame == 1000)
    Shot(TEXT("mature-wide-dynamic"));
  if (Frame == 1002)
    SetStatic(true);
  if (Frame == 1030)
    Shot(TEXT("mature-wide-static"));
  if (Frame == 1032)
    HideBoth();
  if (Frame == 1060)
    Shot(TEXT("mature-wide-background"));
  if (Frame == 1062) {
    SetStatic(false);
    A->SetPaused(false);
    auto Local = A->GetActorTransform().InverseTransformPosition(PointA) +
                 FVector(0, 0, 190);
    Check(A->ClearAtWorldPosition(
              A->GetActorTransform().TransformPosition(Local), 90),
          TEXT("real surface stroke clears part of mature source"));
  }
  if (Frame == 1170) {
    A->SetPaused(true);
    Macro();
  }
  if (Frame == 1180) {
    auto I = Bake(TEXT("Partial"), false);
    BakePartialLeaves = I.VisibleLeaves;
    Check(BakePartialLeaves < BakeMatureLeaves,
          TEXT("cleared foliage and disconnected descendants are excluded"));
  }
  if (Frame == 1190)
    Shot(TEXT("partial-dynamic"));
  if (Frame == 1192)
    SetStatic(true);
  if (Frame == 1220)
    Shot(TEXT("partial-static"));
  if (Frame == 1222) {
    if (BakeView)
      BakeView->SetActorHiddenInGame(true);
    A->Vines->SetVisibility(false);
    TArray<UInstancedStaticMeshComponent *> C;
    A->GetComponents(C);
    for (auto P : C)
      P->SetVisibility(false);
  }
  if (Frame == 1250)
    Shot(TEXT("partial-background"));
  if (Frame == 1252) {
    SetStatic(false);
    Wide();
  }
  if (Frame == 1270)
    Shot(TEXT("partial-wide-dynamic"));
  if (Frame == 1272)
    SetStatic(true);
  if (Frame == 1300)
    Shot(TEXT("partial-wide-static"));
  if (Frame == 1302)
    HideBoth();
  if (Frame == 1330)
    Shot(TEXT("partial-wide-background"));
  if (Frame == 1332) {
    SetStatic(false);
    A->SetPaused(false);
    A->ClearAtWorldPosition(PointA, 10000);
  }
  if (Frame == 1430)
    A->SetPaused(true);
  if (Frame == 1440) {
    FLivingVineBakeInfo I;
    FString E;
    Check(!ULivingVinesStaticBaker::BakeField(A, Folder / TEXT("SM_Empty"),
                                              false, Stem, Leaf, I, E) &&
              E.Contains(TEXT("no visible")),
          TEXT("fully cleared snapshot creates no phantom plant asset"));
    Check(BakeView && Cast<AStaticMeshActor>(BakeView)
                          ->GetStaticMeshComponent()
                          ->GetStaticMesh(),
          TEXT("saved static shape survives source removal"));
    SetStatic(true);
    Shot(TEXT("static-after-source-clear"));
  }
  if (Frame == 1470) {
    FString Data = FString::Printf(
        TEXT("{\"folder\":\"%s\",\"earlyLeaves\":%d,\"matureLeaves\":%d,"
             "\"partialLeaves\":%d}"),
        *Folder, BakeEarlyLeaves, BakeMatureLeaves, BakePartialLeaves);
    FFileHelper::SaveStringToFile(
        Data,
        *(FPaths::ProjectSavedDir() / TEXT("LivingVinesBake/snapshots.json")));
    Finish();
  }
#else
  Check(false, TEXT("snapshot authoring requires the editor module"));
  Finish();
#endif
}
