#include "HAL/FileManager.h"
#include "JFASurface.h"
#include "LivingVineSupportData.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASupportTopology, "JFA.Support.TopologyAndAsset",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFASupportTopology::RunTest(const FString &)
{
    using namespace JFA;
    TArray<FVector> P = {FVector(0, 0, 0),   FVector(80, 0, 0),   FVector(80, 80, 0),   FVector(0, 80, 0),
                         FVector(0, 0, .02), FVector(80, 0, .02), FVector(80, 80, .02), FVector(0, 80, .02)};
    TArray<FIntVector> T = {FIntVector(0, 1, 2), FIntVector(0, 2, 3), FIntVector(4, 5, 6),
                            FIntVector(4, 6, 7)};
    FSurfaceAtlas A;
    FString Error;
    TestTrue(TEXT("valid near disconnected planes bake"), BuildTriangleSurface(P, T, 24, true, A, Error));
    TestTrue(TEXT("uniform subdivision persists graph"),
             A.ActiveNodes > 4 && A.GenericMesh && A.Frames.Num() == A.Size.X * A.Size.Y);
    bool LinksOK = true;
    for (int I = 0; I < A.ActiveNodes; ++I)
    {
        int Degree = 0;
        for (int K = 0; K < 8; ++K)
        {
            auto E = A.Links[I * 8 + K];
            if (E.Target >= 0)
            {
                ++Degree;
                LinksOK &=
                    E.Cost > 0 && FMath::Abs(A.Frames[I].Position.Z - A.Frames[E.Target].Position.Z) < .001;
            }
        }
        LinksOK &= Degree <= 3;
    }
    TestTrue(TEXT("bounded valence and no proximity links between shells"), LinksOK);
    TArray<uint32> O;
    O.Init(0, A.Frames.Num());
    for (int I = A.ActiveNodes; I < O.Num(); ++I)
        O[I] = 1;
    auto D = SurfaceEditDistances(A, 0, O);
    bool Isolation = true;
    for (int I = 0; I < A.ActiveNodes; ++I)
        if (A.Frames[I].Position.Z > .01)
            Isolation &= D[I] == MAX_flt;
    TestTrue(TEXT("brush graph isolates nearby shell"), Isolation);
    FSurfaceHit H;
    TestTrue(TEXT("triangle ray selects front shell"),
             A.Raycast(FVector(35, 35, 100), FVector(0, 0, -1), H) && FMath::Abs(H.Position.Z - .02) < .001);
    TestTrue(TEXT("projection selects exact surface rather than sparse centroid"),
             A.ClosestPoint(FVector(9, 17, 2), H) &&
                 FVector::Distance(H.Position, FVector(9, 17, .02)) < .001);
    auto Data = NewObject<ULivingVineSupportData>();
    Data->StoreAtlas(A);
    FSurfaceAtlas Restored;
    TestTrue(TEXT("serialized runtime graph loads and validates"),
             Data->LoadAtlas(Restored, Error) && Restored.Links.Num() == A.Links.Num() &&
                 Restored.ActiveNodes == A.ActiveNodes);
    Data->LinkTargets[0] = 100000;
    TestFalse(TEXT("corrupt baked adjacency rejected"), Data->LoadAtlas(Restored, Error));
    TestFalse(TEXT("degenerate triangle rejected"), BuildTriangleSurface(P, {{0, 0, 1}}, 24, true, A, Error));
    TestFalse(TEXT("shared edge winding rejected"),
              BuildTriangleSurface(P, {{0, 1, 2}, {0, 3, 2}}, 24, true, A, Error));
    TestFalse(TEXT("non-manifold edge rejected"),
              BuildTriangleSurface(P, {{0, 1, 2}, {1, 0, 3}, {0, 1, 4}}, 24, true, A, Error));
    TestFalse(TEXT("over budget sampling rejected without truncation"),
              BuildTriangleSurface(P, T, 1, true, A, Error));
    TestFalse(TEXT("invalid spacing rejected"), BuildTriangleSurface(P, T, 0, true, A, Error));
    TArray<FVector> Seam = {FVector(0, 0, 0), FVector(80, 0, 0),  FVector(80, 80, 0),
                            FVector(0, 0, 0), FVector(80, 80, 0), FVector(0, 80, 0)};
    TestTrue(TEXT("explicit seam weld"),
             BuildTriangleSurface(Seam, {{0, 1, 2}, {3, 4, 5}}, 200, true, A, Error));
    O.Init(0, A.Frames.Num());
    TestTrue(TEXT("welded UV seam connects"), SurfaceEditDistances(A, 0, O)[1] < MAX_flt);
    TestTrue(TEXT("seam weld disabled"),
             BuildTriangleSurface(Seam, {{0, 1, 2}, {3, 4, 5}}, 200, false, A, Error));
    O.Init(0, A.Frames.Num());
    TestEqual(TEXT("unwelded duplicates stay independent"), SurfaceEditDistances(A, 0, O)[1], MAX_flt);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASupportGPU, "JFA.Support.MetricArrivalGPU",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFASupportGPU::RunTest(const FString &)
{
    using namespace JFA;
    TArray<FVector> P = {FVector(0, 0, 0),    FVector(120, 0, 0),     FVector(120, 120, 0),
                         FVector(0, 120, 0),  FVector(120, 120, 120), FVector(0, 120, 120),
                         FVector(0, 0, .02),  FVector(120, 0, .02),   FVector(120, 120, .02),
                         FVector(0, 120, .02)};
    TArray<FIntVector> T = {{0, 1, 2}, {0, 2, 3}, {3, 2, 4}, {3, 4, 5}, {6, 7, 8}, {6, 8, 9}};
    FSurfaceAtlas A;
    FString Error;
    TestTrue(TEXT("folded proxy with nearby isolated shell"), BuildTriangleSurface(P, T, 24, true, A, Error));
    if (!A.ActiveNodes)
        return false;
    FString CSV = TEXT("case,nodes,iterations,max_error,rms_error,arrival_gpu_us,updates_gpu_us\n");
    auto Check = [&](const TCHAR *Name, const TArray<FSeed> &S, TArray<uint32> O, float Birth) {
        const int N = A.Frames.Num();
        TArray<double> D;
        D.Init(1.e20, N);
        TArray<bool> Done;
        Done.Init(false, N);
        for (auto Seed : S)
            D[Seed.Y * A.Size.X + Seed.X] = FMath::Max(0, Seed.Pad) * double(Birth);
        for (int Pass = 0; Pass < N; ++Pass)
        {
            int Best = -1;
            for (int I = 0; I < N; ++I)
                if (!Done[I] && (Best < 0 || D[I] < D[Best]))
                    Best = I;
            if (Best < 0 || D[Best] > 1.e19)
                break;
            Done[Best] = true;
            for (int K = 0; K < 8; ++K)
            {
                auto E = A.Links[Best * 8 + K];
                if (E.Target >= 0 && !O[E.Target])
                    D[E.Target] = FMath::Min(D[E.Target], D[Best] + E.Cost);
            }
        }
        auto R = ReadbackSurfaceGrowth(A, O, S, 240, Birth);
        TestTrue(TEXT("actual D3D12 generic graph readback"), R.Ready);
        double Max = 0, Sum = 0;
        int Count = 0, Bad = 0;
        if (R.Ready)
            for (int I = 0; I < N; ++I)
            {
                if ((D[I] > 1.e19) != (R.Arrival[I] > 1.e19))
                    ++Bad;
                if (D[I] < 1.e19)
                {
                    double E = FMath::Abs(D[I] - R.Arrival[I]);
                    Max = FMath::Max(Max, E);
                    Sum += E * E;
                    ++Count;
                }
                if ((D[I] > 1.e19 || O[I]) && R.Coverage[I] != 0)
                    ++Bad;
                if (!FMath::IsFinite(R.Coverage[I]) || R.Coverage[I] < 0 || R.Coverage[I] > 1)
                    ++Bad;
            }
        TestEqual(TEXT("no disconnected leak or invalid coverage"), Bad, 0);
        TestTrue(TEXT("independent double Dijkstra error <=0.002"), Max <= .002);
        CSV += FString::Printf(TEXT("%s,%d,%d,%.9f,%.9f,%.3f,%.3f\n"), Name, A.ActiveNodes,
                               A.IterationBound(O, S, Birth), Max, FMath::Sqrt(Sum / FMath::Max(1, Count)),
                               R.ArrivalGPUUs, R.UpdateGPUUs);
    };
    TArray<uint32> O;
    O.Init(0, A.Frames.Num());
    for (int I = A.ActiveNodes; I < O.Num(); ++I)
        O[I] = 1;
    Check(TEXT("fold_and_near_shell"), {{0, 0, 0, 0}}, O, 0);
    Check(TEXT("late_seed"), {{0, 0, 0, 180}}, O, .4f);
    Check(TEXT("no_seed"), {}, O, 0);
    for (int I = 0; I < A.ActiveNodes; ++I)
        if (FMath::Abs(A.Frames[I].Position.Y - 120) < .001)
            O[I] = 1;
    Check(TEXT("sealed_fold"), {{0, 0, 0, 0}}, O, 0);
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
    FFileHelper::SaveStringToFile(CSV, *(FPaths::ProjectSavedDir() / TEXT("JFA/support-gpu.csv")));
    return true;
}
