#include "LivingVinesAudit.h"
#include "LivingVineField.h"
#include "LivingVineSupportData.h"
#include "EngineUtils.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Math/RotationMatrix.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
void ALivingVinesAudit::CinematicStudyTick() {
 const bool Natural=FParse::Param(FCommandLine::Get(),TEXT("NaturalSkeletonAudit"));
 const auto Mode=Natural?ELivingVineSkeletonMode::NaturalSurface:ELivingVineSkeletonMode::ContinuousSurfaceStudy;
 const int PostDelay=Natural?225:0;
 const FString Out=FPaths::ProjectSavedDir()/(Natural?TEXT("NaturalSkeleton"):TEXT("CinematicStudy"));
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
 if(Frame>300&&Frame<=1600+PostDelay){
  const double GPU=FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
  FrameTimings+=FString::Printf(TEXT("%d,%.6f\n"),Frame,GPU);
  FRHIMemoryStats Memory;FTextureMemoryStats Textures;RHIGetMemoryStats(Memory);RHIGetTextureMemoryStats(Textures);
  StudyPerformance+=FString::Printf(TEXT("%d,%.6f,%.6f,%llu,%llu,%llu\n"),Frame,GPU,FPlatformTime::ToMilliseconds(GGameThreadTime),Memory.UsedLocal,Memory.BudgetLocal,Textures.StreamingMemorySize+Textures.NonStreamingMemorySize);
 }
 if(Frame>=40 && Frame<=900 && Frame%12==0)Shot(FString::Printf(TEXT("frames/growth-%04d"),(Frame-40)/12));
 if(Frame==910){
  bool Live=true,Topology=true,Contact=true;for(auto F:StudyFields){
    Live&=RootLife(F)>.9f&&F->GetActiveRootCount()==1;
    auto S=F->Vines->GetProcMeshSection(0);StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d\n"),*F->GetActorNameOrLabel(),F->Nodes.Num(),F->LeafTransforms.Num(),S?S->ProcIndexBuffer.Num()/3:0,F->GetActiveRootCount(),int(F->ArtPreset->SkeletonMode));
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
 if(Natural&&Frame==1120){
  for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==Mode&&F->SupportData&&F->SupportData->GetName()==TEXT("SD_Corner")){A=F;break;}
  Check(A!=nullptr,TEXT("natural root selected for append identity test"));
  if(A){auto OldNodes=A->Nodes;auto OldKeys=A->DevelopmentKeys;TArray<FVector3f> Vertices;for(const auto &V:A->Vines->GetProcMeshSection(0)->ProcVertexBuffer)Vertices.Add(FVector3f(V.Position));
   PointA=A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);PointB=PointA+FVector(105,0,6);
   Check(A->SetRootLimit(2)&&A->PlantAtWorldPosition(PointB),TEXT("natural second root appends"));
   bool Exact=A->Nodes.Num()>OldNodes.Num();for(int I=0;I<OldNodes.Num();++I)Exact&=A->Nodes[I]==OldNodes[I]&&A->DevelopmentKeys[I]==OldKeys[I];
   const auto &VB=A->Vines->GetProcMeshSection(0)->ProcVertexBuffer;for(int I=0;I<Vertices.Num();++I)Exact&=FVector3f(VB[I].Position)==Vertices[I];
   Check(Exact,TEXT("appending root keeps original node identities and stem vertices exact"));
  }
 }
 if(Natural&&Frame==1140&&A)A->ClearAtWorldPosition(PointB,8);
 if(Natural&&A&&(Frame==1150||Frame==1180||Frame==1210)){
  int Node=0;if(Frame==1180)for(int I=1;I<A->Nodes.Num();++I)if(int(A->DevelopmentKeys[I].Y)%512==0 && A->Nodes[I].Z>=0){Node=int(A->Nodes[I].Z);break;}
  auto S=A->Vines->GetProcMeshSection(0);FVector P=FVector::ZeroVector;for(int K=0;K<12;++K)P+=FVector(S->ProcVertexBuffer[Node*13+K].Position);P/=12;
  const int Cell=int(A->Nodes[Node].Y)*A->SurfaceAtlas.Size.X+int(A->Nodes[Node].X);
  FVector N=A->SurfaceAtlas.Frames[Cell].Normal;
  if(Frame!=1180)P+=FVector(0,0,8);
  FVector Position=A->GetActorTransform().TransformPosition(P);
  FVector Offset=Frame==1210?N*16+FVector(55,0,4):N*55+FVector(0,0,3);
  FVector Eye=A->GetActorTransform().TransformPosition(P+Offset);
  auto Cam=GetWorld()->SpawnActor<ACameraActor>(Eye,FRotationMatrix::MakeFromX(Position-Eye).Rotator());Cam->GetCameraComponent()->SetFieldOfView(42);GetWorld()->GetFirstPlayerController()->SetViewTarget(Cam);
 }
 if(Natural&&Frame==1162)Shot(TEXT("root-macro"));if(Natural&&Frame==1192)Shot(TEXT("fork-macro"));if(Natural&&Frame==1222)Shot(TEXT("root-side-macro"));
 if(Natural&&Frame==1350&&A){Check(A->GetActiveRootCount()==1&&RootLife(A)>.9f,TEXT("removing added root leaves original GPU root live"));Check(A->SetRootLimit(1),TEXT("natural cap returns to1 after root removal"));}
 if(Frame==1150+PostDelay){View(TEXT("Gallery1"));for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==Mode){F->SetRecoveryMode(true);F->ClearAtWorldPosition(F->GetActorTransform().TransformPosition(F->InitialPlantLocations[0]),70);}}
 if(Frame==1360+PostDelay){bool Clean=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==Mode)Clean&=RootLife(F)<.01f&&F->GetActiveRootCount()==0;Check(Clean,TEXT("prototype keep-cleared retires root and frees capacity"));Shot(TEXT("cleared"));}
 if(Frame==1390+PostDelay){bool Replant=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==Mode)Replant&=F->PlantAtWorldPosition(F->GetActorTransform().TransformPosition(F->InitialPlantLocations[0]));Check(Replant,TEXT("prototype can replant at cap1 after clear"));}
 if(Frame==1600+PostDelay){bool Mature=true;for(auto F:StudyFields)if(F->ArtPreset->SkeletonMode==Mode)Mature&=RootLife(F)>.9f;Check(Mature,TEXT("prototype replanted GPU root establishes"));Shot(TEXT("replant"));
  FFileHelper::SaveStringToFile(FrameTimings,*(Out/TEXT("frame-gpu.csv")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("geometry.csv")));FFileHelper::SaveStringToFile(Report,*(Out/TEXT("audit.txt")));FFileHelper::SaveStringToFile(StudyPerformance,*(Out/TEXT("performance.csv")));
 }
 if(Frame==1620+PostDelay){UE_LOG(LogTemp,Display,TEXT("CINEMATIC_STUDY_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
}
