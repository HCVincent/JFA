#include "VineSpaceCompetition.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaturalSpace,"JFA.Cinematic.NaturalSpaceCompetition",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNaturalSpace::RunTest(const FString &){
 using namespace LivingVinesShape;JFA::FSurfaceAtlas A;FString Error;
 TArray<FVector> P={{-200,0,0},{200,0,0},{200,0,440},{-200,0,440},
  {-200,.02,0},{200,.02,0},{200,.02,440},{-200,.02,440}};
 TestTrue(TEXT("natural support with isolated shell"),JFA::BuildTriangleSurface(P,{{0,1,2},{0,2,3},{4,6,5},{4,7,6}},30,true,A,Error));
 if(!A.ActiveNodes)return false;TArray<uint32> O;O.Init(0,A.Frames.Num());
 JFA::FSurfaceHit H;A.ClosestPoint(FVector(-40,0,12),H);
 auto Art=NewObject<ULivingVineArtPreset>();Art->SkeletonMode=ELivingVineSkeletonMode::NaturalSurface;Art->DirectionWeight=.055f;Art->Meander=.45f;
 auto Build=[&](int Seed){FSpaceCompetition S;S.Initialize(A,O,{},H.Cell,650,Seed);return WalkNaturalSurface(A,O,{},Art,S,H.Position,H.Cell,FVector(.28,0,1),400,1,Seed,0);};
 auto W=Build(317),Same=Build(317),Other=Build(318);bool Stable=W.Num()==Same.Num(),Contact=true;double Change=0;
 TestTrue(TEXT("natural leader has useful arc"),W.Num()>65);
 for(int I=0;I<W.Num();++I){Stable&=W[I].Position==Same[I].Position;Contact&=FMath::Abs(W[I].Position.Y)<.001;if(Other.IsValidIndex(I))Change+=FVector::Distance(W[I].Position,Other[I].Position);}
 TestTrue(TEXT("fixed identity seed is exact"),Stable);TestTrue(TEXT("natural path cannot jump isolated shell"),Contact);TestTrue(TEXT("alternate seed changes morphology"),Change>50);
 FSpaceCompetition S;S.Initialize(A,O,{},H.Cell,650,317);bool Isolated=true;
 for(auto X:S.Attractors)Isolated&=FMath::Abs(X.Position.Y)<.001;
 TestTrue(TEXT("attractors cannot come from nearby disconnected shell"),Isolated);
 FVector Probe(-40,0,150);A.ClosestPoint(Probe,H);FVector Pull=S.Attraction(A,O,H.Cell,H.Position,FVector::UpVector,95);
 for(auto &X:S.Attractors)X.Served=true;
 TestTrue(TEXT("served space ceases attracting"),!Pull.IsNearlyZero()&&S.Attraction(A,O,H.Cell,H.Position,FVector::UpVector,95).IsNearlyZero());
 // Nearby points on isolated sheets must not occupy each other's space.
 S.Occupy(H.Position,H.Cell);JFA::FSurfaceHit Back;A.ClosestPoint(FVector(-40,.02,150),Back);
 TestTrue(TEXT("occupancy cannot suppress the facing disconnected sheet"),!S.Crowded(Back.Position,Back.Cell,0,20));
 FLivingVineGuide Exclusion;Exclusion.Kind=ELivingVineGuideKind::Exclusion;
 Exclusion.Center=FVector(0,0,110);Exclusion.HalfExtent=FVector(250,8,12);
 A.ClosestPoint(FVector(-40,0,12),H);TArray<FLivingVineGuide> Guides={Exclusion};
 FSpaceCompetition Cut;Cut.Initialize(A,O,Guides,H.Cell,650,317);
 auto Stopped=WalkNaturalSurface(A,O,Guides,Art,Cut,H.Position,H.Cell,FVector::UpVector,400,1,317,0);
 bool Legal=!Stopped.IsEmpty();for(int I=1;I<Stopped.Num();++I)Legal&=!Exclusion.Intersects(Stopped[I-1].Position,Stopped[I].Position,1);
 TestTrue(TEXT("natural segment radius cannot cross a forbidden strip"),Legal&&Stopped.Last().Position.Z<98);
 O[H.Cell]=1;FSpaceCompetition Blocked;Blocked.Initialize(A,O,{},H.Cell,650,317);
 TestTrue(TEXT("masked root has no attractors or generated branch"),Blocked.Attractors.IsEmpty()&&WalkNaturalSurface(A,O,{},Art,Blocked,H.Position,H.Cell,FVector::UpVector,400,1,317,0).IsEmpty());
 JFA::FSurfaceAtlas Fold;
 TestTrue(TEXT("topologically joined ninety degree fold"),JFA::BuildTriangleSurface({FVector(-80,0,0),FVector(80,0,0),FVector(80,0,80),FVector(-80,0,80),FVector(80,80,80),FVector(-80,80,80)},{{0,1,2},{0,2,3},{3,2,4},{3,4,5}},24,true,Fold,Error));
 O.Init(0,Fold.Frames.Num());Fold.ClosestPoint(FVector(13,0,78),H);FSurfaceSample Next;
 TestTrue(TEXT("exact triangle transport crosses corner without clamping to graph edge"),AdvanceAttached(Fold,O,{},H.Position,H.Cell,FVector::UpVector,8,1,Next)&&Next.Position.Y>5.9&&FMath::Abs(Next.Position.Z-80)<.0001);
 JFA::FSurfaceAtlas Tall;TestTrue(TEXT("long support for bounded generation"),JFA::BuildTriangleSurface({FVector(-1000,0,0),FVector(1000,0,0),FVector(1000,0,2200),FVector(-1000,0,2200)},{{0,1,2},{0,2,3}},100,true,Tall,Error));
 O.Init(0,Tall.Frames.Num());Tall.ClosestPoint(FVector(0,0,12),H);Art->InternodeLength=2;Art->Meander=0;Art->DirectionWeight=0;
 FSpaceCompetition Limited;Limited.Initialize(Tall,O,{},H.Cell,2400,317);
 auto Long=WalkNaturalSurface(Tall,O,{},Art,Limited,H.Position,H.Cell,FVector::UpVector,2400,1,317,0);
 TestTrue(TEXT("requested long arc obeys hard per-leader sample budget"),Long.Num()>200&&Long.Num()<=301);
 Art->NaturalCanopy=true;Art->InternodeLength=3;
 auto Lateral=[&](float Uplift,int Seed){Art->LateralUplift=Uplift;FSpaceCompetition S;S.Initialize(Tall,O,{},H.Cell,500,Seed);for(auto& X:S.Attractors)X.Served=true;return WalkNaturalSurface(Tall,O,{},Art,S,H.Position,H.Cell,FVector::ForwardVector,180,.5f,Seed,1);};
 bool Climbs=true,SameStart=true,Attached=true;
 for(int Seed:{317,911,2027}){auto Flat=Lateral(0,Seed),Up=Lateral(.78f,Seed);Climbs&=Up.Num()>20&&Flat.Num()>20&&Up.Last().Position.Z>Flat.Last().Position.Z+30;
  SameStart&=Up.Num()>3&&Flat.Num()>3&&Up[3].Position.Equals(Flat[3].Position,.001);
  for(auto X:Up)Attached&=FMath::Abs(X.Position.Y)<.001;
 }
 TestTrue(TEXT("lateral uplift bends three independent shoots toward preferred growth after spreading"),Climbs&&SameStart);
 TestTrue(TEXT("uplift retains actual triangle support contact"),Attached);
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNaturalFrames,"JFA.Cinematic.TransportedStemFrames",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FNaturalFrames::RunTest(const FString &){
 FVector T(0,0,1),Side(1,0,0);bool Valid=true;double Lowest=1;
 for(int I=1;I<=240;++I){double A=I*.023;FVector Next=FVector(.16*FMath::Sin(A),.16*FMath::Cos(A),1).GetSafeNormal();FVector N(FMath::Cos(A),FMath::Sin(A),0);
  FVector S=LivingVinesShape::TransportSide(T,Next,Side,N);Valid&=!S.ContainsNaN()&&FMath::Abs(S.Size()-1)<.00001&&FMath::Abs(FVector::DotProduct(S,Next))<.00001;Lowest=FMath::Min(Lowest,FVector::DotProduct(S,Side));T=Next;Side=S;}
 TestTrue(TEXT("unit orthogonal finite sweep axes across closed turn"),Valid);TestTrue(TEXT("no abrupt side-frame inversion"),Lowest>.9);
 auto Opposite=LivingVinesShape::TransportSide(T,-T,Side,FVector::UpVector);TestTrue(TEXT("antiparallel guard produces finite orthogonal axis"),!Opposite.ContainsNaN()&&FMath::Abs(FVector::DotProduct(Opposite,T))<.00001);
 return true;
}
