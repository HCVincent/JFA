#include "JFAGrowth.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASeedBirth,"JFA.Growth.SeedBirthTimes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FJFASeedBirth::RunTest(const FString&)
{
 FIntPoint Size(80,24);TArray<uint32> O;O.Init(0,Size.X*Size.Y);
 for(int Y=0;Y<20;++Y)O[Y*Size.X+40]=1;
 TArray<JFA::FSeed> S={{3,12,0,0},{70,12,1,120}};
 auto A=JFA::ExactArrival(Size,O,MakeArrayView(S.GetData(),1));auto B=JFA::ExactArrival(Size,O,MakeArrayView(S.GetData()+1,1));
 auto R=JFA::ReadbackGrowth(Size,O,S,{{60,FVector4f(-100,-100,0,0)}},Size.X*Size.Y,16.f/60);
 TestTrue(TEXT("birth-time real RHI readback"),R.Ready);if(!R.Ready)return false;
 int Bad=0;for(int I=0;I<A.Num();++I){float E=FMath::Min(A[I],B[I]+32);if((E>1e19)!=(R.Arrival[I]>1e19)||(E<1e19&&FMath::Abs(E-R.Arrival[I])>.001))++Bad;}
 TestEqual(TEXT("weighted seed times agree with independent Dijkstra minima"),Bad,0);
 TestEqual(TEXT("unborn remote seed produces no early coverage"),R.Coverage[12*Size.X+70],0.f);
 auto Later=JFA::ReadbackGrowth(Size,O,S,{{300,FVector4f(-100,-100,0,0)}},Size.X*Size.Y,16.f/60);
 TestTrue(TEXT("later actual GPU readback"),Later.Ready);if(Later.Ready)TestTrue(TEXT("new seed matures after its birth"),Later.Coverage[12*Size.X+70]>.9f);
 return true;
}
