#include "JFASurface.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAdaptiveSupportSampling,"JFA.Support.AdaptiveMixedScale",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FAdaptiveSupportSampling::RunTest(const FString&)
{
 using namespace JFA;
 // A large wall, a narrow connected strip, and a disconnected detail island.
 TArray<FVector> P={{0,0,0},{600,0,0},{600,600,0},{0,600,0},{610,0,0},{610,600,0}};
 TArray<FIntVector> T={{0,1,2},{0,2,3},{1,4,5},{1,5,2}};
 const int Offset=P.Num();
 for(int Y=0;Y<=20;++Y)for(int X=0;X<=20;++X)P.Add(FVector(800+X,Y,0));
 for(int Y=0;Y<20;++Y)for(int X=0;X<20;++X){const int I=Offset+Y*21+X;T.Append({FIntVector(I,I+1,I+22),FIntVector(I,I+22,I+21)});}
 FSurfaceAtlas A;FString Error;
 TestFalse(TEXT("old global subdivision exceeds budget on mixed source detail"),BuildTriangleSurface(P,T,30,true,A,Error));
 const bool Built=BuildTriangleSurface(P,T,30,true,A,Error,true);
 TestTrue(TEXT("conforming local subdivision fits the same unchanged budget"),Built);
 if(!Built){AddError(Error);return false;}
 bool EdgeLength=true,Normals=true,NoCracks=true;double Area=0;
 TMap<uint64,int> Counts;
 for(auto F:A.MeshTriangles){const int V[3]={F.X,F.Y,F.Z};
  const FVector Cross=FVector::CrossProduct(A.MeshPositions[F.Y]-A.MeshPositions[F.X],A.MeshPositions[F.Z]-A.MeshPositions[F.X]);
  Area+=Cross.Size()*.5;Normals&=Cross.Z>0;
  for(int K=0;K<3;++K){const int X=V[K],Y=V[(K+1)%3];EdgeLength&=FVector::Distance(A.MeshPositions[X],A.MeshPositions[Y])<=30.00001;
   const uint64 Key=(uint64(uint32(FMath::Min(X,Y)))<<32)|uint32(FMath::Max(X,Y));++Counts.FindOrAdd(Key);}
 }
 for(auto Pair:Counts)if(Pair.Value!=2){
  const FVector X=A.MeshPositions[int(Pair.Key>>32)],Y=A.MeshPositions[int(uint32(Pair.Key))];
  const bool Main=X.X<=610&&Y.X<=610;
  const double MinX=Main?0:800,MaxX=Main?610:820,MaxY=Main?600:20;
  NoCracks&=Pair.Value==1&&((X.X==MinX&&Y.X==MinX)||(X.X==MaxX&&Y.X==MaxX)||(X.Y==0&&Y.Y==0)||(X.Y==MaxY&&Y.Y==MaxY));
 }
 TestTrue(TEXT("every output edge meets requested spacing"),EdgeLength);
 TestTrue(TEXT("adaptive splits preserve winding and exact source area"),Normals&&FMath::Abs(Area-366400)<.001);
 TestTrue(TEXT("all interior edges have two incident faces; no T-junction cracks"),NoCracks);
 TArray<uint32> Obstacles;Obstacles.Init(0,A.Frames.Num());const auto Distances=SurfaceEditDistances(A,0,Obstacles);
 bool Connectivity=true;
 for(int I=0;I<A.ActiveNodes;++I)Connectivity&=(A.Frames[I].Position.X>700)==(Distances[I]==MAX_flt);
 TestTrue(TEXT("mixed triangles stay connected while detail island stays isolated"),Connectivity);
 FSurfaceAtlas Repeat;TestTrue(TEXT("adaptive ordering is deterministic"),BuildTriangleSurface(P,T,30,true,Repeat,Error,true)&&A.MeshPositions==Repeat.MeshPositions&&A.MeshTriangles==Repeat.MeshTriangles);
 FSurfaceHit Hit;TestTrue(TEXT("picking is exact on the narrow connected strip"),A.Raycast(FVector(605,317,100),FVector(0,0,-1),Hit)&&Hit.Position.Equals(FVector(605,317,0),.001));
 TestFalse(TEXT("adaptive over-budget input still fails rather than truncates"),BuildTriangleSurface(P,T,1,true,Repeat,Error,true));
 TestEqual(TEXT("failed output does not retain a partial graph"),Repeat.ActiveNodes,0);
 AddInfo(FString::Printf(TEXT("Mixed scale sampling: %d source faces, %d refined faces, %d graph nodes."),T.Num(),A.MeshTriangles.Num(),A.ActiveNodes));
 return true;
}
