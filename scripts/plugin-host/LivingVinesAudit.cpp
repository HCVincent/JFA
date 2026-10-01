#include "TextureResource.h"
#include "LivingVinesAudit.h"
#include "LivingVineField.h"
#include "EngineUtils.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/GameViewportClient.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "RenderingThread.h"
#include "LivingVineSupportData.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "DynamicRHI.h"
ALivingVinesAudit::ALivingVinesAudit(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.TickGroup=TG_PostUpdateWork;}
void ALivingVinesAudit::Check(bool OK,const TCHAR* Message){++Checks;Passed&=OK;Report+=FString::Printf(TEXT("%s: %s\n"),Message,OK?TEXT("PASS"):TEXT("FAIL"));UE_LOG(LogTemp,Display,TEXT("LIVING_VINES_ASSERT %s %s"),Message,OK?TEXT("PASS"):TEXT("FAIL"));}
float ALivingVinesAudit::RootLife(ALivingVineField* Field){FlushRenderingCommands();TArray<FLinearColor> P;FReadSurfaceDataFlags Flags(RCM_MinMax);Flags.SetLinearToGamma(false);auto T=Field->GetPlantStateTexture();if(!T||!T->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(P,Flags)||P.Num()!=65536)return -1;return P[0].R;}
void ALivingVinesAudit::BlueprintCall(ALivingVineField* Field,const TCHAR* Name,FVector Point){auto Function=Field->FindFunction(FName(Name));Check(Function&&Function->Script.Num()>0,TEXT("compiled Blueprint graph present"));if(Function){struct FArgs{FVector WorldPosition;};FArgs Args{Point};Field->ProcessEvent(Function,&Args);}}
void ALivingVinesAudit::Tick(float Delta)
{
 Super::Tick(Delta);++Frame;
 if(FParse::Param(FCommandLine::Get(),TEXT("IvyFoliageAudit"))){IvyFoliageTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesCinematicStudy"))){CinematicStudyTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesTimelineAudit"))){TimelineTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesBakeAudit"))){BakeTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesQualityAudit"))){QualityTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesArtAudit"))){ArtDirectionTick();return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("LivingVinesSupportAudit"))){SupportTick();return;}
 auto Shot=[&](const TCHAR* Stage){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("LivingVines/%s.png"),Stage),false,false);};
 if(Frame==10){for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){if(It->ActorHasTag(TEXT("AreaA")))A=*It;if(It->ActorHasTag(TEXT("AreaB")))B=*It;}Check(A&&B,TEXT("two saved Blueprint fields loaded"));if(!A||!B){FPlatformMisc::RequestExitWithStatus(false,1);return;}A->ResetSimulation();B->ResetSimulation();
 Check(A->GetActiveRootCount()==0&&B->GetActiveRootCount()==0,TEXT("independent fields start empty"));Check(A->GetActorLocation()!=B->GetActorLocation()&&A->GetActorRotation()!=B->GetActorRotation(),TEXT("fields use different world transforms"));
 Check(A->SurfacePointToWorld(0,FVector2D(.43,.60),PointA)&&B->SurfacePointToWorld(1,FVector2D(.25,.52),PointB),TEXT("surface coordinates transform to world"));
 Check(!A->PlantAtWorldPosition(FVector(1.e7,1.e7,1.e7)),TEXT("out of bounds planting rejected"));Check(A->SetRootLimit(1)&&!A->SetRootLimit(33),TEXT("limit range enforced"));A->SetRecoveryMode(true);
 BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);BlueprintCall(B,TEXT("Example_PlantAtWorldPosition"),PointB);Check(A->GetActiveRootCount()==1&&B->GetActiveRootCount()==1,TEXT("Blueprint plants one root per independent area"));
 FVector Other;A->SurfacePointToWorld(0,FVector2D(.70,.60),Other);Check(!A->PlantAtWorldPosition(Other),TEXT("capacity prevents extra planting"));Check(A->GetPlantStateTexture()!=B->GetPlantStateTexture(),TEXT("state textures not shared"));}
 if(!A)return;
 if(Frame==1060){Check(RootLife(A)>.9f,TEXT("destroying other field preserves live GPU state"));A->ResetSimulation();Check(A->GetActiveRootCount()==0,TEXT("reset clears independent root state"));BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);}
 if(Frame==1220){Check(RootLife(A)>.9f,TEXT("reset then plant recreates GPU resources correctly"));IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("LivingVines")),true);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("LivingVines/audit.txt")));UE_LOG(LogTemp,Display,TEXT("LIVING_VINES_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
 if(!B)return;
 if(Frame==240){Check(RootLife(A)>.9f&&RootLife(B)>.9f,TEXT("both roots mature on real GPU"));Check(A->GeneratedLeaves==A->LeafTransforms.Num()&&A->GeneratedLeaves>0,TEXT("PCG leaf count matches intended field"));
 TArray<UInstancedStaticMeshComponent*> Parts;B->GetComponents(Parts);bool Placed=true;int Count=0;for(auto C:Parts)for(int I=0;I<C->GetInstanceCount();++I){FTransform T;C->GetInstanceTransform(I,T,true);bool Match=false;for(const auto& Expected:B->LeafTransforms)if(FVector::DistSquared(T.GetLocation(),B->GetActorTransform().TransformPosition(Expected.GetLocation()))<.01){Match=true;break;}Placed&=Match;++Count;}
 Check(Placed&&Count==B->GeneratedLeaves&&Count>0,TEXT("PCG leaves follow translated rotated scaled field"));B->SetPaused(true);PausedTime=B->GetSimulationTime();Shot(TEXT("grown"));}
 if(Frame==260)BlueprintCall(A,TEXT("Example_ClearAtWorldPosition"),PointA);
 if(Frame==440){Check(RootLife(A)<.01f&&A->GetActiveRootCount()==0,TEXT("keep-cleared retires GPU root and frees capacity"));Check(RootLife(B)>.9f&&B->GetActiveRootCount()==1&&B->GetSimulationTime()==PausedTime,TEXT("other paused field remains unchanged"));Shot(TEXT("cleared"));}
 if(Frame==460){BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);Check(A->GetActiveRootCount()==1,TEXT("replant succeeds at previous capacity"));}
 if(Frame==470){Check(RootLife(A)<.5f,TEXT("replant starts progressively"));Shot(TEXT("replant-young"));}
 if(Frame==650){Check(RootLife(A)>.9f,TEXT("replanted root matures"));A->SetPaused(true);Check(!A->ClearAtWorldPosition(PointA,90),TEXT("paused field ignores clear"));A->SetPaused(false);A->ClearAtWorldPosition(PointA,90);}
 if(Frame==830){Check(RootLife(A)<.01f,TEXT("second removal retires root"));A->SetRecoveryMode(false);}
 if(Frame==1020){Check(RootLife(A)>.9f,TEXT("auto mode recovers held root"));Check(A->SetGrowthSpeed(2)&&!A->SetGrowthSpeed(0),TEXT("growth speed bounds"));Shot(TEXT("recovered"));B->Destroy();B=nullptr;}
 if(Frame==1021)return;
}

void ALivingVinesAudit::SupportTick()
{
 if(Frame>20&&Frame<1020)FrameTimings+=FString::Printf(TEXT("%d,%.6f\n"),Frame,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
 auto Shot=[&](const TCHAR* Stage){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("LivingVinesSupport/%s.png"),Stage),false,false);};
 if(Frame==10){for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){if(It->ActorHasTag(TEXT("AreaA")))A=*It;if(It->ActorHasTag(TEXT("AreaB")))B=*It;}Check(A&&B,TEXT("two baked fields loaded"));if(!A||!B){FPlatformMisc::RequestExitWithStatus(false,1);return;}A->ResetSimulation();B->ResetSimulation();Check(A->SupportData&&B->SupportData&&A->SupportData!=B->SupportData,TEXT("independent cooked support data"));Check(A->SurfaceAtlas.GenericMesh&&B->SurfaceAtlas.GenericMesh&&A->SupportError.IsEmpty()&&B->SupportError.IsEmpty(),TEXT("valid generic topology initialized"));Check(A->GetActiveRootCount()==0&&B->GetActiveRootCount()==0,TEXT("baked fields start empty"));
 auto Root=[&](ALivingVineField* F){int Best=0;double Score=MAX_dbl;for(int I=0;I<F->SurfaceAtlas.MeshTriangles.Num();++I){auto P=F->SurfaceAtlas.Frames[I].Position;double S=P.Z+FMath::Abs(P.X)*.4+P.Y*.05;if(S<Score){Score=S;Best=I;}}return Best;};
 Check(A->SupportNodeToWorld(Root(A),PointA)&&B->SupportNodeToWorld(Root(B),PointB),TEXT("graph samples transform to world"));FVector Dummy;Check(!A->SurfacePointToWorld(0,FVector2D(.5,.5),Dummy)&&!A->SupportNodeToWorld(100000,Dummy),TEXT("invalid chart and sample queries rejected"));Check(!A->PlantAtWorldPosition(FVector(1.e7)),TEXT("off surface plant rejected"));Check(A->SetRootLimit(1)&&!A->SetRootLimit(33),TEXT("capacity range enforced"));A->SetRecoveryMode(true);BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);BlueprintCall(B,TEXT("Example_PlantAtWorldPosition"),PointB);Check(A->GetActiveRootCount()==1&&B->GetActiveRootCount()==1,TEXT("Blueprint plants on arbitrary proxies"));Check(!A->PlantAtWorldPosition(PointA),TEXT("occupied root rejected"));Check(A->GetPlantStateTexture()!=B->GetPlantStateTexture(),TEXT("GPU textures remain independent"));}
 if(!A)return;
 if(Frame==1060){Check(RootLife(A)>.9,TEXT("destroyed generic peer leaves GPU state live"));A->ResetSimulation();Check(A->GetActiveRootCount()==0,TEXT("generic reset clears roots"));BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);}
 if(Frame==1220){Check(RootLife(A)>.9,TEXT("generic reset then plant works"));IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("LivingVinesSupport")),true);FFileHelper::SaveStringToFile(Report,*(FPaths::ProjectSavedDir()/TEXT("LivingVinesSupport/audit.txt")));UE_LOG(LogTemp,Display,TEXT("LIVING_SUPPORT_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
 if(!B)return;
 if(Frame==240){Check(RootLife(A)>.9&&RootLife(B)>.9,TEXT("generic mesh roots mature on GPU"));Check(A->GeneratedLeaves==A->LeafTransforms.Num()&&A->GeneratedLeaves>0&&B->GeneratedLeaves==B->LeafTransforms.Num()&&B->GeneratedLeaves>0,TEXT("generic PCG leaf counts match"));bool Ancestry=true,Contact=true;int Roots=0,MaxDepth=0;for(int I=0;I<A->Nodes.Num();++I){int P=int(A->Nodes[I].Z);Roots+=P<0;Ancestry&=P<I;int Depth=0;for(int J=I;J>=0&&Depth<=512;J=int(A->Nodes[J].Z))++Depth;MaxDepth=FMath::Max(MaxDepth,Depth);}for(auto T:A->LeafTransforms){JFA::FSurfaceHit H;Contact&=A->SurfaceAtlas.ClosestPoint(T.GetLocation(),H)&&H.Distance<2;}Check(Ancestry&&Roots==1&&MaxDepth<512,TEXT("single attached root and bounded GPU ancestry"));Check(Contact,TEXT("generic leaf pivots remain close to source surface"));bool WorldPlacement=true;int Count=0;TArray<UInstancedStaticMeshComponent*> Parts;B->GetComponents(Parts);for(auto C:Parts)for(int I=0;I<C->GetInstanceCount();++I){FTransform T;C->GetInstanceTransform(I,T,true);bool Match=false;for(auto E:B->LeafTransforms)if(FVector::DistSquared(T.GetLocation(),B->GetActorTransform().TransformPosition(E.GetLocation()))<.01){Match=true;break;}WorldPlacement&=Match;++Count;}Check(WorldPlacement&&Count==B->GeneratedLeaves,TEXT("baked leaves follow rotated scaled actor"));B->SetPaused(true);PausedTime=B->GetSimulationTime();Shot(TEXT("grown"));}
 if(Frame==260)BlueprintCall(A,TEXT("Example_ClearAtWorldPosition"),PointA);
 if(Frame==440){Check(RootLife(A)<.01&&A->GetActiveRootCount()==0,TEXT("generic keep-cleared frees capacity"));Check(RootLife(B)>.9&&B->GetSimulationTime()==PausedTime,TEXT("other baked field is unaffected"));Shot(TEXT("cleared"));}
 if(Frame==460){BlueprintCall(A,TEXT("Example_PlantAtWorldPosition"),PointA);Check(A->GetActiveRootCount()==1,TEXT("generic replant succeeds at capacity"));}
 if(Frame==470){Check(RootLife(A)<.5,TEXT("generic replant grows progressively"));Shot(TEXT("replant-young"));}
 if(Frame==650){Check(RootLife(A)>.9,TEXT("generic replanted root matures"));A->SetPaused(true);Check(!A->ClearAtWorldPosition(PointA,90),TEXT("paused generic clear rejected"));A->SetPaused(false);A->ClearAtWorldPosition(PointA,90);}
 if(Frame==830){Check(RootLife(A)<.01,TEXT("second generic clear retires root"));A->SetRecoveryMode(false);}
 if(Frame==1020){IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("LivingVinesSupport")),true);FFileHelper::SaveStringToFile(A->GetGpuTimingSamples(),*(FPaths::ProjectSavedDir()/TEXT("LivingVinesSupport/core-gpu.csv")));FFileHelper::SaveStringToFile(FrameTimings,*(FPaths::ProjectSavedDir()/TEXT("LivingVinesSupport/frame-gpu.csv")));Check(RootLife(A)>.9,TEXT("generic auto mode recovers held root"));Check(A->SetGrowthSpeed(2)&&!A->SetGrowthSpeed(0),TEXT("generic growth speed range"));Shot(TEXT("recovered"));B->Destroy();B=nullptr;}
}
