#include "VineIvyFoliage.h"
#include "Math/RotationMatrix.h"
#include "Math/RandomStream.h"
float LivingVinesFoliage::ClusterEnvelope(float Arc,float Length,int32 Seed,float Strength){
 FRandomStream R(Seed);float Peak=0;
 for(int I=0;I<5;++I){float Center=R.FRandRange(0,Length),Width=R.FRandRange(18,44);
  float D=(Arc-Center)/Width;Peak=FMath::Max(Peak,FMath::Exp(-D*D));}
 return FMath::Lerp(1.f,.22f+.78f*Peak,Strength);
}
FTransform LivingVinesFoliage::AttachedLeaf(FVector P,FVector T,FVector Side,FVector N,
 int32 Order,int32 Depth,float Progress,int32 Seed,float Scale,float Pitch,bool Canopy){
 FRandomStream R(Seed);N.Normalize();T=FVector::VectorPlaneProject(T,N).GetSafeNormal();
 Side=FVector::VectorPlaneProject(Side,N).GetSafeNormal();
 const double Sign=Order%2?1:-1;
 FVector Out=(Side*(Sign*R.FRandRange(.7f,1.f))+T*R.FRandRange(.15f,.5f)+N*(Pitch+R.FRandRange(.05f,.22f))).GetSafeNormal();
 FQuat Frame=FRotationMatrix::MakeFromXZ(Out,N).ToQuat();
 Frame=Frame*FQuat(FVector::ForwardVector,R.FRandRange(-.30f,.30f));
 float Tip=FMath::Lerp(1.f,.36f,FMath::SmoothStep(.68f,1.f,Progress));
 float Size=Scale*(Depth==0?.82f:Depth==1?1.04f:.78f)*R.FRandRange(.82f,1.15f)*Tip;
 if(Canopy){
  // Mature bearing shoots retain mature leaves; only the terminal bud tapers.
  Tip=FMath::Lerp(1.f,.68f,FMath::SmoothStep(.88f,1.f,Progress));
  Size=Scale*(Depth==0?.85f:1.f)*R.FRandRange(.86f,1.12f)*Tip;
 }
 return FTransform(Frame,P,FVector(Size,Size*R.FRandRange(.9f,1.08f),Size));
}
