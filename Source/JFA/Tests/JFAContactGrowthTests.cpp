#include "VineExploringGrowth.h"
#include "VineIvyFoliage.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FContactGrowthTest,"JFA.Cinematic.ContactGravityReattachment",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FContactGrowthTest::RunTest(const FString&){
 using namespace LivingVinesShape;FString Error;JFA::FSurfaceAtlas Floor;
 if(!JFA::BuildTriangleSurface({{-400,-400,0},{400,-400,0},{400,400,0},{-400,400,0}},{{0,1,2},{0,2,3}},80,true,Floor,Error,true)){AddError(Error);return false;}
 TArray<uint32> Mask;Mask.Init(0,Floor.ActiveNodes);TArray<uint8> Reach;Reach.Init(1,Floor.ActiveNodes);
 JFA::FSurfaceHit Hit;Floor.ClosestPoint(FVector(0,0,20),Hit);
 FSurfaceSample S{FVector(0,0,20),FVector::UpVector,FVector(1,0,.15).GetSafeNormal(),Hit.Cell,false,0,.3f};
 auto NoGravity=S;bool Reattached=false,Bounded=true;double GravityDifference=0;int Steps=0;
 for(int I=0;I<80;++I){FSurfaceSample Next;
  if(!AdvanceFreeShoot(Floor,Mask,Reach,{},S,S.Direction,EShootRole::Explorer,3,.3,110,.85,Next))break;
  Bounded&=Next.UnsupportedLength<=110.001&&Next.Position.Z>=.299;
  S=Next;++Steps;
  FSurfaceSample Control;if(AdvanceFreeShoot(Floor,Mask,Reach,{},NoGravity,NoGravity.Direction,EShootRole::Explorer,3,.3,110,0,Control))NoGravity=Control;
  GravityDifference=FMath::Max(GravityDifference,NoGravity.Position.Z-S.Position.Z);
  if(S.Attached){Reattached=S.UnsupportedLength==0&&FMath::Abs(S.Position.Z-.34)<.001;break;}
 }
 TestTrue(TEXT("unsupported explorer bends downward more with gravity and physically reattaches"),Reattached&&Bounded&&GravityDifference>1);
 TestTrue(TEXT("contact requires a non-empty continuous trajectory"),Steps>5);
 FSurfaceSample Vertical{FVector(0,0,20),FVector::UpVector,FVector::UpVector,Hit.Cell,false,0,.3f};bool Turned=false,VerticalContact=false;double Peak=20;
 for(int I=0;I<100;++I){FSurfaceSample V;if(!AdvanceFreeShoot(Floor,Mask,Reach,{},Vertical,Vertical.Direction,EShootRole::Explorer,3,.3,110,.85,V))break;
  Turned|=V.Direction.Z<0;Peak=FMath::Max(Peak,V.Position.Z);Vertical=V;if(V.Attached){VerticalContact=true;break;}}
 TestTrue(TEXT("exactly vertical detached tips lose speed, turn downward and return; normalization cannot erase gravity"),Turned&&VerticalContact&&Peak>20&&Peak<65);
 Reach.Init(0,Floor.ActiveNodes);FSurfaceSample Near{FVector(0,0,1),FVector::UpVector,FVector::DownVector,Hit.Cell,false,8,.3},Out;
 TestFalse(TEXT("a nearby unreachable sheet cannot become a reattachment shortcut"),AdvanceFreeShoot(Floor,Mask,Reach,{},Near,Near.Direction,EShootRole::Explorer,3,.3,110,.85,Out));
 Reach.Init(1,Floor.ActiveNodes);Near.Position.Z=50;Near.UnsupportedLength=110;
 TestFalse(TEXT("unsupported length hard limit terminates the tip"),AdvanceFreeShoot(Floor,Mask,Reach,{},Near,Near.Direction,EShootRole::Explorer,3,.3,110,.85,Out));
 FLivingVineGuide Box;Box.Kind=ELivingVineGuideKind::Exclusion;Box.Center=FVector(0,0,48);Box.HalfExtent=FVector(5,5,1);Near.UnsupportedLength=0;
 TestFalse(TEXT("free growth checks every segment against exclusion volumes"),AdvanceFreeShoot(Floor,Mask,Reach,{Box},Near,Near.Direction,EShootRole::Explorer,4,.3,110,.85,Out));

 JFA::FSurfaceAtlas Wall;
 if(!JFA::BuildTriangleSurface({{-450,0,0},{450,0,0},{450,0,950},{-450,0,950},{-450,.02,0},{450,.02,0},{450,.02,950},{-450,.02,950}},{{0,1,2},{0,2,3},{4,6,5},{4,7,6}},40,true,Wall,Error,true)){AddError(Error);return false;}
 Mask.Init(0,Wall.ActiveNodes);Wall.ClosestPoint(FVector(0,0,12),Hit);
 auto Art=NewObject<ULivingVineArtPreset>();Art->SkeletonMode=ELivingVineSkeletonMode::NaturalSurface;
 Art->NaturalFoliage=true;Art->NaturalCanopy=true;Art->ExploringGrowth=true;Art->OrganizedFoliage=true;Art->ContactCanopy=true;
 Art->InternodeLength=3;Art->MainLength=820;Art->SideLength=220;Art->TwigLength=95;Art->Meander=.45;Art->DirectionWeight=.055;
 auto Build=[&](int Key,int Budget=2048){return BuildContactScaffold(Wall,Mask,{},Art,Hit.Position,Hit.Cell,FVector::UpVector,Key,Budget);};
 const auto One=Build(317),Two=Build(317),Other=Build(318);
 TestTrue(TEXT("planted root collar begins at the support with a fine tip rather than a cut full-width cylinder"),!One.IsEmpty()&&One[0].Samples.Num()>3&&One[0].Samples[0].Radius<Art->StemRadius*.02f&&FVector::Distance(One[0].Samples[0].Position,Hit.Position)<.025);
 bool Stable=One.Num()==Two.Num(),Connected=true,Contact=true,Outside=true,FreeLimit=true;int Count=0,Attached=0,Bearing=0,Explorer=0,Resumed=0;double Difference=0,GapMax=0;
 for(int B=0;B<One.Num();++B){const auto& Branch=One[B];Count+=Branch.Samples.Num();
  Attached+=Branch.Role==EShootRole::Attached;Bearing+=Branch.Role==EShootRole::Bearing;Explorer+=Branch.Role==EShootRole::Explorer;
  if(Branch.ParentBranch>=0){const auto& Parent=One[Branch.ParentBranch];Connected&=Branch.ParentBranch<B&&Parent.Samples[Branch.ParentSample].Position==Branch.Samples[0].Position&&Branch.Radius<Parent.Samples[Branch.ParentSample].Radius;}
  for(int J=0;J<Branch.Samples.Num();++J){const auto& P=Branch.Samples[J];Outside&=P.Position.Y<=.001;FreeLimit&=P.UnsupportedLength<=Art->MaxUnsupportedLength+.001;
   if(P.Attached&&J>0){double Gap=FMath::Abs(P.Position.Y)-P.Radius;GapMax=FMath::Max(GapMax,Gap);Contact&=FMath::Abs(Gap-.04)<.002;Resumed+=!Branch.Samples[J-1].Attached;}
   Stable&=Two.IsValidIndex(B)&&Two[B].Samples.IsValidIndex(J)&&P.Position==Two[B].Samples[J].Position&&P.Attached==Two[B].Samples[J].Attached;
   if(Other.IsValidIndex(B)&&Other[B].Samples.IsValidIndex(J))Difference+=FVector::Distance(P.Position,Other[B].Samples[J].Position);
  }
 }
 TestTrue(TEXT("contact scaffold retains deterministic identities with real seed variation"),Stable&&Difference>100);
 TestTrue(TEXT("attached axes, short bearing shoots and explorer axes all receive the bounded root budget"),Count<=2048&&Count>200&&Attached>1&&Bearing>3&&Explorer>0);
 TestTrue(TEXT("attached segments remain at their radius clearance; thin disconnected back sheet is never used"),Contact&&Outside&&FreeLimit);
 TestTrue(TEXT("all branch starts share their actual parent position and fit its radius"),Connected);
 auto Small=Build(317,73);int SmallCount=0;for(auto& B:Small)SmallCount+=B.Samples.Num();TestTrue(TEXT("contact hard node budget remains bounded"),SmallCount<=73&&SmallCount>10);
 // Closed hollow support: a single root must cross the rim and follow the
 // inner wall without a straight chord cutting through the solid annulus.
 JFA::FSurfaceAtlas Tube;TArray<FVector> TP;TArray<FIntVector> TT;constexpr int Sides=32;
 for(int Ring=0;Ring<4;++Ring)for(int K=0;K<Sides;++K){const double Angle=K*2*PI/Sides,Radius=Ring<2?70:50;TP.Add(FVector(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),Ring%2?140:0));}
 for(int K=0;K<Sides;++K){const int J=(K+1)%Sides;
  TT.Append({{K,J,Sides+J},{K,Sides+J,Sides+K},
   {2*Sides+K,3*Sides+J,2*Sides+J},{2*Sides+K,3*Sides+K,3*Sides+J},
   {Sides+K,Sides+J,3*Sides+J},{Sides+K,3*Sides+J,3*Sides+K},
   {K,2*Sides+J,J},{K,2*Sides+K,2*Sides+J}});
 }
 if(!JFA::BuildTriangleSurface(TP,TT,18,true,Tube,Error,true)){AddError(Error);return false;}
 TArray<uint32> TubeMask;TubeMask.Init(0,Tube.ActiveNodes);JFA::FSurfaceHit TubeRoot;Tube.ClosestPoint(FVector(70,0,10),TubeRoot);
 Art->BranchDensity=0;Art->MainLength=650;Art->Meander=0;Art->DirectionWeight=0;
 const auto Around=BuildContactScaffold(Tube,TubeMask,{},Art,TubeRoot.Position,TubeRoot.Cell,FVector::UpVector,773,2048);
 bool Outer=false,Inner=false,Rim=false,NoPenetration=true;int TubeSamples=0;
 for(const auto& B:Around)for(int I=0;I<B.Samples.Num();++I){const auto& TubeSample=B.Samples[I];const FVector Radial=FVector(TubeSample.Position.X,TubeSample.Position.Y,0).GetSafeNormal();
  Outer|=TubeSample.Position.Z>50&&TubeSample.Position.Z<130&&FVector::DotProduct(TubeSample.Normal,Radial)>.8;
  Inner|=TubeSample.Position.Z>10&&TubeSample.Position.Z<125&&FVector::DotProduct(TubeSample.Normal,Radial)<-.8;
  Rim|=TubeSample.Position.Z>=140; ++TubeSamples;
  if(I)for(int K=1;K<=8;++K){const FVector P=FMath::Lerp(B.Samples[I-1].Position,TubeSample.Position,K/8.f);JFA::FSurfaceHit H;
   Tube.ClosestPoint(P,H);NoPenetration&=FVector::DotProduct(P-H.Position,Tube.Frames[H.Cell].Normal)>=-.002&&H.Distance>=FMath::Lerp(B.Samples[I-1].Radius,TubeSample.Radius,K/8.f)-.006;}
 }
 TestTrue(TEXT("one contact leader traverses a hollow tube outer wall, rim and inner wall"),Outer&&Rim&&Inner);
 TestTrue(TEXT("rendered corner polyline and interpolated stem radius do not cut through the hollow support"),NoPenetration&&TubeSamples>30);
 AddInfo(FString::Printf(TEXT("Hollow support: samples=%d outer=%d rim=%d inner=%d noPenetration=%d"),TubeSamples,Outer,Rim,Inner,NoPenetration));
 AddInfo(FString::Printf(TEXT("Contact: nodes=%d roles=%d/%d/%d resumed=%d attachedGap=%.6f; gravity contact steps=%d, gravity/control separation=%.4f"),Count,Attached,Bearing,Explorer,Resumed,GapMax,Steps,GravityDifference));
 return true;
}
