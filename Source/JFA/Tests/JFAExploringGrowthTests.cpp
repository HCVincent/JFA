#include "VineExploringGrowth.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FExploringGrowthTest,"JFA.Cinematic.ExploringTipScaffold",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FExploringGrowthTest::RunTest(const FString&)
{
 using namespace LivingVinesShape;JFA::FSurfaceAtlas A;FString Error;
 const TArray<FVector> P={{-450,0,0},{450,0,0},{450,0,950},{-450,0,950},{-450,.02,0},{450,.02,0},{450,.02,950},{-450,.02,950}};
 if(!JFA::BuildTriangleSurface(P,{{0,1,2},{0,2,3},{4,6,5},{4,7,6}},40,true,A,Error,true)){AddError(Error);return false;}
 TArray<uint32> O;O.Init(0,A.Frames.Num());JFA::FSurfaceHit H;A.ClosestPoint(FVector(0,0,12),H);
 auto Art=NewObject<ULivingVineArtPreset>();Art->SkeletonMode=ELivingVineSkeletonMode::NaturalSurface;
 Art->NaturalFoliage=true;Art->NaturalCanopy=true;Art->ExploringGrowth=true;Art->InternodeLength=3;Art->MainLength=820;
 Art->SideLength=220;Art->TwigLength=95;Art->Meander=.45;Art->DirectionWeight=.055;
 auto Build=[&](int Seed,TConstArrayView<FLivingVineGuide> Guides={},int Budget=2048){return BuildExploringScaffold(A,O,Guides,Art,H.Position,H.Cell,FVector::UpVector,Seed,Budget);};
 const auto First=Build(317),Same=Build(317),Other=Build(318);
 bool Stable=First.Num()==Same.Num(),Contact=true,Junctions=true,RadiusFits=true;int Nodes=0,LongBranches=0,DeepBranches=0;double Difference=0;
 for(int B=0;B<First.Num();++B){const auto& Branch=First[B];Nodes+=Branch.Samples.Num();LongBranches+=Branch.Samples.Num()>20;DeepBranches+=Branch.Depth>=2&&Branch.Samples.Num()>8;
  Stable&=Same.IsValidIndex(B)&&Same[B].Samples.Num()==Branch.Samples.Num();
  for(int J=0;J<Branch.Samples.Num();++J){const auto& S=Branch.Samples[J];Contact&=FMath::Abs(S.Position.Y)<.001;
   Stable&=Same.IsValidIndex(B)&&Same[B].Samples.IsValidIndex(J)&&Same[B].Samples[J].Position==S.Position;
   if(Other.IsValidIndex(B)&&Other[B].Samples.IsValidIndex(J))Difference+=FVector::Distance(S.Position,Other[B].Samples[J].Position);
  }
  if(Branch.ParentBranch>=0){const auto& Parent=First[Branch.ParentBranch];Junctions&=Branch.ParentBranch<B&&Parent.Samples.IsValidIndex(Branch.ParentSample)&&Branch.Samples[0].Position==Parent.Samples[Branch.ParentSample].Position;
   const float U=float(Branch.ParentSample)/FMath::Max(1,Parent.Samples.Num()-1);
   RadiusFits&=Branch.Radius>0&&Branch.Radius<Parent.Radius*(.20f+.80f*FMath::Pow(1-U,.85f));
  }
 }
 TestTrue(TEXT("fixed seed is exactly deterministic; alternate seed changes shape"),Stable&&Difference>100);
 TestTrue(TEXT("multiple active tips receive useful growth within the original root budget"),LongBranches>=4&&DeepBranches>=4&&Nodes<=2048);
 TestTrue(TEXT("branches retain explicit parent attachments and isolated-sheet contact"),Junctions&&Contact);
 TestTrue(TEXT("every child fits the actual tapered parent attachment ring"),RadiusFits);
 FLivingVineGuide Exclusion;Exclusion.Kind=ELivingVineGuideKind::Exclusion;Exclusion.Center=FVector(0,0,175);Exclusion.HalfExtent=FVector(500,8,12);
 const auto Cut=Build(317,{Exclusion});bool Legal=!Cut.IsEmpty();
 for(const auto& Branch:Cut)for(int J=1;J<Branch.Samples.Num();++J)Legal&=!Exclusion.Intersects(Branch.Samples[J-1].Position,Branch.Samples[J].Position,Branch.Radius);
 TestTrue(TEXT("every incremental segment respects the forbidden strip"),Legal);
 const auto Limited=Build(317,{},73);int LimitedNodes=0;for(auto& B:Limited)LimitedNodes+=B.Samples.Num();
 TestTrue(TEXT("small explicit node budget is hard bounded"),LimitedNodes>20&&LimitedNodes<=73);
 O[H.Cell]=1;TestTrue(TEXT("blocked root creates no scaffold"),Build(317).IsEmpty());
 AddInfo(FString::Printf(TEXT("Exploring scaffold: %d nodes, %d branches, %d useful long axes, %d useful higher-order shoots."),Nodes,First.Num(),LongBranches,DeepBranches));
 return true;
}
