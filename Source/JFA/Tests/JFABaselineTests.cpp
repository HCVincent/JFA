#include "DynamicRHI.h"
#include "Misc/AutomationTest.h"
#include "RHI.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFARuntimeTest, "JFA.Runtime.Baseline",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FJFARuntimeTest::RunTest(const FString &)
{
    TestNotNull(TEXT("RHI initialized"), GDynamicRHI);
    TestFalse(TEXT("Real rendering hardware required"), GUsingNullRHI);
    AddInfo(FString::Printf(TEXT("Adapter=%s RHI=%s"), *GRHIAdapterName,
                            GDynamicRHI ? GDynamicRHI->GetName() : TEXT("missing")));
    return true;
}
