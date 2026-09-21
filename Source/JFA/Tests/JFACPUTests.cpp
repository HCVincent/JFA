#include "JFAReference.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFACPUContract, "JFA.CPU.ExactNearestContract",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFACPUContract::RunTest(const FString &)
{
    using namespace JFA;
    TestTrue(TEXT("Invalid dimensions rejected"), ExactNearest({0, 4}, {}).Distance.IsEmpty());
    auto None = ExactNearest({3, 7}, {});
    TestEqual(TEXT("Empty size"), None.Nearest.Num(), 21);
    for (int32 I = 0; I < 21; ++I)
    {
        TestEqual(TEXT("No seed ID"), None.Nearest[I].Id, -1);
        TestEqual(TEXT("No seed distance"), None.Distance[I], Unreachable);
    }
    TArray<FSeed> Seeds = {{0, 0, 9, 0}};
    auto One = ExactNearest({4, 5}, Seeds);
    TestEqual(TEXT("3-4-5 distance"), One.Distance[19], 5.f);
    Seeds = {{0, 0, 8, 0}, {2, 0, 3, 0}, {0, 0, 2, 0}, {-1, 0, 0, 0}, {99, 99, 1, 0}};
    auto Tie = ExactNearest({3, 7}, Seeds);
    TestEqual(TEXT("duplicate takes lower ID"), Tie.Nearest[0].Id, 2);
    TestEqual(TEXT("tie takes lower ID"), Tie.Nearest[1].Id, 2);
    Seeds = {{0, 8, 4, 0}};
    auto Narrow = ExactNearest({1, 9}, Seeds);
    TestEqual(TEXT("narrow edge"), Narrow.Distance[0], 8.f);
    TestEqual(TEXT("corner seed"), Narrow.Distance[8], 0.f);
    Seeds = {{4, 2, 0, 0}, {0, 0, 1, 0}};
    auto NPOT = ExactNearest({5, 3}, Seeds);
    TestEqual(TEXT("NPOT exact"), NPOT.Distance[9], 1.f);
    AddInfo(TEXT(
        "Contract: pixel centers, lower-ID tie break, invalid/outside seeds ignored, finite no-seed sentinel 1e20."));
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFACPUReachability, "JFA.CPU.ConstrainedDijkstra",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFACPUReachability::RunTest(const FString &)
{
    using namespace JFA;
    const FIntPoint Size(9, 9);
    TArray<uint32> O;
    O.Init(0, 81);
    TArray<FSeed> S = {{1, 4, 0, 0}};
    for (int32 Y = 0; Y < 9; ++Y)
        O[Y * 9 + 4] = 1;
    auto Closed = ExactArrival(Size, O, S);
    TestEqual(TEXT("solid wall unreachable"), Closed[4 * 9 + 7], Unreachable);
    O[1 * 9 + 4] = 0;
    auto Gap = ExactArrival(Size, O, S);
    TestEqual(TEXT("gap path travels around wall"), Gap[4 * 9 + 7], 12.f);
    O.Init(0, 81);
    for (int32 Y = 2; Y <= 6; ++Y)
        for (int32 X = 3; X <= 7; ++X)
            if (X == 3 || X == 7 || Y == 2 || Y == 6)
                O[Y * 9 + X] = 1;
    auto Ring = ExactArrival(Size, O, S);
    TestEqual(TEXT("sealed interior unreachable"), Ring[4 * 9 + 5], Unreachable);
    TArray<uint32> Corners = {0, 1, 1, 0};
    auto Diagonal = ExactArrival({2, 2}, Corners, TArray<FSeed>{{0, 0, 0, 0}});
    TestEqual(TEXT("no diagonal corner cut"), Diagonal[3], Unreachable);
    return true;
}
