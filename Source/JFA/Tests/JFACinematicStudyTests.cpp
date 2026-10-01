#include "VineSurfaceWalk.h"
#include "VineSpatialLife.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCinematicWalk,"JFA.Cinematic.ContinuousSurfaceWalk",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCinematicWalk::RunTest(const FString&) {
  TArray<FVector> P={{-200,0,0},{200,0,0},{200,0,450},{-200,0,450},
    {-200,.02,0},{200,.02,0},{200,.02,450},{-200,.02,450}};
  JFA::FSurfaceAtlas A;FString Error;
  TestTrue(TEXT("study wall plus isolated thin shell"),JFA::BuildTriangleSurface(P,{{0,1,2},{0,2,3},{4,6,5},{4,7,6}},30,true,A,Error));
  if (!A.ActiveNodes) return false;
  TArray<uint32> O;O.Init(0,A.Frames.Num());
  JFA::FSurfaceHit H;A.ClosestPoint(FVector(-70,0,15),H);
  auto Art=NewObject<ULivingVineArtPreset>();Art->DirectionWeight=.06;Art->Meander=.5;
  auto Walk=[&](int Seed){return LivingVinesShape::WalkSurface(A,O,{},Art,H.Position,H.Cell,FVector(.23,0,1),350,1,Seed);};
  auto W=Walk(73),Same=Walk(73),Other=Walk(197);
  TestTrue(TEXT("continuous path fills bounded length"),W.Num()>70 && W.Num()<100);
  bool Exact=W.Num()==Same.Num(),Contact=true,OffGrid=false;double Difference=0;
  for(int I=0;I<W.Num();++I){Exact&=W[I].Position==Same[I].Position;
    Contact&=FMath::Abs(W[I].Position.Y)<.0001;
    OffGrid|=FVector::Distance(W[I].Position,A.Frames[W[I].Cell].Position)>2;
    if(Other.IsValidIndex(I))Difference+=FVector::Distance(W[I].Position,Other[I].Position);
  }
  TestTrue(TEXT("deterministic positions"),Exact);TestTrue(TEXT("never jumps to isolated 0.02cm shell"),Contact);
  TestTrue(TEXT("positions independent of graph centroids"),OffGrid);
  TestTrue(TEXT("seed changes continuous morphology"),Difference>50);
  FLivingVineGuide G;G.Kind=ELivingVineGuideKind::Exclusion;G.Center=FVector(0,0,180);G.HalfExtent=FVector(300,5,15);
  auto Cut=LivingVinesShape::WalkSurface(A,O,{G},Art,H.Position,H.Cell,FVector(.23,0,1),350,1,73);
  bool Safe=true;for(auto N:Cut)Safe&=N.Position.Z<165;TestTrue(TEXT("hard exclusion stops across full width"),Safe&&Cut.Num()<W.Num());
  return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCinematicSpatialLife,"JFA.Cinematic.FreeSegmentLifeGPU",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCinematicSpatialLife::RunTest(const FString&) {
  using namespace LivingVinesSpatialLife;
  TArray<FNode> N;
  auto Node=[&](FVector P,int Parent,float Birth,int Cell,int Kind){N.Add({FVector4f(P.X,P.Y,P.Z,.3f),FVector4f(float(Parent),Birth,float(Cell),float(Kind))});};
  Node(FVector(0,0,0),-1,0,0,0);Node(FVector(0,0,20),0,.2f,0,0);
  Node(FVector(0,-30,20),1,.5f,-1,1);Node(FVector(0,-80,10),2,.8f,-1,1);
  Node(FVector(30,-30,20),2,.8f,-1,1);Node(FVector(80,0,0),-1,0,1,0);Node(FVector(80,-40,10),5,.5f,-1,1);
  TArray<float> C={1,1},Hold;Hold.Init(0,N.Num());FString CSV=TEXT("case,node,gpu_life,cpu_life,error\n");
  // Independent double CPU oracle evaluates each segment once, then inherits
  // parent results in topological order. Shader walks ancestors per node.
  auto Case=[&](const TCHAR *Name,float Time,FVector4f Clear){
    auto R=ReadbackProbe(N,C,Hold,Time,Clear);TestTrue(TEXT("real spatial shader readback"),R.Ready);if(!R.Ready)return;
    TArray<double> Life;
    for(int I=0;I<N.Num();++I){int Parent=int(N[I].Life.X),Cell=int(N[I].Life.Z);
      FVector B(N[I].PositionRadius.X,N[I].PositionRadius.Y,N[I].PositionRadius.Z),A=B;
      if(Parent>=0)A=FVector(N[Parent].PositionRadius.X,N[Parent].PositionRadius.Y,N[Parent].PositionRadius.Z);
      double Local=N[I].Life.W==0?C[Cell]:1;
      Local=FMath::Min(Local,1.-double(Hold[I]));
      FVector Brush(Clear.X,Clear.Y,Clear.Z);
      if(Clear.W>=0 && FVector::Distance(Brush,FMath::ClosestPointOnSegment(Brush,A,B))<=Clear.W+N[I].PositionRadius.W)Local=0;
      double Value=FMath::Min(Local,FMath::Clamp((double(Time)-N[I].Life.Y)*1.7,0.,1.));
      if(Parent>=0)Value=FMath::Min(Value,Life[Parent]);Life.Add(Value);
      double E=FMath::Abs(Value-R.States[I].X);TestTrue(TEXT("independent CPU oracle <=0.000002"),E<=.000002);
      CSV+=FString::Printf(TEXT("%s,%d,%.8f,%.8f,%.9f\n"),Name,I,R.States[I].X,Value,E);
    }
    if(Clear.W>=0)TestTrue(TEXT("3D mid-segment cut kills descendants but isolates other root"),R.States[2].X==0&&R.States[3].X==0&&R.States[4].X==0&&R.States[6].X>.9);
  };
  Case(TEXT("birth"),.65f,FVector4f(0,0,0,-1));Case(TEXT("mature"),3,FVector4f(0,0,0,-1));
  Case(TEXT("sphere_mid_segment"),3,FVector4f(0,-15,20,.2f));Hold[2]=1;
  Case(TEXT("keep_cleared"),4,FVector4f(0,0,0,-1));C[0]=0;Case(TEXT("attached_parent_retreat"),5,FVector4f(0,0,0,-1));
  C[0]=1;Hold[2]=0;Case(TEXT("recovery_or_replant"),6,FVector4f(0,0,0,-1));
  N[2].Life.X=3;TestFalse(TEXT("forward/cyclic ancestor rejected before GPU"),ReadbackProbe(N,C,Hold,6).Ready);
  IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("JFA")),true);
  FFileHelper::SaveStringToFile(CSV,*(FPaths::ProjectSavedDir()/TEXT("JFA/spatial-life-gpu.csv")));return true;
}
