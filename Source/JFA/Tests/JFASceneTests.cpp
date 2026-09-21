#include "JFAGrowth.h"
#include "JFAScene.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASceneOracle, "JFA.Growth.DemoResolution",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFASceneOracle::RunTest(const FString &)
{
    for (FIntPoint Size : {FIntPoint(96, 64), FIntPoint(192, 128)})
    {
        TArray<JFA::FSeed> S;
        TArray<uint32> O;
        int32 Bound = JFA::BuildScene(Size, 3, S, O);
        auto Exact = JFA::ExactArrival(Size, O, S);
        auto GPU = JFA::ReadbackGrowth(Size, O, S, {{600, FVector4f(-100, -100, 0, 0)}}, Bound);
        TestTrue(TEXT("demo real GPU readback"), GPU.Ready);
        if (!GPU.Ready)
            return false;
        int32 Wrong = 0, Leak = 0;
        for (int32 I = 0; I < Exact.Num(); ++I)
        {
            Wrong += Exact[I] != GPU.Arrival[I];
            if ((O[I] || Exact[I] > 1e19) && GPU.Coverage[I] != 0)
                ++Leak;
        }
        TestEqual(TEXT("all demo arrivals exact with runtime bound"), Wrong, 0);
        TestEqual(TEXT("no demo obstacle or sealed ring leak"), Leak, 0);
        TestTrue(TEXT("bounded dispatch count"), Bound < Size.X * Size.Y);
    }
    return true;
}
