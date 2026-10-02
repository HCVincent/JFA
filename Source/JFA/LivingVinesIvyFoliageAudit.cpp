#include "LivingVinesAudit.h"
#include "LivingVineField.h"
#include "LivingVineSupportData.h"
#include "LivingVineTimeline.h"
#include "VineDevelopment.h"
#include "EngineUtils.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Math/RotationMatrix.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "TextureResource.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ContentStreaming.h"
#include "HAL/IConsoleManager.h"
#if WITH_EDITOR
#include "LivingVinesStaticBaker.h"
#include "ShaderCompiler.h"
#endif
namespace {
TArray<FFloat16Color> IvyState(ALivingVineField* F) {
 FlushRenderingCommands();TArray<FFloat16Color> V;
 if(F&&F->GetPlantStateTexture())F->GetPlantStateTexture()->GameThread_GetRenderTargetResource()->ReadFloat16Pixels(V);
 return V;
}
FVector IvyCenter(ALivingVineField* F,int I) {
 auto Sec=F->Vines->GetProcMeshSection(0);FVector P(0);
 if(!Sec||Sec->ProcVertexBuffer.Num()<(I+1)*13)return P;
 for(int K=0;K<12;++K)P+=Sec->ProcVertexBuffer[I*13+K].Position;return P/12;
}
}
void ALivingVinesAudit::IvyFoliageTick() {
 static FRotator KeyBeforeBacklight;
 const FString Out=FPaths::ProjectSavedDir()/TEXT("IvyFoliage");
 const bool CaptureBake=FParse::Param(FCommandLine::Get(),TEXT("IvyFoliageCreateBake"));
 auto StaticView=[&](int Mode){if(BakeView){BakeView->SetActorHiddenInGame(Mode!=1);Cast<AStaticMeshActor>(BakeView)->GetStaticMeshComponent()->SetVisibility(Mode==1);}A->Vines->SetVisibility(Mode==0);TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(Mode==0);};
 auto View=[&](const TCHAR* Tag){for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(Tag)){GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);return true;}return false;};
 auto Shot=[&](const FString& Name){FScreenshotRequest::RequestScreenshot(Out/(Name+TEXT(".png")),false,false);};
 auto SaveCanopyPerformance=[&](){FFileHelper::SaveStringToFile(StudyPerformance,*(Out/TEXT("canopy-performance.csv")));if(A)FFileHelper::SaveStringToFile(A->GetGpuTimingSamples(),*(Out/TEXT("canopy-core-gpu.csv")));};
 if(Frame>300&&(FParse::Param(FCommandLine::Get(),TEXT("IvyCanopyPreview"))||FParse::Param(FCommandLine::Get(),TEXT("IvyCanopySupports")))){FRHIMemoryStats M;FTextureMemoryStats T;RHIGetMemoryStats(M);RHIGetTextureMemoryStats(T);StudyPerformance+=FString::Printf(TEXT("%d,%.6f,%.6f,%llu,%llu,%llu\n"),Frame,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GGameThreadTime),M.UsedLocal,M.BudgetLocal,T.StreamingMemorySize+T.NonStreamingMemorySize);}
 auto Macro=[&](FVector Target,FVector Offset,float Fov){for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("IvyMacro"))){
  auto T=A->GetActorTransform().TransformPosition(Target),P=T+A->GetActorTransform().TransformVectorNoScale(Offset);It->SetActorLocation(P);It->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(P,T));It->GetCameraComponent()->SetFieldOfView(Fov);GetWorld()->GetFirstPlayerController()->SetViewTarget(*It);return true;}return false;};
 auto LeafMacro=[&](float Along,float Distance,float Fov){if(A->LeafTransforms.IsEmpty())return false;auto L=A->LeafTransforms[0];
  return Macro(L.TransformPosition(FVector(Along,0,.2)),L.TransformVectorNoScale(FVector(0,9,Distance)),Fov);};
 auto LeafState=[&](){auto V=IvyState(A);int I=A->LeafNodes.IsEmpty()?-1:A->LeafNodes[0];return V.IsValidIndex(I)?V[I]:FFloat16Color(FLinearColor::Black);};
 auto Sample=[&](){FTimelineSample S;S.Time=A->GetSimulationTime();S.State=IvyState(A);S.Nodes=A->Nodes;S.Keys=A->DevelopmentKeys;S.Leaves=A->LeafTransforms;S.LeafNodes=A->LeafNodes;TimelineSamples.Add(S);};
 auto Preserved=[&](int SampleIndex,int Root){auto& S=TimelineSamples[SampleIndex];bool Same=true;int Count=0;
  for(int I=0;I<S.Leaves.Num();++I){auto Key=S.Keys[S.LeafNodes[I]];if(int(Key.X)!=Root)continue;int Node=A->DevelopmentKeys.Find(Key),Leaf=A->LeafNodes.Find(Node);Same&=Node>=0&&Leaf>=0;if(Leaf>=0)Same&=S.Leaves[I].Equals(A->LeafTransforms[Leaf],0);++Count;}
  return Same&&Count>10;};
#include "LivingVinesAssetIsolation.inl"
#include "LivingVinesContactAudit.inl"
 if(FParse::Param(FCommandLine::Get(),TEXT("IvyLeafStudy"))){
  if(Frame==10){
   IFileManager::Get().MakeDirectory(*Out,true);
   for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ActorHasTag(TEXT("Organized")))A=*It;}
   Check(A&&StudyFields.Num()==3,TEXT("leaf study loads baseline and two independent organized plants"));
   if(!A){FPlatformMisc::RequestExitWithStatus(false,1);return;}
   if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures")))C->Set(1,ECVF_SetByCode);
   View(TEXT("StudyFrontOrganized"));
  }
  if(!A)return;
  if(Frame==600){
   StudyGeometry=TEXT("field,nodes,leaves,terminal_leaves,tint_min,tint_max\n");
   for(auto F:StudyFields){
    F->SetPaused(true);Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&F->GeneratedLeaves>=10&&RootLife(F)>.9,TEXT("small branch grows through GPU and actual PCG"));
    if(!F->ResolvedArt->OrganizedFoliage)continue;
    bool Metadata=true,Meshes=true;int Seen=0,Young=0;float Low=1,High=0;auto Pool=F->GetLeafMeshes();
    Check(F->LeafTints.Num()==F->LeafTransforms.Num()&&F->LeafMeshIndices.Num()==F->LeafTransforms.Num(),TEXT("each organized leaf has explicit phenotype"));
    TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);
    for(auto C:Parts)for(int J=0;J<C->GetInstanceCount();++J){
     const int K=J*C->NumCustomDataFloats;
     if(C->NumCustomDataFloats!=2||!C->PerInstanceSMCustomData.IsValidIndex(K+1)){Metadata=false;continue;}
     int Leaf=F->LeafNodes.Find(FMath::RoundToInt(C->PerInstanceSMCustomData[K]));
     if(!F->LeafTints.IsValidIndex(Leaf)){Metadata=false;continue;}
     const float Tint=C->PerInstanceSMCustomData[K+1];Low=FMath::Min(Low,Tint);High=FMath::Max(High,Tint);
     Metadata&=Tint==F->LeafTints[Leaf];Meshes&=Pool[F->LeafMeshIndices[Leaf]]==C->GetStaticMesh();Young+=F->LeafMeshIndices[Leaf]==Pool.Num()-1;++Seen;
    }
    Check(Metadata&&Seen==F->GeneratedLeaves,TEXT("GPU material receives stable per-leaf tint from PCG"));
    Check(Meshes&&Young>0&&Young<Seen/2,TEXT("explicit silhouette selection reserves small young leaves for tips"));
    StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%.6f,%.6f\n"),*F->Tags[0].ToString(),F->Nodes.Num(),Seen,Young,Low,High);
   }
   IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();
  }
  const TCHAR* Views[]={TEXT("StudyFrontBaseline"),TEXT("StudyFrontOrganized"),TEXT("StudySideOrganized"),TEXT("StudyFrontVariation")};
  for(int I=0;I<4;++I){if(Frame==620+I*36)Check(View(Views[I]),TEXT("saved small branch camera loads"));if(Frame==640+I*36)Shot(FString(TEXT("leaf-"))+Views[I]);}
  if(Frame==774)LeafMacro(4,34,38);if(Frame==802)Shot(TEXT("leaf-face"));
  if(Frame==810){auto L=A->LeafTransforms[0];FVector Normal=A->GetActorTransform().TransformVectorNoScale(L.GetRotation().RotateVector(FVector::UpVector));for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key"))){KeyBeforeBacklight=It->GetActorRotation();It->SetActorRotation(Normal.Rotation());}}
  if(Frame==844)Shot(TEXT("leaf-backlit"));
  if(Frame==852){A->StaticSupport->SetVisibility(false);for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key")))It->SetActorRotation(KeyBeforeBacklight);auto L=A->LeafTransforms[0];Macro(L.TransformPosition(FVector(4,0,.2)),L.TransformVectorNoScale(FVector(0,9,-34)),38);}
  if(Frame==880)Shot(TEXT("leaf-reverse"));
  if(Frame==890){FFileHelper::SaveStringToFile(Report,*(Out/TEXT("leaf-study.txt")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("leaf-study.csv")));UE_LOG(LogTemp,Display,TEXT("IVY_LEAF_STUDY_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("IvyCanopySupports"))){
  if(Frame==10){
   IFileManager::Get().MakeDirectory(*Out,true);
   for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ActorHasTag(TEXT("CornerDense")))A=*It;if(It->ActorHasTag(TEXT("WindowDense")))B=*It;}
   Check(A&&B&&StudyFields.Num()==8,TEXT("eight canopy fields on four independent support shapes"));
   if(!A||!B||StudyFields.Num()!=8){FPlatformMisc::RequestExitWithStatus(false,1);return;}
   for(auto F:StudyFields)Check(F->SupportData&&F->SupportError.IsEmpty()&&F->ArtPreset&&F->ArtPreset->NaturalCanopy&&F->GetLeafMeshes().Num()==6,TEXT("saved support topology and complete canopy recipe load"));
   if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures")))C->Set(1,ECVF_SetByCode);
   if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))C->Set(100,ECVF_SetByCode);
   View(TEXT("Gallery1"));
  }
  if(!A||!B)return;
  if(Frame==600){
   StudyGeometry=TEXT("field,nodes,leaves,spatial_nodes,max_surface_distance_cm,max_ancestry\n");
   for(auto F:StudyFields){
    F->SetPaused(true);auto Pool=F->GetLeafMeshes();TSet<UStaticMesh*> Used;bool Meshes=true,Connected=true,Attached=true;int Spatial=0,Roots=0,DepthMax=0;double Lift=0;
    TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto C:Parts)if(C->GetInstanceCount()>0){Meshes&=Pool.Contains(C->GetStaticMesh());Used.Add(C->GetStaticMesh());}
    Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&F->GeneratedLeaves>100&&Meshes&&Used.Num()==6,TEXT("four-support PCG assembles all six silhouettes"));
    for(int I=0;I<F->Nodes.Num();++I){int P=int(F->Nodes[I].Z);Connected&=P<I;Roots+=P<0;int Depth=0;for(int J=I;J>=0&&Depth<=512;J=int(F->Nodes[J].Z))++Depth;DepthMax=FMath::Max(DepthMax,Depth);
     JFA::FSurfaceHit H;if(F->Nodes[I].X<0){++Spatial;if(F->SurfaceAtlas.ClosestPoint(FVector(F->NodeSpheres[I]),H))Lift=FMath::Max(Lift,H.Distance);else Connected=false;}}
    for(int I=0;I<F->LeafTransforms.Num();++I)Attached&=FVector::Distance(F->LeafTransforms[I].GetLocation(),IvyCenter(F,F->LeafNodes[I]))<.001;
    Check(Connected&&Roots==1&&DepthMax<512&&Spatial>0&&Lift<36,TEXT("single connected canopy occupies bounded near-surface volume"));
    Check(Attached,TEXT("four-support leaf petioles attach to actual mother rings"));
    Check(RootLife(F)>.9,TEXT("each support has an established actual GPU root"));
    StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%.6f,%d\n"),*F->Tags[0].ToString(),F->Nodes.Num(),F->GeneratedLeaves,Spatial,Lift,DepthMax);
   }
  }
  const TCHAR* SupportViews[]={TEXT("CornerFront1"),TEXT("CornerSide1"),TEXT("WindowFront1"),TEXT("WindowSide1"),TEXT("CylinderFront1"),TEXT("CylinderSide1"),TEXT("ArchFront1"),TEXT("ArchSide1"),TEXT("Gallery1"),TEXT("Gallery0"),TEXT("ArchFront0"),TEXT("ArchSide0")};
  for(int I=0;I<12;++I){if(Frame==610+I*24)Check(View(SupportViews[I]),TEXT("saved canopy support camera loads"));if(Frame==622+I*24)Shot(FString(TEXT("canopy-"))+SupportViews[I]);}
  if(Frame==902){auto P=IvyCenter(A,0);JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);Macro(P+FVector(0,0,5),A->SurfaceAtlas.Frames[H.Cell].Normal*55+FVector(9,0,5),34);}
  if(Frame==914)Shot(TEXT("canopy-root-macro"));
  if(Frame==926)LeafMacro(3.3,35,35);if(Frame==938)Shot(TEXT("canopy-petiole-macro"));
  if(Frame==950){int Fork=0;for(int I=1;I<A->Nodes.Num();++I)if(int(A->Nodes[I].Z)<I-1){Fork=int(A->Nodes[I].Z);break;}auto P=IvyCenter(A,Fork);JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);Macro(P+FVector(0,0,5),A->SurfaceAtlas.Frames[H.Cell].Normal*55+FVector(-9,0,5),38);TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(false);}
  if(Frame==962)Shot(TEXT("canopy-fork-macro"));
  if(Frame==974){TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(true);View(TEXT("CornerFront1"));QualityPauseState=IvyState(B);A->SetPaused(false);PointA=A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);Check(A->ClearAtWorldPosition(PointA,25),TEXT("four-support keep-cleared root removal"));}
  if(Frame==1080){Check(A->GetActiveRootCount()==0&&RootLife(A)<.01,TEXT("four-support root capacity is released"));auto V=IvyState(B);Check(V.Num()==QualityPauseState.Num()&&FMemory::Memcmp(V.GetData(),QualityPauseState.GetData(),V.Num()*sizeof(FFloat16Color))==0,TEXT("neighbor GPU state is unchanged by another support clear"));Shot(TEXT("canopy-support-cleared"));}
  if(Frame==1090)Check(A->PlantAtWorldPosition(PointA),TEXT("four-support root can be replanted at capacity"));
  if(Frame==1165){auto V=IvyState(A);int Tip=-1;float Best=-1;for(int I=0;I<A->Nodes.Num();++I)if(V[I].R.GetFloat()>.1&&V[I].A.GetFloat()<.98&&A->Nodes[I].W>Best){Tip=I;Best=A->Nodes[I].W;}Check(Tip>=0,TEXT("canopy tip retains a real young GPU age"));if(Tip>=0){auto P=IvyCenter(A,Tip);JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);Macro(P,A->SurfaceAtlas.Frames[H.Cell].Normal*45+FVector(8,0,3),34);}}
  if(Frame==1177)Shot(TEXT("canopy-tip-macro"));if(Frame==1430)View(TEXT("CornerFront1"));
  if(Frame==1450){Check(A->GetActiveRootCount()==1&&RootLife(A)>.9,TEXT("replanted canopy root develops again"));Shot(TEXT("canopy-support-replanted"));}
  if(Frame==1460){A->SetPaused(true);LeafMacro(3.3f,35,35);auto L=A->LeafTransforms[0];FVector Normal=A->GetActorTransform().TransformVectorNoScale(L.GetRotation().RotateVector(FVector::UpVector));for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key"))){KeyBeforeBacklight=It->GetActorRotation();It->SetActorRotation(Normal.Rotation());}}
  if(Frame==1472)Shot(TEXT("canopy-backlit"));
  if(Frame==1480){for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key")))It->SetActorRotation(KeyBeforeBacklight);SaveCanopyPerformance();FFileHelper::SaveStringToFile(Report,*(Out/TEXT("canopy-supports.txt")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("canopy-supports-geometry.csv")));UE_LOG(LogTemp,Display,TEXT("IVY_CANOPY_SUPPORTS_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
  return;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("IvyCanopyPreview"))){
  const bool Interactions=FParse::Param(FCommandLine::Get(),TEXT("IvyCanopyAudit"));
  const bool CanopyBake=FParse::Param(FCommandLine::Get(),TEXT("IvyCanopyBake"));
  const bool CanopyVideo=FParse::Param(FCommandLine::Get(),TEXT("IvyCanopyVideo"));
  static int SpatialTarget=-1,SpatialAnchor=-1;
  if(Frame==10){
   IFileManager::Get().MakeDirectory(*Out,true);
   for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ActorHasTag(TEXT("Canopy317")))A=*It;}
   Check(A&&StudyFields.Num()==3,TEXT("three independent canopy seeds loaded"));
   if(!A){FPlatformMisc::RequestExitWithStatus(false,1);return;}
   Check(A->StaticSupport->GetMaterial(0)&&A->StaticSupport->GetMaterial(0)->GetName()==TEXT("M_Neutral"),TEXT("whole-plant study loads neutral support before stone hero"));
   if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures")))C->Set(1,ECVF_SetByCode);
   if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))C->Set(100,ECVF_SetByCode);
   if(Interactions)Check(A->BeginRecording(),TEXT("canopy recording starts with full leaf pool"));
   if(CanopyBake){const TPair<const TCHAR*,int> Settings[]={
    {TEXT("r.Lumen.DiffuseIndirect.Allow"),0},{TEXT("r.Lumen.Reflections.Allow"),0},{TEXT("r.AntiAliasingMethod"),1},
    {TEXT("r.Shadow.Virtual.Enable"),0},{TEXT("r.Shadow.Virtual.Cache"),0},{TEXT("r.EyeAdaptationQuality"),0},
    {TEXT("r.Shadow.RadiusThreshold"),0},{TEXT("r.Test.FreezeTemporalSequences"),1}};
    for(auto S:Settings)if(auto C=IConsoleManager::Get().FindConsoleVariable(S.Key))C->Set(S.Value,ECVF_SetByCode);}
   View(TEXT("CanopyFront317"));
  }
  if(CanopyVideo){
   if(Frame==20){IFileManager::Get().MakeDirectory(*(Out/TEXT("canopy-frames")),true);A->ResetSimulation();PointA=A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);Check(A->PlantAtWorldPosition(PointA),TEXT("canopy video starts with a fresh clicked root"));}
   if(Frame==50)Check(LeafMacro(3.3f,40,36),TEXT("canopy video frames a real attached leaf"));
   if(Frame==71){auto V=LeafState();Check(V.R.GetFloat()>0&&V.A.GetFloat()>0&&V.A.GetFloat()<.85,TEXT("new leaf kit begins genuinely folded on GPU"));}
   if(Frame==151){auto V=LeafState();Check(V.A.GetFloat()>.3&&V.A.GetFloat()<1,TEXT("new leaf kit progressively unfolds on GPU"));}
   if(Frame==300){auto V=LeafState();Check(V.R.GetFloat()>.9&&V.A.GetFloat()>.99,TEXT("new leaf kit matures on GPU"));}
   if(Frame>=60&&Frame<=300&&Frame%6==0)Shot(FString::Printf(TEXT("canopy-frames/unfold-%04d"),(Frame-60)/6));
   if(Frame==310){A->ResetSimulation();Check(A->PlantAtWorldPosition(PointA),TEXT("whole-plant growth recording starts empty"));View(TEXT("CanopyFront317"));}
   if(Frame>=330&&Frame<=1050&&Frame%6==0)Shot(FString::Printf(TEXT("canopy-frames/growth-%04d"),(Frame-330)/6));
   if(Frame==1060){Check(RootLife(A)>.9,TEXT("recorded whole plant matures through real RHI"));SaveCanopyPerformance();FFileHelper::SaveStringToFile(Report,*(Out/TEXT("canopy-video.txt")));UE_LOG(LogTemp,Display,TEXT("IVY_CANOPY_VIDEO_COMPLETE %s"),Passed?TEXT("PASS"):TEXT("FAIL"));FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
   return;
  }
  if(Frame==180)Shot(TEXT("canopy-young"));
  if(Frame==600){
   if(CanopyBake){TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetForcedLodModel(1);}
   for(auto F:StudyFields){Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&F->GeneratedLeaves>100,TEXT("connected canopy assembled by actual PCG"));
    auto S=F->Vines->GetProcMeshSection(0);StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d\n"),*F->GetName(),F->Nodes.Num(),F->LeafTransforms.Num(),S?S->ProcIndexBuffer.Num()/3:0,F->GetActiveRootCount(),int(F->ArtPreset->SkeletonMode));F->SetPaused(true);
    if(F->ArtPreset->OrganizedFoliage&&!F->ArtPreset->ContactCanopy&&F->ArtPreset->LeafSeparation>0){
     bool Spaced=F->LeafMeshIndices.Num()==F->LeafTransforms.Num();TArray<FVector4d> Centers;const auto Pool=F->GetLeafMeshes();
     for(int I=0;Spaced&&I<F->LeafTransforms.Num();++I){if(!Pool.IsValidIndex(F->LeafMeshIndices[I])){Spaced=false;break;}
      const auto Bounds=Pool[F->LeafMeshIndices[I]]->GetBounds();const auto& L=F->LeafTransforms[I];
      const FVector P=L.TransformPosition(Bounds.Origin*F->LeafScaleMultiplier);const double R=FMath::Min(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)*L.GetScale3D().GetMax()*F->LeafScaleMultiplier;
      for(const auto& C:Centers)Spaced&=FVector::Distance(P,FVector(C))+1.e-4>=(R+C.W)*F->ArtPreset->LeafSeparation;
      Centers.Add(FVector4d(P,R));
     }
     Check(Spaced,TEXT("mature blade centers obey the requested within-root separation"));
    }
   }
   Shot(TEXT("canopy-front-317"));
  }
  if(Frame==612)View(TEXT("CanopySide317"));if(Frame==624)Shot(TEXT("canopy-side-317"));
  if(Frame==636){View(TEXT("CanopyFront317"));TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(false);}
  if(Frame==648)Shot(TEXT("canopy-bare-317"));
  if(Frame==660){TArray<UInstancedStaticMeshComponent*> Parts;A->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(true);View(TEXT("CanopyFront911"));}
  if(Frame==672)Shot(TEXT("canopy-front-911"));
  if(Frame==684)View(TEXT("CanopyFront2027"));if(Frame==696)Shot(TEXT("canopy-front-2027"));
  if(Frame==708){View(TEXT("CanopyFront317"));Macro(FVector(-35,-3,175),FVector(-30,-120,10),46);}
  if(Frame==720)Shot(TEXT("canopy-cluster"));
  if(Frame==722){auto M=LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_CanopyStone.M_LV_CanopyStone"));
#if WITH_EDITOR
   if(M)M->EnsureIsComplete();
#endif
   if(M){A->StaticSupport->SetMaterial(0,M);M->SetForceMipLevelsToBeResident(true,true,60,0,true);}
   for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("CanopyBackdrop")))It->SetActorHiddenInGame(false);
   View(TEXT("CanopyHero"));IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();}
  if(Frame==732)Shot(TEXT("canopy-hero"));
#if WITH_EDITOR
  if(CanopyBake&&Frame==735){
   FString Asset,Existing;FParse::Value(FCommandLine::Get(),TEXT("CanopyBakeOutput="),Asset);FParse::Value(FCommandLine::Get(),TEXT("CanopyBakeExisting="),Existing);
   auto Stem=LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
   const bool Climbing=FParse::Param(FCommandLine::Get(),TEXT("IvyClimbingStudy"));
   auto Leaf=LoadObject<UMaterialInterface>(nullptr,A->ArtPreset->ContactCanopy?TEXT("/LivingVines/Materials/M_LV_ContactBakedLeaf.M_LV_ContactBakedLeaf"):Climbing?TEXT("/LivingVines/Materials/M_LV_ClimbingBakedLeaf.M_LV_ClimbingBakedLeaf"):A->ArtPreset->OrganizedFoliage?TEXT("/LivingVines/Materials/M_LV_OrganizedBakedLeaf.M_LV_OrganizedBakedLeaf"):TEXT("/LivingVines/Materials/M_LV_CanopyBakedLeaf.M_LV_CanopyBakedLeaf"));
   for(auto M:{Stem,Leaf})if(M)M->EnsureIsComplete();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
   IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();
   FLivingVineBakeInfo Info;FString Error;UStaticMesh* Mesh=nullptr;
   if(Existing.IsEmpty())Mesh=ULivingVinesStaticBaker::BakeField(A,Asset,false,Stem,Leaf,Info,Error);
   else{Asset=Existing;Mesh=LoadObject<UStaticMesh>(nullptr,*(Asset+TEXT(".")+FPaths::GetBaseFilename(Asset)));}
   Check(Mesh&&Error.IsEmpty(),TEXT("spatial canopy bakes real GPU pose with all leaf variants"));
   if(Mesh){auto Actor=GetWorld()->SpawnActor<AStaticMeshActor>();Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);Actor->SetActorTransform(A->GetActorTransform());Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);Actor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);Actor->SetActorHiddenInGame(true);BakeView=Actor;
    FString Json=FString::Printf(TEXT("{\"asset\":\"%s\",\"time\":%.9f,\"leaves\":%d,\"leafTriangles\":%d,\"stemTriangles\":%d}\n"),*Asset,Info.SimulationTime,Info.VisibleLeaves,Info.LeafTriangles,Info.StemTriangles);FFileHelper::SaveStringToFile(Json,*(Out/TEXT("canopy-bake.json")));}
  }
#endif
  if(CanopyBake){if(Frame==740)Shot(TEXT("canopy-bake-dynamic"));if(Frame==744)StaticView(1);if(Frame==755)Shot(TEXT("canopy-bake-static"));if(Frame==759)StaticView(2);if(Frame==770)Shot(TEXT("canopy-bake-background"));if(Frame==775)StaticView(0);}
  if(CanopyBake){if(Frame==778)View(TEXT("CanopyFront317"));if(Frame==790)Shot(TEXT("canopy-wide-dynamic"));if(Frame==794)StaticView(1);if(Frame==806)Shot(TEXT("canopy-wide-static"));if(Frame==810)StaticView(2);if(Frame==822)Shot(TEXT("canopy-wide-background"));}
  if(Interactions){
   if(Frame==735){
    auto V=IvyState(A);bool Connected=true;int Spatial=0;float MaxLift=0;
    for(int I=0;I<A->Nodes.Num();++I){int Parent=int(A->Nodes[I].Z);Connected&=Parent<I;
     JFA::FSurfaceHit H;const FVector P(A->NodeSpheres[I]);
     if(A->Nodes[I].X<0&&A->SurfaceAtlas.ClosestPoint(P,H)){
      ++Spatial;MaxLift=FMath::Max(MaxLift,float(H.Distance));
      if(H.Distance>(A->ArtPreset->ContactCanopy?2:14)&&V[I].R.GetFloat()>.95&&SpatialTarget<0){SpatialTarget=I;SpatialAnchor=Parent;while(SpatialAnchor>=0&&A->Nodes[SpatialAnchor].X<0)SpatialAnchor=int(A->Nodes[SpatialAnchor].Z);}
     }
    }
    if(A->ArtPreset->ContactCanopy){bool Valid=A->ContactDiagnostics.Num()==A->Nodes.Num();for(auto D:A->ContactDiagnostics)Valid&=D.Z<=A->ArtPreset->MaxUnsupportedLength+.01;
     Check(Connected&&Spatial>0&&Valid,TEXT("contact shoots retain ancestor connection and bounded unsupported length; not an art verdict"));
    }else Check(Connected&&Spatial>100&&MaxLift>14&&MaxLift<36,TEXT("legacy lifted-shoot geometry regression only, not canopy art acceptance"));
    Check(SpatialTarget>=0&&SpatialAnchor>=0,TEXT("mature free shoot and attached ancestor selected from GPU state"));
    Check(A->GetLeafMeshes().Num()==6,TEXT("six actual silhouettes available to PCG and recording"));
    if(SpatialTarget>=0){FVector P=A->GetActorTransform().TransformPosition(FVector(A->NodeSpheres[SpatialTarget])),Hit;
     Check(A->RaycastGrowth(P+FVector(0,-100,0),FVector(0,1,0),Hit)&&Hit.Y<A->GetActorLocation().Y-2,TEXT("clear picker reaches spatial shoots before the wall"));}
    QualityPauseState=V;
   }
   if(Frame==745){
    auto V=IvyState(A);Check(V.Num()==QualityPauseState.Num()&&FMemory::Memcmp(V.GetData(),QualityPauseState.GetData(),V.Num()*sizeof(FFloat16Color))==0,TEXT("spatial canopy pauses exactly"));
    A->SetPaused(false);View(TEXT("CanopyFront317"));
    if(SpatialTarget>=0){PointA=A->GetActorTransform().TransformPosition(FVector(A->NodeSpheres[SpatialTarget]));A->BeginClearStroke();Check(A->ClearAtWorldPosition(PointA,3),TEXT("3D brush clears a shoot without touching support"));}
   }
   if(Frame>745&&Frame<805&&SpatialTarget>=0)A->ClearAtWorldPosition(PointA,3);
   if(Frame==805){A->EndClearStroke();if(SpatialTarget>=0){auto V=IvyState(A);Check(V[SpatialTarget].R.GetFloat()<.01,TEXT("held clear brush keeps retreating instead of resetting fade"));}}
   if(Frame==825&&SpatialTarget>=0){auto V=IvyState(A);Check(V[SpatialTarget].R.GetFloat()<.01&&V[SpatialAnchor].R.GetFloat()>.9,TEXT("free shoot dies while attached ancestor survives"));Shot(TEXT("canopy-spatial-cleared"));Sample();}
   if(Frame==835)A->SetRecoveryMode(false);
   if(Frame==1025&&SpatialTarget>=0){auto V=IvyState(A);Check(V[SpatialTarget].R.GetFloat()>.9,TEXT("spatial auto recovery restores parent-constrained shoot"));Shot(TEXT("canopy-recovered"));Sample();A->SetRecoveryMode(true);PointB=A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);Check(A->ClearAtWorldPosition(PointB,22),TEXT("clear attached root"));}
   if(Frame==1130){Check(A->GetActiveRootCount()==0,TEXT("root clear releases full canopy capacity"));auto V=IvyState(A);float Life=0;for(int I=0;I<A->Nodes.Num();++I)Life=FMath::Max(Life,V[I].R.GetFloat());Check(Life<.02,TEXT("root removal suppresses all attached and free descendants"));Check(A->PlantAtWorldPosition(PointB),TEXT("replant after reaching root limit and clearing"));}
   if(Frame==1570){Sample();AuditTake=A->EndRecording();FString E;Check(AuditTake&&AuditTake->Validate(E)&&AuditTake->LeafVariants.Num()==4,TEXT("take preserves six-mesh pool and spatial clear events"));Shot(TEXT("canopy-replanted"));}
   if(Frame==1580&&AuditTake){Check(A->SetTimeline(AuditTake),TEXT("canopy take enters playback"));for(auto& S:TimelineSamples){Check(A->SeekTimeline(S.Time),TEXT("canopy seek reconstructs clear/recovery/replant"));auto V=IvyState(A);float Error=0;if(V.Num()!=S.State.Num())Error=1;else for(int I=0;I<V.Num();++I)for(int K=0;K<4;++K)Error=FMath::Max(Error,FMath::Abs((&V[I].R)[K].GetFloat()-(&S.State[I].R)[K].GetFloat()));Check(Error<.003&&A->Nodes==S.Nodes&&A->DevelopmentKeys==S.Keys,TEXT("spatial replay matches exact geometry and GPU life within .003"));}
    Check(A->SeekTimeline(TimelineSamples[0].Time),TEXT("spatial backward seek succeeds"));auto V=IvyState(A);Check(SpatialTarget>=0&&V[SpatialTarget].R.GetFloat()<.01,TEXT("backward replay restores free-shoot hold"));}
  }
  if(Frame==(Interactions?1600:CanopyBake?830:735)){SaveCanopyPerformance();FFileHelper::SaveStringToFile(Report,*(Out/TEXT("canopy-preview.txt")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("canopy-geometry.csv")));UE_LOG(LogTemp,Display,TEXT("IVY_CANOPY_PREVIEW_COMPLETE %s"),Passed?TEXT("PASS"):TEXT("FAIL"));FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
  return;
 }
 if(Frame==10){
  if(CaptureBake){
   LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
   LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedLeaf.M_LV_NaturalIvyBakedLeaf"));
   // Match the established bake oracle: remove representation-dependent caches.
   const TPair<const TCHAR*,int> Settings[]={
    {TEXT("r.Lumen.DiffuseIndirect.Allow"),0},{TEXT("r.Lumen.Reflections.Allow"),0},
    {TEXT("r.AntiAliasingMethod"),1},{TEXT("r.VolumetricFog.TemporalReprojection"),0},
    {TEXT("r.Streaming.FullyLoadUsedTextures"),1},{TEXT("r.EyeAdaptationQuality"),0},
    {TEXT("r.Shadow.Virtual.Enable"),0},{TEXT("r.Shadow.Virtual.Cache"),0},
    {TEXT("r.VolumetricFog.Jitter"),0},{TEXT("r.Test.FreezeTemporalSequences"),1},
    {TEXT("r.Shadow.MaxCSMResolution"),2048},{TEXT("r.Shadow.MaxResolution"),2048},
    {TEXT("r.Shadow.RadiusThreshold"),0}};
   for(auto S:Settings)if(auto C=IConsoleManager::Get().FindConsoleVariable(S.Key))C->Set(S.Value,ECVF_SetByCode);
  }
  IFileManager::Get().MakeDirectory(*Out,true);IFileManager::Get().MakeDirectory(*(Out/TEXT("frames")),true);
  for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ActorHasTag(TEXT("CornerDense")))A=*It;if(It->ActorHasTag(TEXT("WindowDense")))B=*It;}
  Check(StudyFields.Num()==8&&A&&B,TEXT("eight saved M2 ivy fields with primary and neighbor"));
  if(!A||!B||StudyFields.Num()!=8){FPlatformMisc::RequestExitWithStatus(false,1);return;}
  Check(A->SupportData!=B->SupportData,TEXT("independent ordinary static support graphs"));
  Check(A->PlantDevelopment&&A->KeepCleared,TEXT("GPU birth-age development and keep-cleared enabled"));
  Check(A->LeafMesh&&A->LeafMeshB&&A->LeafMesh!=A->LeafMeshB,TEXT("mature and smaller young leaves are real distinct meshes"));
  Check(A->LeafMesh&&A->LeafMesh->GetNumLODs()==3&&A->LeafMeshB->GetNumLODs()==3,TEXT("both leaf meshes have three saved geometry LODs"));
  Check(A->LeafMesh&&A->LeafMesh->GetBounds().BoxExtent.Z>.15,TEXT("blade has physical curvature"));
  Check(A->ArtPreset&&A->ArtPreset->NaturalFoliage,TEXT("volumetric leaf ordering is opt-in natural mode"));
  if(!CaptureBake){for(TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("IvySnapshot")))BakeView=*It;
   auto M=BakeView?Cast<AStaticMeshActor>(BakeView)->GetStaticMeshComponent()->GetStaticMesh():nullptr;
   bool Static=M&&M->GetStaticMaterials().Num()==2&&M->GetRenderData()&&!M->GetRenderData()->LODResources.IsEmpty();
   if(M)for(auto Slot:M->GetStaticMaterials()){TArray<FMaterialParameterInfo> Params;TArray<FGuid> IDs;if(!Slot.MaterialInterface){Static=false;continue;}
#if WITH_EDITOR
    Slot.MaterialInterface->EnsureIsComplete();
#endif
    Static&=Slot.MaterialInterface->IsComplete();
    Slot.MaterialInterface->SetForceMipLevelsToBeResident(true,true,60,0,true);
    Slot.MaterialInterface->GetAllTextureParameterInfo(Params,IDs);for(auto P:Params){UTexture* T=nullptr;Slot.MaterialInterface->GetTextureParameterValue(P,T);Static&=P.Name!=TEXT("PlantState")&&!Cast<UTextureRenderTarget2D>(T);}}
#if WITH_EDITOR
   if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
#endif
   IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();
   Check(Static,TEXT("cold saved ivy snapshot loads real geometry with state-free materials"));
  }
  Check(View(TEXT("Gallery1")),TEXT("saved dense gallery camera"));
  for(auto F:StudyFields){
   Check(F->SupportData&&F->ArtSeed==317&&F->ArtPreset&&F->ArtPreset->SkeletonMode==ELivingVineSkeletonMode::NaturalSurface&&F->ArtPreset->NaturalFoliage,TEXT("fixture keeps fixed topology seed and natural foliage preset"));
  }
  TSet<const ULivingVineArtPreset*> Presets;for(auto F:StudyFields)Presets.Add(F->ArtPreset);
  Check(Presets.Num()==3,TEXT("sparse dense and attached ledge are three saved structural presets"));
 }
 if(!A||!B)return;
 if(Frame==20){A->ResetSimulation();PointA=A->GetActorTransform().TransformPosition(A->InitialPlantLocations[0]);Check(A->PlantAtWorldPosition(PointA),TEXT("new foliage plants from transformed click"));Check(A->GetActiveRootCount()==1,TEXT("one leader per clicked root"));}
 if(Frame==55)Check(LeafMacro(8,62,32),TEXT("saved macro frames an actual first leaf instance"));
 if(Frame>=60&&Frame<=300&&Frame%6==0)Shot(FString::Printf(TEXT("frames/unfold-%04d"),(Frame-60)/6));
 if(Frame==71){auto S=LeafState();UE_LOG(LogTemp,Display,TEXT("IVY_AGE_YOUNG life=%.7f open=%.7f"),S.R.GetFloat(),S.A.GetFloat());Check(S.A.GetFloat()>0&&S.A.GetFloat()<.85,TEXT("actual GPU leaf starts folded after birth"));Shot(TEXT("leaf-young"));}
 if(Frame==151){auto S=LeafState();UE_LOG(LogTemp,Display,TEXT("IVY_AGE_UNFOLD life=%.7f open=%.7f"),S.R.GetFloat(),S.A.GetFloat());Check(S.A.GetFloat()>.3&&S.A.GetFloat()<1,TEXT("actual GPU leaf progressively unfolds"));Shot(TEXT("leaf-unfolding"));}
 if(Frame==361){
  if(CaptureBake)for(auto F:StudyFields){F->SetPaused(true);TArray<UInstancedStaticMeshComponent*> C;F->GetComponents(C);for(auto P:C)P->SetForcedLodModel(1);}
  auto S=LeafState();Check(S.R.GetFloat()>.9&&S.A.GetFloat()>.99,TEXT("actual GPU leaf becomes established and fully unfolded"));Shot(TEXT("leaf-mature"));
  for(auto F:StudyFields){Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&F->GeneratedLeaves>10,TEXT("PCG assembles all selected real ivy leaves"));
   bool Meshes=true;TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto C:Parts)if(C->GetInstanceCount()>0)Meshes&=(C->GetStaticMesh()==F->LeafMesh||C->GetStaticMesh()==F->LeafMeshB)&&C->GetStaticMesh()->GetPathName().Contains(TEXT("SM_NaturalIvy"));Check(Meshes,TEXT("actual PCG components use newly configured ivy meshes"));
   auto Sec=F->Vines->GetProcMeshSection(0);StudyGeometry+=FString::Printf(TEXT("%s,%d,%d,%d,%d,%d\n"),*F->GetName(),F->Nodes.Num(),F->LeafTransforms.Num(),Sec?Sec->ProcIndexBuffer.Num()/3:0,F->GetActiveRootCount(),int(F->ArtPreset->SkeletonMode));
  }
  bool Attached=true,Outward=true;for(int I=0;I<A->LeafTransforms.Num();++I){auto L=A->LeafTransforms[I];int Node=A->LeafNodes[I];Attached&=FVector::Distance(L.GetLocation(),IvyCenter(A,Node))<.001;JFA::FSurfaceHit H;if(A->SurfaceAtlas.ClosestPoint(L.GetLocation(),H))Outward&=FVector::DotProduct(L.GetRotation().RotateVector(FVector::ForwardVector),A->SurfaceAtlas.Frames[H.Cell].Normal)>.1;else Outward=false;}
  Check(Attached,TEXT("each petiole origin is attached to its exact mother ring"));Check(Outward,TEXT("leaf blades project out of support instead of facing inward"));
  A->SetPaused(true);PausedTime=A->GetSimulationTime();QualityPauseState=IvyState(A);
 }
 if(Frame==415){auto V=IvyState(A);Check(V.Num()==65536&&V.Num()==QualityPauseState.Num()&&FMemory::Memcmp(V.GetData(),QualityPauseState.GetData(),V.Num()*sizeof(FFloat16Color))==0,TEXT("pause preserves actual GPU atlas exactly"));Check(A->GetSimulationTime()==PausedTime&&!A->PlantAtWorldPosition(PointA)&&!A->ClearAtWorldPosition(PointA,25),TEXT("pause freezes wind time and rejects spatial edits"));A->SetPaused(false);if(CaptureBake)for(auto F:StudyFields){F->SetPaused(false);TArray<UInstancedStaticMeshComponent*> C;F->GetComponents(C);for(auto P:C)P->SetForcedLodModel(0);}}
#if WITH_EDITOR
 if(CaptureBake&&Frame==366){
  FString Asset,Existing;FParse::Value(FCommandLine::Get(),TEXT("IvyBakeOutput="),Asset);FParse::Value(FCommandLine::Get(),TEXT("IvyBakeExisting="),Existing);
  auto Stem=LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedStem.M_LV_NaturalIvyBakedStem"));
  auto Leaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/LivingVines/Materials/M_LV_NaturalIvyBakedLeaf.M_LV_NaturalIvyBakedLeaf"));
  // These static resources are first loaded here. Wait for their actual shader
  // permutations; a default-material frame is not a bake comparison.
  for(auto M:{Stem,Leaf})if(M)M->EnsureIsComplete();
  if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
  for(auto M:{Stem,Leaf})if(M){M->SetForceMipLevelsToBeResident(true,true,60,0,true);TArray<UTexture*> Textures;M->GetUsedTextures(Textures);Check(M->IsComplete(),TEXT("baked material has a complete actual shader map"));UE_LOG(LogTemp,Display,TEXT("IVY_BAKE_MATERIAL %s textures=%d"),*M->GetName(),Textures.Num());}
  IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();
  FLivingVineBakeInfo Info;FString Error;UStaticMesh* Mesh=nullptr;
  if(Existing.IsEmpty())Mesh=ULivingVinesStaticBaker::BakeField(A,Asset,false,Stem,Leaf,Info,Error);
  else{Asset=Existing;Mesh=LoadObject<UStaticMesh>(nullptr,*(Asset+TEXT(".")+FPaths::GetBaseFilename(Asset)));Info.VisibleLeaves=A->GeneratedLeaves;Info.SimulationTime=A->GetSimulationTime();if(Mesh&&Mesh->GetRenderData())for(auto S:Mesh->GetRenderData()->LODResources[0].Sections){if(S.MaterialIndex==0)Info.StemTriangles+=S.NumTriangles;else Info.LeafTriangles+=S.NumTriangles;}}
  if(Mesh){for(int I=0;I<Mesh->GetStaticMaterials().Num();++I)UE_LOG(LogTemp,Display,TEXT("IVY_BAKE_SLOT %d %s"),I,*GetNameSafe(Mesh->GetStaticMaterials()[I].MaterialInterface));
   auto &L=Mesh->GetRenderData()->LODResources[0];for(auto S:L.Sections)UE_LOG(LogTemp,Display,TEXT("IVY_BAKE_SECTION %d %d"),S.MaterialIndex,S.NumTriangles);
   UE_LOG(LogTemp,Display,TEXT("IVY_BAKE_UV channels=%d first=%s"),L.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords(),*FVector2D(L.VertexBuffers.StaticMeshVertexBuffer.GetVertexUV(0,0)).ToString());
  }
  Check(Mesh&&Error.IsEmpty()&&Info.VisibleLeaves>10,TEXT("new ivy snapshot captures actual paused GPU pose"));
  if(Mesh){auto Actor=GetWorld()->SpawnActor<AStaticMeshActor>();Actor->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);Actor->SetActorTransform(A->GetActorTransform());Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);Actor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);Check(Actor->GetStaticMeshComponent()->GetStaticMesh()==Mesh&&Actor->GetActorTransform().Equals(A->GetActorTransform(),.00001),TEXT("actual baked render component has the source transform and mesh"));BakeView=Actor;Actor->SetActorHiddenInGame(true);
   const FString Data=FString::Printf(TEXT("{\"asset\":\"%s\",\"time\":%.9f,\"leaves\":%d,\"leafTriangles\":%d,\"stemTriangles\":%d}\n"),*Asset,Info.SimulationTime,Info.VisibleLeaves,Info.LeafTriangles,Info.StemTriangles);FFileHelper::SaveStringToFile(Data,*(Out/TEXT("bake.json")));
  }
 }
#endif
 if(CaptureBake){if(Frame==372)Shot(TEXT("mature-dynamic"));if(Frame==376)StaticView(1);if(Frame==383)Shot(TEXT("mature-static"));if(Frame==387)StaticView(2);if(Frame==389)Shot(TEXT("mature-background"));if(Frame==390)StaticView(0);}
 if(CaptureBake){if(Frame==392)View(TEXT("CornerFront1"));if(Frame==396)Shot(TEXT("mature-wide-dynamic"));if(Frame==397)StaticView(1);if(Frame==403)Shot(TEXT("mature-wide-static"));if(Frame==405)StaticView(2);if(Frame==408)Shot(TEXT("mature-wide-background"));if(Frame==409)StaticView(0);}
 if(!CaptureBake&&BakeView){if(Frame==376)StaticView(1);if(Frame==383)Shot(TEXT("saved-static-macro"));if(Frame==390)StaticView(0);}
 const TCHAR* ViewTags[]={TEXT("CornerFront1"),TEXT("CornerSide1"),TEXT("WindowFront1"),TEXT("WindowSide1"),TEXT("CylinderFront1"),TEXT("CylinderSide1"),TEXT("ArchFront1"),TEXT("ArchSide1")};
 for(int I=0;I<8;++I){if(Frame==410+I*24)Check(View(ViewTags[I]),TEXT("fixed front or side camera loaded"));if(Frame==422+I*24)Shot(ViewTags[I]);}
 if(Frame==610)View(TEXT("Gallery1"));if(Frame==623)Shot(TEXT("dense-gallery"));
 if(Frame==634)View(TEXT("Gallery0"));if(Frame==647)Shot(TEXT("sparse-gallery"));
 if(Frame==658){JFA::FSurfaceHit H;auto P=IvyCenter(A,0);A->SurfaceAtlas.ClosestPoint(P,H);Macro(P+FVector(0,0,6),A->SurfaceAtlas.Frames[H.Cell].Normal*70+FVector(10,0,8),32);}
 if(Frame==671)Shot(TEXT("root-macro"));
 if(Frame==682)LeafMacro(1.7,30,32);if(Frame==695)Shot(TEXT("petiole-macro"));
 if(Frame==706){int Fork=0;for(int I=1;I<A->Nodes.Num();++I)if(int(A->Nodes[I].Z)<I-1){Fork=int(A->Nodes[I].Z);break;}auto P=IvyCenter(A,Fork),T=(IvyCenter(A,Fork+1)-P).GetSafeNormal();JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);Macro(P+T*7.5,A->SurfaceAtlas.Frames[H.Cell].Normal*70+FVector(-12,0,5),38);}
 if(Frame==719)Shot(TEXT("fork-leafy-macro"));
 if(Frame==721){TArray<UInstancedStaticMeshComponent*> C;A->GetComponents(C);for(auto P:C)P->SetVisibility(false);}
 if(Frame==725)Shot(TEXT("fork-macro"));
 if(Frame==729){TArray<UInstancedStaticMeshComponent*> C;A->GetComponents(C);for(auto P:C)P->SetVisibility(true);}
 if(Frame==730){auto L=A->LeafTransforms[0];Macro(L.TransformPosition(FVector(11,0,.2)),L.TransformVectorNoScale(FVector(28,0,-18)),38);
  const auto N=A->GetActorTransform().TransformVectorNoScale(L.GetRotation().RotateVector(FVector::UpVector));
  for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key"))){KeyBeforeBacklight=It->GetActorRotation();It->SetActorRotation(FRotationMatrix::MakeFromX(-N).Rotator());}
 }
 if(Frame==743)Shot(TEXT("backlit"));
 if(Frame==745)for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("Key")))It->SetActorRotation(KeyBeforeBacklight);
 if(Frame==748)Check(View(TEXT("ArchFront0")),TEXT("attached ledge preset front camera"));if(Frame==755)Shot(TEXT("ledge-front"));
 if(Frame==775)Check(View(TEXT("ArchSide0")),TEXT("attached ledge preset side camera"));if(Frame==787)Shot(TEXT("ledge-side"));
 if(Frame==760){Sample();PointB=PointA+FVector(105,0,6);Check(A->SetRootLimit(2)&&A->PlantAtWorldPosition(PointB),TEXT("new root appends with stable foliage identities"));Check(Preserved(0,0),TEXT("appending root preserves original local leaf transforms exactly"));}
 if(Frame==1000){Sample();A->ClearAtWorldPosition(PointA,25);}
 if(Frame==1110){Check(A->GetActiveRootCount()==1,TEXT("held clear frees original capacity while neighbor survives"));Check(A->PlantAtWorldPosition(PointA),TEXT("cleared capacity can be reused at root limit"));Check(Preserved(1,1),TEXT("compacting cleared root preserves surviving leaf transforms"));}
 if(Frame==1125){auto V=IvyState(A);int Retained=0;for(int I=0;I<A->LeafNodes.Num();++I){int Node=A->LeafNodes[I];if(int(A->DevelopmentKeys[Node].X)==1&&V[Node].R.GetFloat()>.9&&V[Node].A.GetFloat()>.99)++Retained;}Check(Retained>10,TEXT("surviving GPU leaves keep mature age after compaction"));}
 if(Frame==1190){A->ClearAtWorldPosition(PointA,10000);View(TEXT("CornerFront1"));}
 if(Frame==1390){Check(RootLife(A)<.01&&A->GetActiveRootCount()==0,TEXT("keep-cleared removes all foliage and releases capacity"));Check(RootLife(B)>.9,TEXT("removal preserves the independent neighboring field"));Check(LeafState().A.GetFloat()==0,TEXT("removed leaf resets actual GPU unfold age"));Shot(TEXT("cleared"));}
 if(Frame==1400){A->ResetSimulation();A->SetRootLimit(1);Check(A->PlantAtWorldPosition(PointA),TEXT("replant after complete removal succeeds"));}
 if(Frame==1415){Check(RootLife(A)<.5,TEXT("replant begins as new progressive growth"));Shot(TEXT("replant"));}
 if(Frame==1480){auto V=IvyState(A);int Tip=-1;float Best=-1;for(int I=0;I<A->Nodes.Num();++I)if(V.IsValidIndex(I)&&V[I].R.GetFloat()>.1&&V[I].A.GetFloat()<.98&&A->Nodes[I].W>Best){Tip=I;Best=A->Nodes[I].W;}Check(Tip>=0,TEXT("actual growing tip has young GPU age"));if(Tip>=0){auto P=IvyCenter(A,Tip);JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);Macro(P,A->SurfaceAtlas.Frames[H.Cell].Normal*40+FVector(8,0,3),34);}}
 if(Frame==1490)Shot(TEXT("tip-macro"));
 if(Frame==1640){Check(A->BeginRecording(),TEXT("new natural foliage can begin a deterministic take"));}
 if(Frame==1900){Sample();AuditTake=A->EndRecording();Check(AuditTake&&AuditTake->IsValidLowLevel(),TEXT("new leaf preset snapshot retained in take"));Check(A->SetTimeline(AuditTake)&&A->SeekTimeline(TimelineSamples.Last().Time),TEXT("new foliage take seeks to recorded time"));A->SetPaused(true);}
 if(Frame==1910){
  auto& S=TimelineSamples.Last();auto V=IvyState(A);Check(V.Num()==65536&&V.Num()==S.State.Num()&&FMemory::Memcmp(V.GetData(),S.State.GetData(),V.Num()*sizeof(FFloat16Color))==0,TEXT("new foliage replay matches actual GPU birth age exactly"));
  Check(A->Nodes==S.Nodes&&A->DevelopmentKeys==S.Keys&&A->LeafNodes==S.LeafNodes,TEXT("new foliage replay keeps branch and leaf identities exact"));
  bool Same=A->LeafTransforms.Num()==S.Leaves.Num();for(int I=0;Same&&I<S.Leaves.Num();++I)Same&=A->LeafTransforms[I].Equals(S.Leaves[I],0);Check(Same,TEXT("new foliage replay keeps all leaf frames exact"));
 }
 if(Frame>300&&Frame<1920){FRHIMemoryStats M;FTextureMemoryStats T;RHIGetMemoryStats(M);RHIGetTextureMemoryStats(T);StudyPerformance+=FString::Printf(TEXT("%d,%.6f,%.6f,%llu,%llu,%llu\n"),Frame,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GGameThreadTime),M.UsedLocal,M.BudgetLocal,T.StreamingMemorySize+T.NonStreamingMemorySize);}
 if(Frame==1920){FFileHelper::SaveStringToFile(Report,*(Out/TEXT("audit.txt")));FFileHelper::SaveStringToFile(StudyGeometry,*(Out/TEXT("geometry.csv")));FFileHelper::SaveStringToFile(StudyPerformance,*(Out/TEXT("performance.csv")));FFileHelper::SaveStringToFile(A->GetGpuTimingSamples(),*(Out/TEXT("core-gpu.csv")));UE_LOG(LogTemp,Display,TEXT("IVY_FOLIAGE_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);}
}
