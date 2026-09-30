#include "HAL/FileManager.h"
#include "LivingVineArt.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArtGuideContract, "JFA.ArtDirection.GuideContract",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FArtGuideContract::RunTest(const FString &)
{
    FLivingVineGuide G;
    FString E;
    G.Kind = ELivingVineGuideKind::Exclusion;
    G.Center = FVector(53.123, 60, 0);
    G.HalfExtent = FVector(.005, 100, 20);
    G.BlendDistance = 0;
    TestTrue(TEXT("valid sub-sample thin volume"), G.Validate(E));
    TestTrue(TEXT("segment blocked although both endpoints outside thin box"),
             G.Intersects(FVector(40, 30, 0), FVector(60, 30, 0)));
    TestFalse(TEXT("segment outside box remains clear"),
              G.Intersects(FVector(40, 300, 0), FVector(60, 300, 0)));
    G.Rotation = FRotator(0, 45, 0);
    TestTrue(TEXT("rotated segment intersects exactly at box centre"),
             G.Intersects(G.Center - FVector(10, 10, 0), G.Center + FVector(10, 10, 0)));
    TestTrue(TEXT("capsule/leaf clearance expands box"),
             G.Intersects(G.Center + FVector(3, -3, 0), G.Center + FVector(3, -3, 0), 5));
    G.Kind = ELivingVineGuideKind::Density;
    G.Center = FVector::ZeroVector;
    G.Rotation = FRotator::ZeroRotator;
    G.HalfExtent = FVector(50);
    G.DensityMultiplier = 0;
    G.BlendDistance = 40;
    TestEqual(TEXT("zero-density inside volume"), LivingVinesArt::GuideDensity(FVector::ZeroVector, {&G, 1}),
              0.f);
    TestEqual(TEXT("unchanged density outside falloff"),
              LivingVinesArt::GuideDensity(FVector(100, 0, 0), {&G, 1}), 1.f);
    TestEqual(TEXT("continuous half falloff"), LivingVinesArt::GuideDensity(FVector(70, 0, 0), {&G, 1}), .5f);
    G.Kind = ELivingVineGuideKind::Direction;
    G.Direction = FVector::ForwardVector;
    G.Weight = 4;
    auto D = LivingVinesArt::GuideDirection(FVector::ZeroVector, FVector::RightVector, FVector::UpVector,
                                            nullptr, {&G, 1});
    TestTrue(TEXT("guide turns tangent toward X while preserving tangent plane"),
             D.X > .95 && FMath::Abs(D.Y) < 1.e-6 && D.Z > 0);
    G.HalfExtent.X = 0;
    TestFalse(TEXT("invalid zero extent rejected"), G.Validate(E));
    auto P = NewObject<ULivingVineArtPreset>();
    TestTrue(TEXT("default morphology validates"), P->Validate(E));
    P->MainLength = P->InternodeLength * 301;
    TestFalse(TEXT("over-budget ancestry rejected"), P->Validate(E));
    P->MainLength = 400;
    P->PreferredDirection = FVector::ZeroVector;
    TestFalse(TEXT("zero growth direction rejected"), P->Validate(E));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArtGuideGPU, "JFA.ArtDirection.ThinVolumeGPU",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FArtGuideGPU::RunTest(const FString &)
{
    using namespace JFA;
    FSurfaceAtlas Source;
    FString Error;
    TestTrue(
        TEXT("ordinary planar proxy"),
        BuildTriangleSurface({FVector(0, 0, 0), FVector(120, 0, 0), FVector(120, 120, 0), FVector(0, 120, 0)},
                             {{0, 1, 2}, {0, 2, 3}}, 24, true, Source, Error));
    if (!Source.ActiveNodes)
        return false;
    FString CSV = TEXT("case,nodes,blocked_nodes,removed_edges,max_error,unreachable_nodes,arrival_gpu_us\n");
    for (int Case = 0; Case < 3; ++Case)
    {
        FSurfaceAtlas A = Source;
        TArray<uint32> O;
        O.Init(0, A.Frames.Num());
        for (int I = A.ActiveNodes; I < O.Num(); ++I)
            O[I] = 1;
        TArray<FLivingVineGuide> Guides;
        FLivingVineGuide G;
        G.Kind = ELivingVineGuideKind::Exclusion;
        G.Center = FVector(53.123, 60, 0);
        G.HalfExtent = FVector(.005, 100, 20);
        G.BlendDistance = 0;
        if (Case == 1)
            G.Rotation = FRotator(0, 15, 0);
        if (Case == 2)
        {
            G.Center.Y = 20;
            G.HalfExtent.Y = 25;
            Guides.Add(G);
            G.Center.Y = 100;
            G.HalfExtent.Y = 25;
        }
        Guides.Add(G);
        LivingVinesArt::ConstrainSupport(A, O, Guides);
        int Start = 0;
        for (int I = 0; I < A.MeshTriangles.Num(); ++I)
            if (A.Frames[I].Position.X < A.Frames[Start].Position.X)
                Start = I;
        TArray<FSeed> S = {{Start % A.Size.X, Start / A.Size.X, 0, 0}};
        TArray<double> D;
        D.Init(1.e20, A.Frames.Num());
        TArray<bool> Done;
        Done.Init(false, D.Num());
        D[Start] = 0;
        for (int K = 0; K < D.Num(); ++K)
        {
            int Best = -1;
            for (int I = 0; I < D.Num(); ++I)
                if (!Done[I] && (Best < 0 || D[I] < D[Best]))
                    Best = I;
            if (Best < 0 || D[Best] > 1.e19)
                break;
            Done[Best] = true;
            for (int L = 0; L < 8; ++L)
            {
                auto Link = A.Links[Best * 8 + L];
                if (Link.Target >= 0 && !O[Link.Target])
                    D[Link.Target] = FMath::Min(D[Link.Target], D[Best] + double(Link.Cost));
            }
        }
        auto R = ReadbackSurfaceGrowth(A, O, S, 240);
        TestTrue(TEXT("real D3D12 guide graph readback"), R.Ready);
        if (!R.Ready)
            return false;
        int Invalid = 0, UnreachableCount = 0, Blocked = 0, Removed = 0, FarReached = 0;
        double Max = 0;
        for (int I = 0; I < A.ActiveNodes; ++I)
        {
            Blocked += O[I] != 0;
            UnreachableCount += D[I] > 1.e19;
            if ((D[I] > 1.e19) != (R.Arrival[I] > 1.e19))
                ++Invalid;
            if (D[I] < 1.e19)
                Max = FMath::Max(Max, FMath::Abs(D[I] - R.Arrival[I]));
            if ((D[I] > 1.e19 || O[I]) && R.Coverage[I] != 0)
                ++Invalid;
            if (!FMath::IsFinite(R.Coverage[I]) || R.Coverage[I] < 0 || R.Coverage[I] > 1)
                ++Invalid;
            if (A.Frames[I].Position.X > 110 && R.Arrival[I] < 1.e19)
                ++FarReached;
        }
        for (int I = 0; I < A.Links.Num(); ++I)
            Removed += Source.Links[I].Target >= 0 && A.Links[I].Target < 0;
        TestTrue(TEXT("thin exclusion removes crossing edges"), Removed > 0);
        TestEqual(TEXT("GPU reachability and coverage match independent oracle"), Invalid, 0);
        TestTrue(TEXT("fixed error budget <=0.002"), Max <= .002);
        if (Case < 2)
        {
            TestEqual(TEXT("thin or rotated full-height boundary prevents leaks"), FarReached, 0);
            TestEqual(TEXT("thin boundary need not contain a sample"), Blocked, 0);
        }
        else
            TestTrue(TEXT("intentional gap remains reachable around boundary"), FarReached > 0);
        CSV += FString::Printf(TEXT("%d,%d,%d,%d,%.9f,%d,%.3f\n"), Case, A.ActiveNodes, Blocked, Removed, Max,
                               UnreachableCount, R.ArrivalGPUUs);
    }
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
    FFileHelper::SaveStringToFile(CSV, *(FPaths::ProjectSavedDir() / TEXT("JFA/art-direction-gpu.csv")));
    return true;
}
