#include "LivingVinesAudit.h"
#include "LivingVineField.h"
#include "LivingVineSupportData.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
void ALivingVinesAudit::CinematicStudyTick() {
 const FString Out=FPaths::ProjectSavedDir()/TEXT("CinematicStudy");
 auto View=[&](const TCHAR* Tag){for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(Tag)){GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);return true;}return false;};
 auto Shot=[&](const FString &Name){FScreenshotRequest::RequestScreenshot(Out/(Name+TEXT(".png")),false,false);};
 if(Frame==10){
  IFileManager::Get().MakeDirectory(*Out,true);
  IFileManager::Get().MakeDirectory(*(Out/TEXT("frames")),true);
  for(TActorIterator<ALivingVineField> It(GetWorld());It;++It)StudyFields.Add(*It);
  Check(StudyFields.Num()==8,TEXT("eight saved fixed comparison fields"));
  if(StudyFields.Num()!=8){FPlatformMisc::RequestExitWithStatus(false,1);return;}
  bool Valid=true;for(auto F:StudyFields)Valid&=F->SupportData&&F->SurfaceAtlas.GenericMesh&&F->ArtPreset&&F->ArtPreset->LeafDensity==0&&F->ArtSeed==317;
  Check(Valid,TEXT("baked static supports and fixed bare presets"));
  Check(View(TEXT("Gallery1")),TEXT("fixed comparison camera loaded"));
 }
 if(Frame>300&&Frame<=1600){
  const double GPU=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
  FrameTimings+=FString::Printf(TEXT("%d,%.6f\n"),Frame,GPU);
  FRHIMemoryStats Memory;FTextureMemoryStats Textures;RHIGetMemoryStats(Memory);RHIGetTextureMemoryStats(Textures);
  StudyPerformance+=FString::Printf(TEXT("%d,%.6f,%.6f,%llu,%llu,%llu\n"),Frame,GPU,FPlatformTime::ToMilliseconds(GGameThreadTime),Memory.UsedLocal,Memory.BudgetLocal,Textures.StreamingMemorySize+Textures.NonStreamingMemorySize);
 }
 if(Frame>=40 && Frame<=900 && Frame%12==0)Shot(FString::Printf(TEXT("frames/growth-%04d"),(Frame-40)/12));
 if(Frame==910){
  bool Live=true,Topology=true,Contact=true;for(auto F:StudyFields){
    Live&=RootLife(F)>.9f&&F->GetActiveRootCount()==1;
    auto S=F->Vines->GetProcMeshSection(0);StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d\n"),*F->GetActorLabel(),F->Nodes.Num(),F->LeafTransforms.Num(),S?S->ProcIndexBuffer.Num()/3:0,F->GetActiveRootCount(),int(F->ArtPreset->SkeletonMode));
    for(int I=0;I<F->Nodes.Num();++I){int Parent=int(F->Nodes[I].Z);Topology&=Parent<I;int Depth=0;for(int J=I;J>=0&&Depth<=512;J=int(F->Nodes[J].Z))++Depth;Topology&=Depth<512;}
    Contact&=F->LeafTransforms.IsEmpty()&&F->GeneratedLeaves==0;
  }
  Check(Live,TEXT("all attached prototype roots established on real GPU"));
  Check(Topology,TEXT("prototype ancestor chains stay inside GPU512 bound"));
  Check(Contact,TEXT("bare comparison cannot hide shape with leaf coverage"));
  Shot(TEXT("continuous-gallery"));
 }
 if(Frame==922)View(TEXT("Gallery0"));if(Frame==934)Shot(TEXT("legacy-gallery"));
 const TCHAR *ViewTags[]={TEXT("CornerFront1"),TEXT("CornerSide1"),TEXT("WindowFront1"),TEXT("WindowSide1"),TEXT("CylinderFront1"),TEXT("CylinderSide1"),TEXT("ArchFront1"),TEXT("ArchSide1")};
 for(int I=0;I<8;++I){if(Frame==946+I*24)Check(View(ViewTags[I]),TEXT("fixed individual front/side camera"));if(Frame==958+I*24)Shot(ViewTags[I]);}
 if(Frame==1150){View(TEXT("Gallery1"));for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==ELivingVineSkeletonMode::ContinuousSurfaceStudy){F->SetRecoveryMode(true);F->ClearAtWorldPosition(F->GetActorTransform().TransformPosition(F->InitialPlantLocations[0]),70);}}
 if(Frame==1360){bool Clean=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==ELivingVineSkeletonMode::ContinuousSurfaceStudy)Clean&=RootLife(F)<.01f&&F->GetActiveRootCount()==0;Check(Clean,TEXT("prototype keep-cleared retires root and frees capacity"));Shot(TEXT("cleared"));}
 if(Frame==1390){bool Replant=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==ELivingVineSkeletonMode::ContinuousSurfaceStudy)Replant&=F->PlantAtWorldPosition(F->GetActorTransform().TransformPosition(F->InitialPlantLocations[0]));Check(Replant,TEXT("prototype can replant at cap1 after clear"));}
 if(Frame==1600){bool Mature=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==ELivingVineSkeletonMode::ContinuousSurfaceStudy)Mature&=RootLife(F)>.9f;Check(Mature,TEXT("prototype replanted GPU root establishes"));Shot(TEXT("replant"));
  FFileHelper::SaveStringToFile(FrameTimings,*(Out/TEXT("frame-gpu.csv")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("geometry.csv")));FFileHelper::SaveStringToFile(Report,*(Out/TEXT("audit.txt")));FFileHelper::SaveStringToFile(StudyPerformance,*(Out/TEXT("performance.csv")));
 }
 if(Frame==1620){UE_LOG(LogTemp,Display,TEXT("CINEMATIC_STUDY_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
}
