#include "DynamicRHI.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "LivingVineField.h"
#include "LivingVineGuideVolume.h"
#include "LivingVinesAudit.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
namespace
{
FVector NodeCenter(const ALivingVineField *F, int I)
{
    auto S = F->Vines->GetProcMeshSection(0);
    FVector C = FVector::ZeroVector;
    if (!S || S->ProcVertexBuffer.Num() < (I + 1) * 13)
        return C;
    for (int K = 0; K < 12; ++K)
        C += S->ProcVertexBuffer[I * 13 + K].Position;
    return C / 12;
}
bool SameShape(const ALivingVineField *F, const TArray<FVector4f> &N, const TArray<FTransform> &T)
{
    if (F->Nodes.Num() != N.Num() || F->LeafTransforms.Num() != T.Num())
        return false;
    for (int I = 0; I < N.Num(); ++I)
        if (F->Nodes[I] != N[I])
            return false;
    for (int I = 0; I < T.Num(); ++I)
        if (!F->LeafTransforms[I].Equals(T[I], 0))
            return false;
    return true;
}
} // namespace
void ALivingVinesAudit::ArtDirectionTick()
{
    auto Shot = [&](const TCHAR *S) {
        FScreenshotRequest::RequestScreenshot(
            FPaths::ProjectSavedDir() / FString::Printf(TEXT("LivingVinesArt/%s.png"), S), false, false);
    };
    if (Frame > 20 && Frame < 1200)
        FrameTimings +=
            FString::Printf(TEXT("%d,%.6f\n"), Frame, FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    if (Frame == 10)
    {
        for (TActorIterator<ALivingVineField> It(GetWorld()); It; ++It)
        {
            if (It->ActorHasTag(TEXT("AreaA")))
                A = *It;
            if (It->ActorHasTag(TEXT("AreaB")))
                B = *It;
        }
        Check(A && B, TEXT("saved art fields loaded"));
        if (!A || !B)
        {
            FPlatformMisc::RequestExitWithStatus(false, 1);
            return;
        }
        Check(A->ArtPreset && B->ArtPreset && A->ArtPreset != B->ArtPreset,
              TEXT("saved independent morphology presets"));
        A->ResetSimulation();
        B->ResetSimulation();
        Check(A->ResolvedArt && A->ArtDirectionError.IsEmpty() && B->ResolvedArt,
              TEXT("runtime resolves preset snapshots"));
        Check(A->ActiveGuides.Num() > A->LocalGuides.Num(), TEXT("scene guide actors target explicit field"));
        auto Root = [&](ALivingVineField *F) {
            int Best = -1;
            double Score = MAX_dbl;
            for (int I = 0; I < F->SurfaceAtlas.MeshTriangles.Num(); ++I)
            {
                auto P = F->SurfaceAtlas.Frames[I].Position;
                double Value = P.Z + FMath::Abs(P.X) * .4 + P.Y * .02;
                if (LivingVinesArt::SegmentAllowed(P, P, 5, F->ActiveGuides) && Value < Score)
                {
                    Score = Value;
                    Best = I;
                }
            }
            return Best;
        };
        Check(A->SupportNodeToWorld(Root(A), PointA) && B->SupportNodeToWorld(Root(B), PointB),
              TEXT("art support roots transform to world"));
        auto Original = A->ArtPreset.Get();
        auto Sparse = DuplicateObject<ULivingVineArtPreset>(Original, A);
        Sparse->BranchDensity = 0;
        Sparse->LeafDensity = .25f;
        Sparse->DirectionWeight = 0;
        Sparse->PreferredDirection = FVector::UpVector;
        Check(A->SetArtPreset(Sparse) && A->PlantAtWorldPosition(PointA),
              TEXT("Blueprint preset setter applies valid morphology"));
        int SparseLeaves = A->LeafTransforms.Num();
        auto Dense = DuplicateObject<ULivingVineArtPreset>(Sparse, A);
        Dense->LeafDensity = 2.5;
        Check(A->SetArtPreset(Dense) && A->PlantAtWorldPosition(PointA),
              TEXT("dense preset replants after explicit reset"));
        Check(A->LeafTransforms.Num() > SparseLeaves * 2 && SparseLeaves > 0,
              TEXT("leaf density changes actual PCG source count"));
        auto OriginalGuides = A->LocalGuides;
        FLivingVineGuide DG;
        DG.Kind = ELivingVineGuideKind::Density;
        DG.HalfExtent = FVector(10000);
        DG.DensityMultiplier = 0;
        DG.BlendDistance = 0;
        A->LocalGuides.Add(DG);
        A->ApplyArtDirection();
        A->PlantAtWorldPosition(PointA);
        Check(A->LeafTransforms.IsEmpty(),
              TEXT("zero-density volume leaves stems but suppresses all leaves"));
        A->LocalGuides = OriginalGuides;
        A->ApplyArtDirection();
        A->PlantAtWorldPosition(PointA);
        TArray<FVector4f> N = A->Nodes;
        TArray<FTransform> T = A->LeafTransforms;
        A->ResetSimulation();
        A->PlantAtWorldPosition(PointA);
        Check(SameShape(A, N, T), TEXT("fixed seed regenerates identical nodes and leaf transforms"));
        FVector UpTip = NodeCenter(A, FMath::Min(20, A->Nodes.Num() - 1)) - NodeCenter(A, 0);
        auto Horizontal = DuplicateObject<ULivingVineArtPreset>(Dense, A);
        Horizontal->PreferredDirection = FVector::ForwardVector;
        Horizontal->DirectionWeight = 3;
        A->SetArtPreset(Horizontal);
        A->PlantAtWorldPosition(PointA);
        FVector SideTip = NodeCenter(A, FMath::Min(20, A->Nodes.Num() - 1)) - NodeCenter(A, 0);
        Check(UpTip.Z > FMath::Abs(UpTip.X) * 1.5 && SideTip.X > FMath::Abs(SideTip.Z) * 1.5,
              TEXT("preferred direction changes actual stem trajectory"));
        auto Bad = DuplicateObject<ULivingVineArtPreset>(Dense, A);
        Bad->InternodeLength = 0;
        N = A->Nodes;
        T = A->LeafTransforms;
        Check(!A->SetArtPreset(Bad) && SameShape(A, N, T) && A->ArtPreset == Horizontal,
              TEXT("invalid preset does not discard existing shape"));
        auto Branchy = DuplicateObject<ULivingVineArtPreset>(Dense, A);
        Branchy->BranchDensity = 1.5f;
        A->SetArtPreset(Branchy);
        A->PlantAtWorldPosition(PointA);
        int BranchyCount = A->Nodes.Num();
        A->LocalGuides.Add(DG);
        A->ApplyArtDirection();
        A->PlantAtWorldPosition(PointA);
        Check(A->Nodes.Num() < BranchyCount, TEXT("zero-density volume suppresses lateral branches too"));
        A->LocalGuides = OriginalGuides;
        A->SetArtPreset(Dense);
        FLivingVineGuide Turn;
        Turn.Kind = ELivingVineGuideKind::Direction;
        Turn.HalfExtent = FVector(10000);
        Turn.Direction = FVector::ForwardVector;
        Turn.Weight = 4;
        A->LocalGuides.Add(Turn);
        A->ApplyArtDirection();
        A->PlantAtWorldPosition(PointA);
        FVector GuideTip = NodeCenter(A, FMath::Min(20, A->Nodes.Num() - 1)) - NodeCenter(A, 0);
        Check(GuideTip.X > FMath::Abs(GuideTip.Z) * 1.5,
              TEXT("direction volume turns generated stem trajectory"));
        A->LocalGuides = OriginalGuides;
        bool Converted = true;
        int Guides = 0;
        for (TActorIterator<ALivingVineGuideVolume> It(GetWorld()); It; ++It)
            if (It->TargetField == B)
            {
                FLivingVineGuide G;
                FString E;
                Converted &= It->Resolve(*B, G, E) &&
                             FVector::Distance(B->GetActorTransform().TransformPosition(G.Center),
                                               It->GetActorLocation()) < .001;
                FVector WorldDirection =
                    B->GetActorTransform().TransformVectorNoScale(G.Direction).GetSafeNormal();
                Converted &=
                    FVector::DotProduct(
                        WorldDirection,
                        It->GetActorTransform().TransformVectorNoScale(It->Direction).GetSafeNormal()) >
                    .9999;
                ++Guides;
            }
        Check(Converted && Guides > 0,
              TEXT("guide positions and vectors survive rotated scaled field conversion"));
        A->ArtDirectionError.Reset();
        Check(A->SetArtPreset(Original), TEXT("restoring saved preset succeeds"));
        A->SetRootLimit(1);
        A->SetRecoveryMode(true);
        BlueprintCall(A, TEXT("Example_PlantAtWorldPosition"), PointA);
        BlueprintCall(B, TEXT("Example_PlantAtWorldPosition"), PointB);
        Check(A->GetActiveRootCount() == 1 && B->GetActiveRootCount() == 1,
              TEXT("art root count stays independent"));
        bool Rejected = true;
        int Regions = 0;
        for (const auto &G : A->ActiveGuides)
            if (G.Kind == ELivingVineGuideKind::Exclusion)
            {
                JFA::FSurfaceHit H;
                if (A->SurfaceAtlas.ClosestPoint(G.Center, H))
                {
                    FVector World = A->GetActorTransform().TransformPosition(H.Position);
                    Rejected &= !A->PlantAtWorldPosition(World) && !A->ClearAtWorldPosition(World, 60);
                    ++Regions;
                }
            }
        Check(Rejected && Regions > 0, TEXT("plant and clear inside exclusions rejected"));
    }
    if (!A || !B)
        return;
    if (Frame == 90)
        Shot(TEXT("young"));
    if (Frame == 240)
    {
        Check(RootLife(A) > .9 && RootLife(B) > .9, TEXT("art roots establish on real GPU"));
        Check(A->GeneratedLeaves == A->LeafTransforms.Num() && A->GeneratedLeaves > 0,
              TEXT("art PCG assembly completes"));
        bool Clear = true, Ancestry = true;
        int Roots = 0, Longest = 0;
        auto Sec = A->Vines->GetProcMeshSection(0);
        for (int I = 0; I < A->Nodes.Num(); ++I)
        {
            int P = int(A->Nodes[I].Z);
            Roots += P < 0;
            int Steps = 0;
            for (int K = I; K >= 0 && Steps <= 512; K = int(A->Nodes[K].Z))
                ++Steps;
            Longest = FMath::Max(Longest, Steps);
            Ancestry &= P < I;
            FVector C = NodeCenter(A, I);
            float R = FVector::Distance(C, Sec->ProcVertexBuffer[I * 13].Position);
            Clear &= LivingVinesArt::SegmentAllowed(P >= 0 ? NodeCenter(A, P) : C, C, R, A->ActiveGuides);
        }
        for (auto T : A->LeafTransforms)
        {
            float R = (A->LeafMesh->GetBounds().Origin.Size() + A->LeafMesh->GetBounds().BoxExtent.Size()) *
                      T.GetScale3D().GetMax() * A->LeafScaleMultiplier;
            Clear &= LivingVinesArt::SegmentAllowed(T.GetLocation(), T.GetLocation(), R, A->ActiveGuides);
        }
        Check(Clear, TEXT("stem capsules and complete leaf bounds avoid excluded volume"));
        Check(Ancestry && Roots == 1 && Longest < 512,
              TEXT("art preserves single root and bounded ancestral chain"));
        Shot(TEXT("developing"));
    }
    if (Frame == 1200)
    {
        Check(RootLife(A) > .9 && RootLife(B) > .9, TEXT("longer art study remains live before removal"));
        Shot(TEXT("mature"));
    }
    if (Frame == 1220)
    {
        A->ClearAtWorldPosition(PointA, 10000);
    }
    if (Frame == 1400)
    {
        Check(RootLife(A) < .01 && A->GetActiveRootCount() == 0,
              TEXT("art keep-cleared releases root capacity"));
        Check(RootLife(B) > .9, TEXT("art clearing leaves other field live"));
        Shot(TEXT("cleared"));
    }
    if (Frame == 1410)
    {
        Check(A->PlantAtWorldPosition(PointA), TEXT("art replant after capacity recovery"));
    }
    if (Frame == 1420)
    {
        Check(RootLife(A) < .5, TEXT("art replant is progressive"));
        Shot(TEXT("replant-young"));
    }
    if (Frame == 1580)
    {
        Check(RootLife(A) > .9, TEXT("art replanted root matures"));
        A->SetPaused(true);
        PausedTime = A->GetSimulationTime();
    }
    if (Frame == 1600)
    {
        Check(A->GetSimulationTime() == PausedTime && !A->ClearAtWorldPosition(PointA, 90),
              TEXT("art pause preserves time and rejects edits"));
        A->SetPaused(false);
        A->ClearAtWorldPosition(PointA, 10000);
    }
    if (Frame == 1760)
    {
        Check(RootLife(A) < .01, TEXT("art second held removal retires root"));
        A->SetRecoveryMode(false);
    }
    if (Frame == 1950)
    {
        Check(RootLife(A) > .9, TEXT("art automatic recovery restores root"));
        Shot(TEXT("recovered"));
    }
    if (Frame == 1960)
    {
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("LivingVinesArt")), true);
        FFileHelper::SaveStringToFile(Report,
                                      *(FPaths::ProjectSavedDir() / TEXT("LivingVinesArt/audit.txt")));
        FFileHelper::SaveStringToFile(A->GetGpuTimingSamples(),
                                      *(FPaths::ProjectSavedDir() / TEXT("LivingVinesArt/core-gpu.csv")));
        FFileHelper::SaveStringToFile(FrameTimings,
                                      *(FPaths::ProjectSavedDir() / TEXT("LivingVinesArt/frame-gpu.csv")));
        UE_LOG(LogTemp, Display, TEXT("LIVING_ART_COMPLETE %s checks=%d"),
               Passed ? TEXT("PASS") : TEXT("FAIL"), Checks);
        FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
    }
}
