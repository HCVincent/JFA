#include "VineIvyFoliage.h"
#include "Math/RotationMatrix.h"
#include "Math/RandomStream.h"
LivingVinesFoliage::FLeafPlacement LivingVinesFoliage::OrganizedLeaf(
 FVector P,FVector T,FVector Side,FVector N,int32 Order,int32 Depth,float Progress,
 int32 BranchSeed,int32 LeafSeed,float Scale,float Pitch) {
 FRandomStream Branch(BranchSeed),Leaf(LeafSeed);
 const float ClusterSize=Branch.FRandRange(.84f,1.15f);
 const float ClusterTint=Branch.FRandRange(.22f,.62f);
 const float ClusterRoll=Branch.FRandRange(-.26f,.26f);
 const float ClusterPitch=Branch.FRandRange(-.08f,.12f);
 const int32 Family=Branch.RandRange(0,4);
 const float Tip=FMath::SmoothStep(.72f,.99f,Progress);
 N.Normalize();T.Normalize();
 // Retain the true lifted shoot tangent. A wall-plane projection flattens the canopy.
 Side=FVector::VectorPlaneProject(Side,T).GetSafeNormal();
 if(Side.IsNearlyZero())Side=FVector::CrossProduct(T,N).GetSafeNormal();
 const float Sign=Order%2?1.f:-1.f;
 const FVector Out=(Side*Sign*Leaf.FRandRange(.73f,.97f)+
   T*(FMath::Lerp(.18f,.58f,Tip)+Leaf.FRandRange(-.12f,.18f))+N*(Pitch+ClusterPitch+Leaf.FRandRange(-.07f,.07f))).GetSafeNormal();
 const FVector BladeNormal=(N+FVector::UpVector*.18f).GetSafeNormal();
 FQuat Frame=FRotationMatrix::MakeFromXZ(Out,BladeNormal).ToQuat();
 Frame=Frame*FQuat(FVector::ForwardVector,ClusterRoll+Leaf.FRandRange(-.32f,.32f));
 FLeafPlacement Result;
 // Smooth along-axis size gradient, with a shared shoot scale and small independent jitter.
 const float Size=Scale*ClusterSize*(Depth==0?.82f:1.f)*
   FMath::Lerp(1.f,.58f,Tip)*Leaf.FRandRange(.94f,1.06f);
 Result.Transform=FTransform(Frame,P,FVector(Size,Size*Leaf.FRandRange(.94f,1.04f),Size));
 Result.Tint=FMath::Clamp(ClusterTint+Tip*.29f+Leaf.FRandRange(-.045f,.045f),0.f,1.f);
 Result.Terminal=Progress>.87f;
 Result.MatureVariant=Leaf.FRand()<.72f?Family:Leaf.RandRange(0,4);
 return Result;
}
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
