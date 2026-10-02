#include "VineExploringGrowth.h"

namespace LivingVinesShape {
namespace {
bool ReachableHit(const JFA::FSurfaceHit& H,TConstArrayView<uint32> Mask,TConstArrayView<uint8> Reachable) {
 return Mask.IsValidIndex(H.Cell)&&!Mask[H.Cell]&&Reachable.IsValidIndex(H.Cell)&&Reachable[H.Cell];
}
bool ClearSegment(const JFA::FSurfaceAtlas& A,FVector P,FVector Q) {
 const FVector D=Q-P;const double L=D.Size();if(L<.0001)return true;
 JFA::FSurfaceHit H;return !A.Raycast(P+D/L*.001,D/L,H)||H.Distance>=L-.002;
}
bool ClearStem(const JFA::FSurfaceAtlas& A,FVector P,FVector Q,float R0,float R1,int C0,int C1) {
 if(!ClearSegment(A,P,Q))return false;
 // Check the swept radius against both incident patches. Centerline-only
 // rays allow a thick stem to graze through the support at a corner.
 const int Steps=FMath::Clamp(FMath::CeilToInt(FVector::Distance(P,Q)/FMath::Max(.1f,FMath::Min(R0,R1))),2,24);
 for(int I=1;I<=Steps;++I){const float T=float(I)/Steps,R=FMath::Lerp(R0,R1,T);const FVector V=FMath::Lerp(P,Q,T);
  for(int Cell:{C0,C1}){JFA::FSurfaceHit H;if(A.ClosestPoint(V,H,Cell)&&H.Distance<R-.005f)return false;}
 }
 return true;
}
}

bool AdvanceFreeShoot(const JFA::FSurfaceAtlas& A,TConstArrayView<uint32> Mask,
 TConstArrayView<uint8> Reachable,TConstArrayView<FLivingVineGuide> Guides,const FSurfaceSample& Last,
 FVector Aim,EShootRole Role,float Step,float Radius,float MaxFreeLength,float Gravity,FSurfaceSample& Out) {
 if(Step<=0||MaxFreeLength<=0||Last.UnsupportedLength>=MaxFreeLength)return false;
 Step=FMath::Min(Step,MaxFreeLength-Last.UnsupportedLength);
 JFA::FSurfaceHit Near;const bool HasNear=A.ClosestPoint(Last.Position,Near)&&ReachableHit(Near,Mask,Reachable);
 const float Free=Last.UnsupportedLength;
 FVector Force=FVector::DownVector*Gravity*.09f*(Step/3.f);
 if(HasNear){
  const FVector To=Near.Position-Last.Position;
  const float Gap=Near.Distance-Radius;
  // A short bearing shoot curls back toward its support. Explorer tips can
  // bridge an edge, but adhesion fades out beyond their local search range.
  const float Range=Role==EShootRole::Bearing?24.f:50.f;
  if(Gap>1.f&&Gap<Range&&FVector::DotProduct(-To,A.Frames[Near.Cell].Normal)>0)
   Force+=To.GetSafeNormal()*(Role==EShootRole::Bearing?.07f:.055f)*FMath::Clamp(Gap/8.f,.15f,1.f);
 }
 // Integrate speed as well as direction. Normalizing (up + gravity) each
 // step would erase deceleration and make a vertical explorer rise forever.
 FVector Velocity=(Last.Velocity.IsNearlyZero()?Last.Direction:Last.Velocity)*.97+
  (Aim.GetSafeNormal()-Last.Direction)*.35+Force;
 Velocity=Velocity.GetClampedToMaxSize(1.25);
 if(Velocity.IsNearlyZero())Velocity=FVector::DownVector*.01;
 const FVector D=Velocity.GetSafeNormal();const float Travel=FMath::Min(Step*float(Velocity.Size()),MaxFreeLength-Free);
 FVector Q=Last.Position+D*Travel;JFA::FSurfaceHit Impact;
 bool Contact=A.Raycast(Last.Position,D,Impact)&&Impact.Distance<=Travel+Radius+.04f;
 if(!Contact){
  JFA::FSurfaceHit Close;
  if(A.ClosestPoint(Q,Close)&&ReachableHit(Close,Mask,Reachable)&&Close.Distance<=Radius+.18f&&
   FVector::DotProduct(D,A.Frames[Close.Cell].Normal)<-.025){Impact=Close;Contact=true;}
 }
 if(Contact){
  if(!ReachableHit(Impact,Mask,Reachable))return false;
  const FVector N=A.Frames[Impact.Cell].Normal;
  if(FVector::DotProduct(D,N)>=-.001)return false;
  Q=Impact.Position+N*(Radius+.04f);
  if(!ClearStem(A,Last.Position,Q,Last.Radius,Radius,Last.Cell,Impact.Cell)||!LivingVinesArt::SegmentAllowed(Last.Position,Q,Radius,Guides))return false;
  FVector T=FVector::VectorPlaneProject(D,N).GetSafeNormal();
  if(T.IsNearlyZero())T=A.Frames[Impact.Cell].TangentU;
  Out={Q,N,T,Impact.Cell,true,0,Radius};return true;
 }
 if(!ClearStem(A,Last.Position,Q,Last.Radius,Radius,Last.Cell,HasNear?Near.Cell:Last.Cell)||!LivingVinesArt::SegmentAllowed(Last.Position,Q,Radius,Guides))return false;
 JFA::FSurfaceHit H;A.ClosestPoint(Q,H,Last.Cell);
 // Local lookup retains the original support side even next to thin shells.
 const int Cell=ReachableHit(H,Mask,Reachable)?H.Cell:Last.Cell;
 Out={Q,A.Frames[Cell].Normal,D,Cell,false,Free+float(FVector::Distance(Last.Position,Q)),Radius};
 Out.Velocity=Velocity;
 return true;
}

TArray<FExploringBranch> BuildContactScaffold(const JFA::FSurfaceAtlas& A,TConstArrayView<uint32> O,
 TConstArrayView<FLivingVineGuide> Guides,const ULivingVineArtPreset* Art,FVector Start,int32 Cell,
 FVector Heading,int32 Seed,int32 MaxNodes) {
 TArray<FExploringBranch> Branches;
 if(!Art||!A.MeshTriangles.IsValidIndex(Cell)||!O.IsValidIndex(Cell)||O[Cell]||MaxNodes<2)return Branches;
 JFA::FSurfaceHit Root;if(!A.ClosestPoint(Start,Root,Cell))return Branches;
 TArray<uint8> Reachable;Reachable.Init(0,A.ActiveNodes);TArray<int> Queue{Root.Cell};Reachable[Root.Cell]=1;
 for(int I=0;I<Queue.Num();++I)for(int K=0;K<8;++K){int Next=A.Links[Queue[I]*8+K].Target;
  if(Next>=0&&!O[Next]&&!Reachable[Next]){Reachable[Next]=1;Queue.Add(Next);}}
 struct FTip {FRandomStream Random;float Arc=0,Length=0,SinceBud=0,NextBud=0,Bend=0,Target=0;int Turn=0;bool Alive=true;};
 TArray<FTip> Tips;FSpaceCompetition Space;Space.Initialize(A,O,Guides,Root.Cell,Art->MainLength,Seed);
 auto Add=[&](int Parent,int Sample,FSurfaceSample First,int Depth,float Radius,float Length,EShootRole Role,int Key){
  FExploringBranch B;B.ParentBranch=Parent;B.ParentSample=Sample;B.Depth=Depth;B.Radius=Radius;B.Role=Role;B.Samples.Add(First);Branches.Add(MoveTemp(B));
  FTip T;T.Random.Initialize(Key);T.Length=Length;T.NextBud=T.Random.FRandRange(35,58);Tips.Add(T);
 };
 const FVector N=A.Frames[Root.Cell].Normal;Heading=FVector::VectorPlaneProject(Heading,N).GetSafeNormal();
 if(Heading.IsNearlyZero())Heading=A.Frames[Root.Cell].TangentU;
 // A planted root starts as a fine, surface-touching collar and widens along
 // the leader. A full-radius floating first ring exposes a flat cylinder cap.
 const float RootRadius=Art->StemRadius*.015f;
 Add(-1,-1,{Root.Position+N*(RootRadius+.002f),N,Heading,Root.Cell,true,0,RootRadius},0,Art->StemRadius,Art->MainLength,EShootRole::Attached,Seed);
 int Total=1,Axes=1;
 // Establish distributed attachment axes before spending the root budget on
 // local crowns. Otherwise early basal buds starve the upper support.
 for(int Phase=0;Phase<2;++Phase)for(int Round=0;Round<360&&Total<(Phase?MaxNodes:FMath::Max(2,int(MaxNodes*.42f)));++Round){
  bool Alive=false;const int Count=Branches.Num();
  for(int B=0;B<Count&&Total<MaxNodes;++B){
   auto& Tip=Tips[B];auto& Branch=Branches[B];if(!Tip.Alive||(!Phase&&Branch.Role!=EShootRole::Attached))continue;Alive=true;
   const auto Last=Branch.Samples.Last();const int Order=Branch.Samples.Num();
   const auto Role=Branch.Role;const float Step=Art->InternodeLength*(Role==EShootRole::Attached?2.6f:1.25f);
   if(Tip.Arc>=Tip.Length||Order>=300){Tip.Alive=false;continue;}
   if(Order>=Tip.Turn){Tip.Target=Tip.Random.FRandRange(-1,1);Tip.Turn=Order+Tip.Random.RandRange(5,12);}
   Tip.Bend=FMath::Lerp(Tip.Bend,Tip.Target,.2f);
   const FVector Side=FVector::CrossProduct(Last.Direction,Last.Normal).GetSafeNormal();
   FVector Aim=(Last.Direction+Side*Tip.Bend*Art->Meander*.34f).GetSafeNormal();
   const float Progress=FMath::Clamp((Tip.Arc+Step)/Tip.Length,0.f,1.f);
   float Radius=Branch.Radius*(.16f+.84f*FMath::Pow(1-Progress,.85f));
   if(B==0)Radius*=FMath::Lerp(.2f,1.f,FMath::SmoothStep(0.f,5.f,float(Order)));
   FSurfaceSample Next;TArray<FSurfaceSample> Accepted;bool Moved=false;
   if(Last.Attached){
    JFA::FSurfaceHit H;A.ClosestPoint(Last.Position,H,Last.Cell);
    Aim=LivingVinesArt::GuideDirection(H.Position,Last.Normal,Aim,Art,Guides);
    for(double Turn:{0.,.3,-.3,.6,-.6}){
     FSurfaceSample W;TArray<FSurfaceSample> Crossings;
     if(!AdvanceAttached(A,O,Guides,H.Position,H.Cell,(Aim+Side*Turn).GetSafeNormal(),FMath::Min(Step,Tip.Length-Tip.Arc),Radius,W,&Crossings))continue;
     // Explorer tips can leave a convex ledge along their old tangent.
     if(Role==EShootRole::Explorer&&FVector::DotProduct(W.Normal,Last.Normal)<.65&&Order>4&&Last.Direction.Z<=.15)break;
     TArray<FSurfaceSample> Candidate;
     for(int C=0;C+1<Crossings.Num();C+=2){const auto& In=Crossings[C];const auto& Exit=Crossings[C+1];
      const double Dot=FVector::DotProduct(In.Normal,Exit.Normal);
      if(FVector::DotProduct(In.Direction,Exit.Normal)>0){
       // Follow a real convex edge with a radius-clear arc. A direct chord
       // between the two offset faces would cut through the corner.
       for(int K=0;K<=4;++K){const float U=K*.25f;const FVector CN=FMath::Lerp(In.Normal,Exit.Normal,U).GetSafeNormal();
        Candidate.Add({In.Position+CN*(Radius+.05f),CN,FMath::Lerp(In.Direction,Exit.Direction,U).GetSafeNormal(),K<2?In.Cell:Exit.Cell,true,0,Radius});}
      }else if(Dot>-.98){const FVector Miter=In.Position+(In.Normal+Exit.Normal)*((Radius+.05f)/(1+Dot));
       Candidate.Add({Miter,Exit.Normal,Exit.Direction,Exit.Cell,true,0,Radius});}
     }
     W.Position+=W.Normal*(Radius+.04f);W.Radius=Radius;Candidate.Add(W);
     bool Clear=true;auto PreviousSample=Last;for(const auto& C:Candidate){Clear&=ClearStem(A,PreviousSample.Position,C.Position,PreviousSample.Radius,C.Radius,PreviousSample.Cell,C.Cell)&&LivingVinesArt::SegmentAllowed(PreviousSample.Position,C.Position,Radius,Guides);PreviousSample=C;}
     if(!Clear)continue;
     if(Order>5&&Role==EShootRole::Attached&&Space.Crowded(W.Position,W.Cell,0,Step*.48f))continue;
     Next=W;Accepted=MoveTemp(Candidate);Moved=true;break;
    }
    if(!Moved&&Role==EShootRole::Explorer)
     Moved=AdvanceFreeShoot(A,O,Reachable,Guides,Last,Aim+Last.Normal*.1,Role,Step,Radius,Art->MaxUnsupportedLength,Art->ShootGravity,Next);
   }else{
    const float MaxFree=Role==EShootRole::Bearing?FMath::Min(Art->MaxUnsupportedLength,55.f):Art->MaxUnsupportedLength;
    Moved=AdvanceFreeShoot(A,O,Reachable,Guides,Last,Aim,Role,Step,Radius,MaxFree,Art->ShootGravity,Next);
   }
   if(!Moved||FVector::DistSquared(Last.Position,Next.Position)<.0001){Tip.Alive=false;continue;}
   if(Accepted.IsEmpty())Accepted.Add(Next);
   float Distance=0;FVector Previous=Last.Position;
   for(const auto& C:Accepted){if(Total>=MaxNodes)break;if(FVector::DistSquared(Previous,C.Position)<.0001)continue;
    Distance+=FVector::Distance(Previous,C.Position);Previous=C.Position;Branch.Samples.Add(C);++Total;}
   Next=Branch.Samples.Last();Tip.Arc+=Distance;Tip.SinceBud+=Distance;
   if(Next.Attached)Space.Occupy(Next.Position,Next.Cell);
   const float Density=Art->BranchDensity*LivingVinesArt::GuideDensity(Next.Position,Guides);
   const bool CrownBud=Role==EShootRole::Bearing&&Branch.Depth<=3&&Tip.Arc>Tip.Length*.45f&&Tip.NextBud<FLT_MAX;
   if((Role==EShootRole::Bearing&&!CrownBud)||(!Next.Attached&&!CrownBud)||Order<4||Density<=0||(!CrownBud&&Tip.SinceBud<Tip.NextBud/FMath::Max(.05f,Density))||Total>=MaxNodes||Branches.Num()>=160)continue;
   const float Choice=Tip.Random.FRand(),Sign=Tip.Random.FRand()<.5f?-1.f:1.f;
   EShootRole ChildRole=EShootRole::Bearing;
   if(!CrownBud&&Axes<8&&Choice<.34f&&Branch.Depth<3)ChildRole=EShootRole::Attached;
   else if(!CrownBud&&Choice>.88f&&Branch.Depth<3)ChildRole=EShootRole::Explorer;
   auto Child=Next;const FVector S=FVector::CrossProduct(Next.Direction,Next.Normal).GetSafeNormal();
   Child.Direction=(Next.Direction*Tip.Random.FRandRange(.15f,.75f)+S*Sign*Tip.Random.FRandRange(.8f,1.3f)).GetSafeNormal();
   float Length=Art->SideLength*Tip.Random.FRandRange(.7f,1.3f);
   if(ChildRole==EShootRole::Attached){++Axes;Length=FMath::Max(Length,Art->MainLength*.5f);}
   if(ChildRole==EShootRole::Bearing){
    Child.Direction=(Child.Direction+Next.Normal*Tip.Random.FRandRange(.35f,.95f)).GetSafeNormal();
    Child.Attached=false;Child.UnsupportedLength=Next.Attached?0:Next.UnsupportedLength;
    Length=Tip.Random.FRandRange(CrownBud?18:28,CrownBud?38:65);
   }
   const float ChildRadius=Next.Radius*(ChildRole==EShootRole::Bearing?.42f:.62f);
   Child.Radius=ChildRadius;
   Child.Velocity=FVector::ZeroVector;
   const int Key=Tip.Random.RandRange(1,MAX_int32-1),ParentSample=Branch.Samples.Num()-1,Depth=Branch.Depth+1;
   Tip.SinceBud=0;Tip.NextBud=CrownBud?FLT_MAX:Tip.Random.FRandRange(30.f,55.f);
   Add(B,ParentSample,Child,Depth,ChildRadius,Length,ChildRole,Key);++Total;
  }
  if(!Alive)break;
 }
 return Branches;
}
}
