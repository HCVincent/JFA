#if WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "LivingVinesSupportBaker.h"
#include "JFASurface.h"
#include "Engine/StaticMesh.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FImportedSupportNormals,"JFA.Support.ImportedVisibleSide",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FImportedSupportNormals::RunTest(const FString&){
 auto Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 JFA::FSurfaceAtlas Atlas;FString Error;
 const bool Built=ULivingVinesSupportBaker::BuildStaticMeshAtlas(Cube,50,true,Atlas,Error);
 TestTrue(TEXT("actual imported engine cube builds a support atlas"),Built);if(!Built){AddError(Error);return false;}
 bool Outward=true,OffsetOutside=true;
 const auto Bounds=Cube->GetBounds();
 for(int I=0;I<Atlas.MeshTriangles.Num();++I){const auto& F=Atlas.Frames[I];
  Outward&=FVector::DotProduct(F.Position-Bounds.Origin,F.Normal)>49.9;
  const FVector Offset=F.Position+F.Normal*2-Bounds.Origin;
  OffsetOutside&=Offset.GetAbsMax()>51.9;
 }
 TestTrue(TEXT("every imported cube face normal points outward"),Outward);
 TestTrue(TEXT("positive stem offset lies outside the opaque support"),OffsetOutside);
 JFA::FSurfaceHit Hit;
 TestTrue(TEXT("correcting normal orientation preserves exact front-face picking"),Atlas.Raycast(FVector(-100,13,19),FVector(1,0,0),Hit)&&Hit.Position.Equals(FVector(-50,13,19),.001));
 return true;
}
#endif
