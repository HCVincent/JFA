#include "VineSpaceCompetition.h"
#include <queue>
namespace LivingVinesShape {
bool AdvanceAttached(const JFA::FSurfaceAtlas &A,TConstArrayView<uint32> O,TConstArrayView<FLivingVineGuide> Guides,FVector P,int Cell,FVector Heading,float Length,float Radius,FSurfaceSample &Out,TArray<FSurfaceSample>* Crossings){
 if(!A.MeshTriangles.IsValidIndex(Cell)||!O.IsValidIndex(Cell)||O[Cell]||Length<=0)return false;
 double Remain=Length;
 for(int Pass=0;Pass<8;++Pass){
  auto Face=A.MeshTriangles[Cell];FVector V[3]={A.MeshPositions[Face.X],A.MeshPositions[Face.Y],A.MeshPositions[Face.Z]};
  FVector N=A.Frames[Cell].Normal;Heading=FVector::VectorPlaneProject(Heading,N).GetSafeNormal();if(Heading.IsNearlyZero())return false;
  FVector Q=P+Heading*Remain;
  FVector B=FMath::ComputeBaryCentric2D(P,V[0],V[1],V[2]),E=FMath::ComputeBaryCentric2D(Q,V[0],V[1],V[2]);
  double Fraction=1;int EdgeIndex=-1;
  for(int K=0;K<3;++K)if(E[K]<-1.e-9){double F=FMath::Max(0.,B[K])/(B[K]-E[K]);if(F<Fraction){Fraction=F;EdgeIndex=K;}}
  FVector End=FMath::Lerp(P,Q,Fraction);
  if(!LivingVinesArt::SegmentAllowed(P,End,Radius,Guides))return false;
  if(EdgeIndex<0){Out={Q,N,Heading,Cell};return true;}
  FVector Mid=(V[(EdgeIndex+1)%3]+V[(EdgeIndex+2)%3])*.5;int Next=-1;
  for(int K=0;K<8;++K){int Edge=A.Links[Cell*8+K].Target;
   if(Edge<0 || O[Edge] || FVector::DistSquared(A.Frames[Edge].Position,Mid)>.000001)continue;
   auto F=A.NodeTriangles[Edge];int Other=F.X==Cell?F.Y:F.X;
   if(Other>=0 && !O[Other]){Next=Other;break;}
  }
  // A boundary is a stop. No sideways graph detour or nearest-shell jump.
  if(Next<0)return false;
  FVector NewN=A.Frames[Next].Normal;
  if(Crossings&&FVector::DotProduct(N,NewN)<.9999){
   Crossings->Add({End,N,Heading,Cell});
   Crossings->Add({End,NewN,FQuat::FindBetweenNormals(N,NewN).RotateVector(Heading),Next});
  }
  Heading=FQuat::FindBetweenNormals(N,NewN).RotateVector(Heading).GetSafeNormal();
  P=End;Cell=Next;Remain*=1-Fraction;
  if(Remain<.00001){Out={P,NewN,Heading,Cell};return true;}
 }
 return false;
}
// Small bounded Dijkstra neighbourhoods. They certify influence on actual
// allowed adjacency, rather than using Euclidean proximity through a shell.
static TMap<int32,float> Neighbourhood(const JFA::FSurfaceAtlas &A,TConstArrayView<uint32> O,int Start,float Limit) {
 TMap<int32,float> Dist;
 if(Start<0 || Start>=A.ActiveNodes || O[Start])return Dist;
 using Item=std::pair<float,int>;std::priority_queue<Item,std::vector<Item>,std::greater<Item>> Open;
 Dist.Add(Start,0);Open.emplace(0,Start);
 while(!Open.empty()){auto [D,I]=Open.top();Open.pop();if(D>Dist[I])continue;
  for(int K=0;K<8;++K){auto L=A.Links[I*8+K];if(L.Target<0 || O[L.Target])continue;
   float Next=D+L.Cost;if(Next>Limit)continue;
   const float *Old=Dist.Find(L.Target);if(!Old || Next<*Old-.0001f){Dist.Add(L.Target,Next);Open.emplace(Next,L.Target);}
  }
 }
 return Dist;
}
void FSpaceCompetition::Initialize(const JFA::FSurfaceAtlas &A,TConstArrayView<uint32> O,TConstArrayView<FLivingVineGuide> Guides,int Root,float Range,int Seed) {
 Support=&A;Mask=O;Attractors.Reset();Occupied.Reset();OccupiedCells.Reset();SpatialBuckets.Reset();PreparedGuides.Reset();PreparedGuides.Append(Guides.GetData(),Guides.Num());FRandomStream Random(Seed);
 auto Reach=Neighbourhood(A,O,Root,Range);
 for(int I=0;I<A.MeshTriangles.Num();++I){if(!Reach.Contains(I))continue;
  auto T=A.MeshTriangles[I];float U=FMath::Sqrt(Random.FRand()),V=Random.FRand();
  FVector P=A.MeshPositions[T.X]*(1-U)+A.MeshPositions[T.Y]*(U*(1-V))+A.MeshPositions[T.Z]*(U*V);
  float Density=LivingVinesArt::GuideDensity(P,Guides);
  if(Random.FRand()>FMath::Min(1.f,Density*.6f) || !LivingVinesArt::SegmentAllowed(P,P,5,Guides))continue;
  SpatialBuckets.FindOrAdd(FIntVector(FMath::FloorToInt(P.X/50),FMath::FloorToInt(P.Y/50),FMath::FloorToInt(P.Z/50))).Add(Attractors.Num());Attractors.Add({P,I,false});
 }
}
FVector FSpaceCompetition::Attraction(const JFA::FSurfaceAtlas &A,TConstArrayView<uint32> O,int Cell,FVector P,FVector Heading,float Radius) const {
 FVector Sum=FVector::ZeroVector;double Weight=0;
 FIntVector Lo(FMath::FloorToInt((P.X-Radius)/50),FMath::FloorToInt((P.Y-Radius)/50),FMath::FloorToInt((P.Z-Radius)/50));
 FIntVector Hi(FMath::FloorToInt((P.X+Radius)/50),FMath::FloorToInt((P.Y+Radius)/50),FMath::FloorToInt((P.Z+Radius)/50));
 for(int Z=Lo.Z;Z<=Hi.Z;++Z)for(int Y=Lo.Y;Y<=Hi.Y;++Y)for(int XCell=Lo.X;XCell<=Hi.X;++XCell){
 const auto *Bucket=SpatialBuckets.Find(FIntVector(XCell,Y,Z));if(!Bucket)continue;
 for(int Index:*Bucket){const auto &X=Attractors[Index];if(X.Served)continue;
  FVector Delta=X.Position-P;double D=Delta.Size();if(D<10 || D>Radius)continue;
  FVector Direction=FVector::VectorPlaneProject(Delta,A.Frames[Cell].Normal).GetSafeNormal();
  double Alignment=FVector::DotProduct(Direction,Heading);if(Alignment<-.15)continue;
  // Certify a short surface geodesic to the candidate before it can steer.
  // Windows, graph breaks and nearby shells cannot pass this triangle walk.
  FSurfaceSample End;if(!AdvanceAttached(A,O,PreparedGuides,P,Cell,Direction,D,0,End)||
    End.Cell!=X.Cell || FVector::DistSquared(End.Position,X.Position)>20*20)continue;
  double W=(1-D/Radius)*(.4+.6*FMath::Max(0.,Alignment));Sum+=Direction*W;Weight+=W;
 }}
 return Weight>0?(Sum/Weight).GetSafeNormal():FVector::ZeroVector;
}
void FSpaceCompetition::Occupy(FVector P,int Cell){
 Occupied.Add(P);OccupiedCells.Add(Cell);
 for(auto &X:Attractors){FVector Delta=X.Position-P;double D=Delta.Size();if(X.Served||D>=18)continue;
  FSurfaceSample End;if((D<.001&&Cell==X.Cell)||(AdvanceAttached(*Support,Mask,PreparedGuides,P,Cell,Delta.GetSafeNormal(),D,0,End)&&End.Cell==X.Cell))X.Served=true;
 }
}
bool FSpaceCompetition::Crowded(FVector P,int Cell,int IgnoreTail,float Radius) const {
 for(int I=0;I<FMath::Max(0,Occupied.Num()-IgnoreTail);++I){FVector Delta=Occupied[I]-P;double D=Delta.Size();if(D>=Radius)continue;
  if(D<.001&&Cell==OccupiedCells[I])return true;
  FSurfaceSample End;if(AdvanceAttached(*Support,Mask,PreparedGuides,P,Cell,Delta.GetSafeNormal(),D,0,End)&&End.Cell==OccupiedCells[I])return true;
 }return false;
}
FVector TransportSide(FVector OldT,FVector T,FVector Side,FVector N){
 T=T.GetSafeNormal();OldT=OldT.GetSafeNormal();
 if(T.IsNearlyZero())return Side;
 FVector M=FQuat::FindBetweenNormals(OldT,T).RotateVector(Side);
 M=FVector::VectorPlaneProject(M,T).GetSafeNormal();
 if(M.IsNearlyZero())M=FVector::CrossProduct(T,N).GetSafeNormal();
 FVector Target=FVector::CrossProduct(T,N).GetSafeNormal();
 if(!Target.IsNearlyZero()){if(FVector::DotProduct(Target,M)<0)Target=-Target;M=(M*.92+Target*.08).GetSafeNormal();}
 return M;
}
TArray<FSurfaceSample> WalkNaturalSurface(const JFA::FSurfaceAtlas &A,TConstArrayView<uint32> O,TConstArrayView<FLivingVineGuide> Guides,
 const ULivingVineArtPreset *Art,FSpaceCompetition &Space,FVector Start,int Cell,FVector Heading,float Length,float Radius,int Seed,int Depth){
 TArray<FSurfaceSample> Out;JFA::FSurfaceHit H;if(!A.ClosestPoint(Start,H,Cell)||O[H.Cell])return Out;
 FVector P=H.Position,N=A.Frames[H.Cell].Normal;Cell=H.Cell;Heading=FVector::VectorPlaneProject(Heading,N).GetSafeNormal();
 Out.Add({P,N,Heading,Cell});FRandomStream Random(Seed);float Bend=0,Target=0;double Travel=0;int NextTurn=0;
 FRandomStream HabitRandom(Seed^0x143EC);const float Uplift=Art->LateralUplift*HabitRandom.FRandRange(.65f,1.3f);
 // Preserve the per-root budget for bearing shoots instead of spending most
 // samples on long, smooth structural axes.
 const double Step=Art->InternodeLength*(Art->NaturalCanopy?(Depth==0?2.:Depth==1?1.67:Depth==2?1.33:1.):1.);
 for(int I=0;I<(Depth==0?300:Depth==1?80:48) && Travel<Length;++I){
  if(Art->NaturalCanopy){
   // A turn persists over a physical stretch of stem instead of drawing a
   // different modulus every sample. Preserve the legacy random sequence.
   if(I>=NextTurn){Target=Random.FRandRange(-1.f,1.f);NextTurn=I+Random.RandRange(8,16);}
  }else if(I%Random.RandRange(7,12)==0)Target=Random.FRandRange(-1.f,1.f);
  Bend=FMath::Lerp(Bend,Target,.18f);
  FVector Side=FVector::CrossProduct(Heading,N).GetSafeNormal();
  FVector Pull=Space.Attraction(A,O,Cell,P,Heading,Depth?75:95);
  FVector Aim=(Heading+Pull*(Depth?.28:.13)+Side*(Bend*Art->Meander*.32)).GetSafeNormal();
  if(Art->NaturalCanopy){
    const FVector Preferred=FVector::VectorPlaneProject(Art->PreferredDirection,N).GetSafeNormal();
    Aim=(Heading+Pull*(Depth?.16:.05)+Side*(Bend*Art->Meander*(Depth?.28:.25))+
         Preferred*Art->DirectionWeight*(Depth?-.65:.7)).GetSafeNormal();
    if(Depth>0&&Uplift>0){
      // Give a lateral room to leave its mother axis before it climbs.
      const float Turn=FMath::SmoothStep(12.f,Depth==1?80.f:35.f,float(Travel));
      Aim=(Aim+Preferred*(Uplift*Turn*(Depth==1?.20f:.12f))).GetSafeNormal();
    }
  }
  // Initial branch tangent diverges smoothly before seeking empty space.
  if(I<4)Aim=(Heading*.8+Aim*.2).GetSafeNormal();
  Aim=LivingVinesArt::GuideDirection(P,N,Aim,Art,Guides);
  FSurfaceSample Next;bool Moved=false;
  // Long axes claim a corridor. Small bearing shoots can grow between these
  // axes; using the old 13cm exclusion for both left a line with empty wedges.
  const float SpaceRadius=Art->NaturalCanopy?(Depth==0?7.f:Depth==1?4.f:2.f):(Depth?13.f:8.f);
  const int Attempts=Art->NaturalCanopy?5:1;
  const double Turns[]={0,.32,-.32,.65,-.65};
  for(int Attempt=0;Attempt<Attempts;++Attempt){
   const FVector Candidate=(Aim+Side*Turns[Attempt]).GetSafeNormal();
   if(!AdvanceAttached(A,O,Guides,P,Cell,Candidate,FMath::Min(Step,Length-Travel),Radius,Next))continue;
   if(I>5 && Space.Crowded(Next.Position,Next.Cell,4,SpaceRadius))continue;
   Moved=true;break;
  }
  if(!Moved)break;
  double D=FVector::Distance(Next.Position,P);
  // Newly diverging branch shares its parent's immediate junction; thereafter
  // stop before revisiting existing space instead of layering parallel lines.
  Heading=(FQuat::FindBetweenNormals(N,Next.Normal).RotateVector(Heading)*.55+Next.Direction*.45).GetSafeNormal();
  P=Next.Position;N=Next.Normal;Cell=Next.Cell;Travel+=D;Out.Add({P,N,Heading,Cell});Space.Occupy(P,Cell);
 }
 return Out;
}
}
