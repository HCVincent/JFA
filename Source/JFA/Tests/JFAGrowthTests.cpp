#include "HAL/FileManager.h"
#include "JFAGrowth.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFAGrowthOracle, "JFA.Growth.ObstaclesAndRetreat",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFAGrowthOracle::RunTest(const FString &)
{
    using namespace JFA;
    FString CSV = TEXT("case,arrival_gpu_us,updates_gpu_us\n");
    auto Check = [&](const TCHAR *Name, FIntPoint Size, const TArray<uint32> &O, const TArray<FSeed> &S,
                     const TArray<FGrowthPhase> &Phases) {
        auto R = ReadbackGrowth(Size, O, S, Phases);
        TestTrue(TEXT("real GPU growth readback"), R.Ready);
        auto D = ExactArrival(Size, O, S);
        if (R.Ready)
            for (int32 I = 0; I < D.Num(); ++I)
            {
                TestEqual(TEXT("GPU cardinal arrival equals independent Dijkstra"), R.Arrival[I], D[I]);
                if (O[I] || D[I] > 1e19)
                    TestEqual(TEXT("unreachable/obstacle coverage stays zero"), R.Coverage[I], 0.f);
                TestTrue(TEXT("coverage finite and bounded"),
                         FMath::IsFinite(R.Coverage[I]) && R.Coverage[I] >= 0 && R.Coverage[I] <= 1);
            }
        CSV += FString::Printf(TEXT("%s,%.3f,%.3f\n"), Name, R.ArrivalGPUUs, R.UpdateGPUUs);
        return R;
    };
    FIntPoint Size(17, 17);
    TArray<uint32> O;
    O.Init(0, 289);
    TArray<FSeed> S = {{3, 8, 0, 0}};
    for (int32 Y = 0; Y < 17; ++Y)
        O[Y * 17 + 8] = 1;
    Check(TEXT("solid_wall"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}});
    O[2 * 17 + 8] = 0;
    auto Early = Check(TEXT("gap_early"), Size, O, S, {{30, FVector4f(-100, -100, 0, 0)}});
    auto Late = Check(TEXT("gap_late"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}});
    TestEqual(TEXT("far side not reached before travel time"), Early.Coverage[8 * 17 + 13], 0.f);
    TestTrue(TEXT("far side reached through gap later"), Late.Coverage[8 * 17 + 13] > 0.5f);
    O.Init(0, 289);
    for (int32 Y = 4; Y <= 12; ++Y)
        O[Y * 17 + 8] = 1;
    auto Finite = Check(TEXT("finite_wall"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}});
    TestTrue(TEXT("finite wall is traversed around ends"), Finite.Coverage[8 * 17 + 13] > 0.5f);
    TestTrue(TEXT("detour exceeds Euclidean distance"), Finite.Arrival[8 * 17 + 13] > 10);
    O.Init(0, 289);
    for (int32 Y = 4; Y <= 12; ++Y)
        for (int32 X = 6; X <= 14; ++X)
            if (X == 6 || X == 14 || Y == 4 || Y == 12)
                O[Y * 17 + X] = 1;
    Check(TEXT("sealed_ring"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}});
    Check(TEXT("diagonal_block"), {2, 2}, {0, 1, 1, 0}, {{0, 0, 0, 0}}, {{240, FVector4f(-100, -100, 0, 0)}});
    O.Init(0, 289);
    auto Grown = Check(TEXT("grown"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}});
    auto Shrunk =
        Check(TEXT("inhibited"), Size, O, S, {{240, FVector4f(-100, -100, 0, 0)}, {120, FVector4f(3, 8, 6, 1)}});
    auto Recovered =
        Check(TEXT("recovered"), Size, O, S,
              {{240, FVector4f(-100, -100, 0, 0)}, {120, FVector4f(3, 8, 6, 1)}, {120, FVector4f(-100, -100, 0, 0)}});
    TestTrue(TEXT("local inhibition causes retreat"), Shrunk.Coverage[8 * 17 + 3] < Grown.Coverage[8 * 17 + 3] * 0.1f);
    TestTrue(TEXT("release regrows"), Recovered.Coverage[8 * 17 + 3] > 0.9f);
    auto Reset = Check(TEXT("reset_empty"), Size, O, {}, {{120, FVector4f(-100, -100, 0, 0)}});
    for (float V : Reset.Coverage)
        TestEqual(TEXT("reset without seeds empty"), V, 0.f);
    FFixedClock A, B;
    for (int32 I = 0; I < 120; ++I)
        A.Advance(1. / 30., false);
    for (int32 I = 0; I < 576; ++I)
        B.Advance(1. / 144., false);
    TestEqual(TEXT("30/144 FPS same simulation ticks"), A.Tick, B.Tick);
    TestEqual(TEXT("four seconds =240 ticks"), A.Tick, uint64(240));
    TestEqual(TEXT("paused ticks zero"), A.Advance(1., true), 0);
    A.Reset();
    TestEqual(TEXT("reset clock"), A.Tick, uint64(0));
    auto Paused = Check(TEXT("paused"), Size, O, S, {{0, FVector4f(-100, -100, 0, 0)}});
    for (float V : Paused.Coverage)
        TestEqual(TEXT("paused state unchanged"), V, 0.f);
    auto Outside = Check(TEXT("outside_inhibitor"), Size, O, S, {{240, FVector4f(-500, -500, 4, 1)}});
    for (int32 I = 0; I < 289; ++I)
        TestEqual(TEXT("outside input does not wrap"), Outside.Coverage[I], Grown.Coverage[I]);
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
    FFileHelper::SaveStringToFile(CSV, *(FPaths::ProjectSavedDir() / TEXT("JFA/gpu-growth.csv")));
    return true;
}
