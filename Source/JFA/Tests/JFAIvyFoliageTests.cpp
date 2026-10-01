#include <limits>
#include "VineIvyFoliage.h"
#include "LivingVineArt.h"
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIvyAttachment,"JFA.Cinematic.IvyAttachmentIdentity",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FIvyAttachment::RunTest(const FString &) {
 using namespace LivingVinesFoliage;const FVector P(23,-7,83),N(0,-1,0),T(0,0,1),S(1,0,0);
 bool Attached=true,Outward=true,Alternate=true,Repeat=true;double Variation=0;
 for(int I=0;I<100;++I){auto L=AttachedLeaf(P,T,S,N,I,1,.3f,I+317,1,.65f),R=AttachedLeaf(P,T,S,N,I,1,.3f,I+317,1,.65f),V=AttachedLeaf(P,T,S,N,I,1,.3f,I+318,1,.65f);
 Attached&=L.GetLocation()==P&&!L.ContainsNaN()&&L.GetScale3D().GetMin()>.5;
 auto Forward=L.GetRotation().RotateVector(FVector::ForwardVector);Outward&=FVector::DotProduct(Forward,N)>.2;Alternate&=FVector::DotProduct(Forward,S)*(I%2?1:-1)>0;
 Repeat&=L.Equals(R,0);Variation+=FVector::Distance(Forward,V.GetRotation().RotateVector(FVector::ForwardVector));
 }
 TestTrue(TEXT("physical petiole pivots remain on their mother stem"),Attached);
 TestTrue(TEXT("leaf pitch consistently exits the support surface"),Outward);
 TestTrue(TEXT("phyllotaxis alternates on either side of leader"),Alternate);
 TestTrue(TEXT("identity produces exact repeat"),Repeat);TestTrue(TEXT("independent seeds vary leaf presentation"),Variation>5);
 auto Base=AttachedLeaf(P,T,S,N,0,1,.4f,317,1,.65f),Tip=AttachedLeaf(P,T,S,N,0,1,.95f,317,1,.65f);
 TestTrue(TEXT("apical leaves are smaller than developed leaves"),Tip.GetScale3D().X<Base.GetScale3D().X*.6);
 float Low=1,High=0;bool Finite=true;for(int I=0;I<=560;++I){float X=ClusterEnvelope(I,560,317,.9f);Low=FMath::Min(Low,X);High=FMath::Max(High,X);Finite&=FMath::IsFinite(X)&&X>0&&X<=1;}
 TestTrue(TEXT("cluster envelope preserves readable negative space"),Finite&&High-Low>.5);
 auto A=NewObject<ULivingVineArtPreset>();FString E;A->NaturalFoliage=true;
 TestFalse(TEXT("legacy preset rejects incompatible foliage mode"),A->Validate(E));A->SkeletonMode=ELivingVineSkeletonMode::NaturalSurface;TestTrue(TEXT("natural preset accepts foliage"),A->Validate(E));
 A->OutwardPitch=std::numeric_limits<float>::quiet_NaN();TestFalse(TEXT("non-finite leaf angle rejected"),A->Validate(E));return true;
}
