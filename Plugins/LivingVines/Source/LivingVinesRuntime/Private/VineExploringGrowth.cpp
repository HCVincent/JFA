#include "VineExploringGrowth.h"
namespace LivingVinesShape {
TArray<FExploringBranch> BuildExploringScaffold(const JFA::FSurfaceAtlas& A,TConstArrayView<uint32> O,
 TConstArrayView<FLivingVineGuide> Guides,const ULivingVineArtPreset* Art,FVector Start,int32 Cell,
 FVector Heading,int32 Seed,int32 MaxNodes)
{
 TArray<FExploringBranch> Branches;
 if(!Art||!A.MeshTriangles.IsValidIndex(Cell)||!O.IsValidIndex(Cell)||O[Cell]||MaxNodes<2)return Branches;
 JFA::FSurfaceHit Hit;if(!A.ClosestPoint(Start,Hit,Cell))return Branches;
 const FVector N=A.Frames[Hit.Cell].Normal;
 Heading=FVector::VectorPlaneProject(Heading,N).GetSafeNormal();if(Heading.IsNearlyZero())Heading=A.Frames[Hit.Cell].TangentU;
 struct FTip {FRandomStream Random;float Arc=0,Length=0,SinceBud=0,NextBud=0,Bend=0,TargetBend=0;int NextTurn=0;bool Alive=true;};
 TArray<FTip> Tips;
 FSpaceCompetition Space;Space.Initialize(A,O,Guides,Hit.Cell,Art->MainLength,Seed);
 auto AddTip=[&](int Parent,int Sample,FSurfaceSample First,int Depth,float Radius,float Length,int TipSeed){
  FExploringBranch B;B.ParentBranch=Parent;B.ParentSample=Sample;B.Depth=Depth;B.Radius=Radius;B.Samples.Add(First);Branches.Add(MoveTemp(B));
  FTip T;T.Random.Initialize(TipSeed);T.Length=Length;T.NextBud=T.Random.FRandRange(Depth?24.f:42.f,Depth?55.f:85.f);Tips.Add(T);
 };
 AddTip(-1,-1,{Hit.Position,N,Heading,Hit.Cell},0,Art->StemRadius,Art->MainLength,Seed);
 int Total=1;
 for(int Round=0;Round<300 && Total<MaxNodes;++Round){
  bool Alive=false;const int Count=Branches.Num();
  // Snapshot the active list: every existing tip gets one step before any new
  // bud joins the next round. There is no frame-time/global RNG dependency.
  for(int B=0;B<Count && Total<MaxNodes;++B){
   auto& Tip=Tips[B];auto& Branch=Branches[B];if(!Tip.Alive)continue;Alive=true;
   const auto Last=Branch.Samples.Last();const int Depth=Branch.Depth,Order=Branch.Samples.Num();
   const double Step=Art->InternodeLength*(Depth<2?2.:1.33);
   if(Tip.Arc>=Tip.Length||Order>=300){Tip.Alive=false;continue;}
   if(Order>=Tip.NextTurn){Tip.TargetBend=Tip.Random.FRandRange(-1.f,1.f);Tip.NextTurn=Order+Tip.Random.RandRange(6,17);}
   Tip.Bend=FMath::Lerp(Tip.Bend,Tip.TargetBend,.18f);
   const FVector Side=FVector::CrossProduct(Last.Direction,Last.Normal).GetSafeNormal();
   const FVector Pull=Space.Attraction(A,O,Last.Cell,Last.Position,Last.Direction,85);
   FVector Aim=(Last.Direction+Pull*.12+Side*(Tip.Bend*Art->Meander*.42)).GetSafeNormal();
   Aim=LivingVinesArt::GuideDirection(Last.Position,Last.Normal,Aim,Art,Guides);
   FSurfaceSample Next;bool Moved=false;
   for(double Turn:{0.,.35,-.35,.7,-.7}){
    if(!AdvanceAttached(A,O,Guides,Last.Position,Last.Cell,(Aim+Side*Turn).GetSafeNormal(),FMath::Min(Step,double(Tip.Length-Tip.Arc)),Branch.Radius,Next))continue;
    if(Order>6&&Space.Crowded(Next.Position,Next.Cell,0,Step*.55f))continue;
    Moved=true;break;
   }
   if(!Moved){Tip.Alive=false;continue;}
   Next.Direction=(FQuat::FindBetweenNormals(Last.Normal,Next.Normal).RotateVector(Last.Direction)*.55+Next.Direction*.45).GetSafeNormal();
   const float Distance=FVector::Distance(Last.Position,Next.Position);
   Tip.Arc+=Distance;Tip.SinceBud+=Distance;Branch.Samples.Add(Next);++Total;Space.Occupy(Next.Position,Next.Cell);
   const float Density=Art->BranchDensity*LivingVinesArt::GuideDensity(Next.Position,Guides);
   if(Depth>=3||Order<6||Density<=0||Tip.SinceBud<Tip.NextBud/FMath::Max(.05f,Density)||Total>=MaxNodes||Branches.Num()>=96)continue;
   const float Sign=Tip.Random.FRand()>.5f?1.f:-1.f;
   const FVector ChildSide=FVector::CrossProduct(Next.Direction,Next.Normal).GetSafeNormal();
   auto Child=Next;Child.Direction=(Next.Direction*Tip.Random.FRandRange(.4f,.9f)+ChildSide*Sign*Tip.Random.FRandRange(.7f,1.1f)).GetSafeNormal();
   const bool Explorer=Depth==0&&Tip.Random.FRand()<.6f;
   const float Length=(Depth==0?(Explorer?FMath::Max(Art->SideLength,Art->MainLength*.72f):Art->SideLength):Art->TwigLength)*Tip.Random.FRandRange(.65f,1.15f);
   const float Radius=Branch.Radius*(Explorer?.67f:.52f);
   const int ChildSeed=Tip.Random.RandRange(1,MAX_int32-1),ParentSample=Branch.Samples.Num()-1;
   Tip.SinceBud=0;Tip.NextBud=Tip.Random.FRandRange(Depth?28.f:48.f,Depth?62.f:95.f);
   // AddTip can reallocate both arrays. No parent reference is used afterwards.
   AddTip(B,ParentSample,Child,Depth+1,Radius,Length,ChildSeed);++Total;
  }
  if(!Alive)break;
 }
 // The final budget determines each parent's taper. Derive child thickness
 // from that actual attachment ring, not from the parent's untapered base.
 TArray<float> BaseRadii;for(const auto& B:Branches)BaseRadii.Add(B.Radius);
 for(int B=1;B<Branches.Num();++B){auto& Child=Branches[B];const auto& Parent=Branches[Child.ParentBranch];
  const float U=float(Child.ParentSample)/FMath::Max(1,Parent.Samples.Num()-1);
  const float Taper=.20f+.80f*FMath::Pow(1-U,.85f);
  Child.Radius=Parent.Radius*Taper*(BaseRadii[B]/BaseRadii[Child.ParentBranch]);
 }
 return Branches;
}
}
