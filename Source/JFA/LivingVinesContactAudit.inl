// Same saved cameras, maturity and lighting in all four views; foliage alone toggles.
if(FParse::Param(FCommandLine::Get(),TEXT("ContactCanopyCapture"))){
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("ContactCanopy");
 auto Capture=[&](FString Name){FScreenshotRequest::RequestScreenshot(Dir/(Name+TEXT(".png")),false,false);};
 if(Frame>300){FRHIMemoryStats M;RHIGetMemoryStats(M);StudyPerformance+=FString::Printf(TEXT("%d,%.6f,%.6f,%llu,%llu\n"),Frame,FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),FPlatformTime::ToMilliseconds(GGameThreadTime),M.UsedLocal,M.BudgetLocal);}
 if(Frame==10){
  IFileManager::Get().MakeDirectory(*Dir,true);StudyGeometry=TEXT("seed,node,parent,role,attached,unsupported_cm,gap_cm,x,y,z,radius\n");
  for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ArtSeed==317)A=*It;}
  Check(A&&StudyFields.Num()==3,TEXT("three saved contact fields load"));
  if(!A){FPlatformMisc::RequestExitWithStatus(false,1);return;}
  if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures")))C->Set(1,ECVF_SetByCode);
  if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))C->Set(100,ECVF_SetByCode);
  View(TEXT("CanopyFront317"));
 }
 if(Frame==1800){
  for(auto F:StudyFields){F->SetPaused(true);auto V=IvyState(F);
   bool Valid=F->ResolvedArt&&F->ResolvedArt->ContactCanopy&&F->ContactDiagnostics.Num()==F->Nodes.Num();
   Check(Valid,TEXT("saved field runs contact scaffold with per-node state"));
   Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&F->GeneratedLeaves>100,TEXT("real PCG assembles nonempty layered foliage"));
   bool Mature=true,Parents=true,Bounded=true;for(int I:F->LeafNodes)Mature&=V.IsValidIndex(I)&&V[I].R.GetFloat()>.99f&&V[I].A.GetFloat()>.99f;
   for(int I=0;Valid&&I<F->Nodes.Num();++I){const auto D=F->ContactDiagnostics[I],P=F->NodeSpheres[I];Parents&=int(F->Nodes[I].Z)<I;Bounded&=D.Z<=F->ArtPreset->MaxUnsupportedLength+.01;
    StudyGeometry+=FString::Printf(TEXT("%d,%d,%d,%.0f,%.0f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),F->ArtSeed,I,int(F->Nodes[I].Z),D.X,D.Y,D.Z,D.W,P.X,P.Y,P.Z,P.W);
   }
   Check(Mature,TEXT("all compared leaves actually mature through GPU"));Check(Parents&&Bounded,TEXT("parent chain and unsupported length retain hard constraints"));
  }
 }
 const int Seeds[]={317,911,2027};const TCHAR* Views[]={TEXT("front"),TEXT("side"),TEXT("bare-front"),TEXT("bare-side")};
 for(int S=0;S<3;++S)for(int V=0;V<4;++V){const int At=1810+(S*4+V)*30;
  if(Frame==At){for(auto F:StudyFields){TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(V<2);}
   const FString Tag=FString::Printf(TEXT("Canopy%s%d"),V%2?TEXT("Side"):TEXT("Front"),Seeds[S]);Check(View(*Tag),TEXT("matched saved front/side camera exists"));}
  if(Frame==At+18)Capture(FString::Printf(TEXT("%d-%s"),Seeds[S],Views[V]));
 }
 if(Frame==2180){for(auto F:StudyFields){TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(true);}Check(View(TEXT("SceneMacro")),TEXT("saved petiole cluster camera exists"));}
 if(Frame==2200)Capture(TEXT("cluster"));
 auto LeafVisibility=[&](bool Visible){for(auto F:StudyFields){TArray<UInstancedStaticMeshComponent*> Parts;F->GetComponents(Parts);for(auto C:Parts)C->SetVisibility(Visible);}};
 if(Frame==2220)LeafVisibility(false);
 if(Frame==2240)Capture(TEXT("cluster-bare-front"));
 if(Frame==2260){for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("SceneMacro"))){
  const auto Transform=A->GetActorTransform();JFA::FSurfaceHit H;
  if(A->SurfaceAtlas.Raycast(Transform.InverseTransformPosition(It->GetActorLocation()),Transform.InverseTransformVectorNoScale(It->GetActorForwardVector()),H)){
   auto C=GetWorld()->SpawnActor<ACameraActor>();C->Tags.Add(TEXT("ContactMacroSide"));const FVector N=A->SurfaceAtlas.Frames[H.Cell].Normal;
   const FVector Target=Transform.TransformPosition(H.Position),Offset=N*120+FVector::CrossProduct(FVector::UpVector,N)*150+FVector::UpVector*10;
   C->SetActorLocation(Target+Transform.TransformVectorNoScale(Offset));C->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(C->GetActorLocation(),Target));
   C->GetCameraComponent()->SetFieldOfView(46);C->GetCameraComponent()->PostProcessSettings=It->GetCameraComponent()->PostProcessSettings;GetWorld()->GetFirstPlayerController()->SetViewTarget(C);
  }else Check(false,TEXT("cluster macro ray must hit the measured support"));break;
 }}
 if(Frame==2280)Capture(TEXT("cluster-bare-side"));
 if(Frame==2300)LeafVisibility(true);
 if(Frame==2320)Capture(TEXT("cluster-side"));
 if(Frame==2340){auto C=GetWorld()->SpawnActor<ACameraActor>();const auto T=A->GetActorTransform();const FVector P=FVector(A->NodeSpheres[0]);JFA::FSurfaceHit H;A->SurfaceAtlas.ClosestPoint(P,H);
  const FVector N=A->SurfaceAtlas.Frames[H.Cell].Normal;C->SetActorLocation(T.TransformPosition(P+N*65+FVector::UpVector*10));C->SetActorRotation(UKismetMathLibrary::FindLookAtRotation(C->GetActorLocation(),T.TransformPosition(P+FVector::UpVector*10)));C->GetCameraComponent()->SetFieldOfView(40);
  for(TActorIterator<ACameraActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("SceneMacro")))C->GetCameraComponent()->PostProcessSettings=It->GetCameraComponent()->PostProcessSettings;
  GetWorld()->GetFirstPlayerController()->SetViewTarget(C);
 }
 if(Frame==2360)Capture(TEXT("root"));
 if(Frame==2380){
  FFileHelper::SaveStringToFile(StudyGeometry,*(Dir/TEXT("nodes.csv")));
  FString LeafData=TEXT("seed,leaf,node,length_cm,width_cm,tint,x,y,z,nx,ny,nz,center_depth_cm,support_x,support_y,support_z,attachment_error_cm,min_vertex_depth_cm\n");
  FString Kit=TEXT("seed,mesh,vertices,min_x,length_cm,base_offset_cm\n");
  for(auto F:StudyFields){const auto Pool=F->GetLeafMeshes();bool Calibrated=true,Connected=true;
   for(auto Mesh:Pool){const auto& Buffers=Mesh->GetRenderData()->LODResources[0].VertexBuffers;const auto& VB=Buffers.PositionVertexBuffer;double MinX=DBL_MAX,MaxX=-DBL_MAX;FVector Base(0);int BaseCount=0;
    for(uint32 V=0;V<VB.GetNumVertices();++V){MinX=FMath::Min(MinX,double(VB.VertexPosition(V).X));MaxX=FMath::Max(MaxX,double(VB.VertexPosition(V).X));}
    // The alpha carrier can extend behind the petiole. UV.y=-1 explicitly
    // identifies its tube, so a silhouette bounding-box minimum is not a pivot.
    for(uint32 V=0;V<VB.GetNumVertices();++V)if(Buffers.StaticMeshVertexBuffer.GetVertexUV(V,0).Y<0&&FMath::Abs(VB.VertexPosition(V).X)<.001){Base+=FVector(VB.VertexPosition(V));++BaseCount;}
    if(BaseCount)Base/=BaseCount;Calibrated&=BaseCount>0&&Base.Size()<.05&&MaxX>1;
    Kit+=FString::Printf(TEXT("%d,%s,%u,%.6f,%.6f,%.6f\n"),F->ArtSeed,*Mesh->GetName(),VB.GetNumVertices(),MinX,MaxX-MinX,Base.Size());
   }
   for(int I=0;I<F->LeafTransforms.Num();++I){auto L=F->LeafTransforms[I];auto Mesh=Pool[F->LeafMeshIndices[I]];auto Bounds=Mesh->GetBounds();auto P=L.GetLocation(),N=L.GetRotation().RotateVector(FVector::UpVector);
   const float AttachmentError=FVector::Distance(P,FVector(F->NodeSpheres[F->LeafNodes[I]]));Connected&=AttachmentError<.001;
   JFA::FSurfaceHit H;const FVector Center=L.TransformPosition(Bounds.Origin*F->LeafScaleMultiplier);F->SurfaceAtlas.ClosestPoint(Center,H);
   const double Depth=FVector::DotProduct(Center-H.Position,F->SurfaceAtlas.Frames[H.Cell].Normal);double MinDepth=DBL_MAX;
   const auto& VB=Mesh->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
   for(uint32 V=0;V<VB.GetNumVertices();++V){JFA::FSurfaceHit VH;const FVector VP=L.TransformPosition(FVector(VB.VertexPosition(V))*F->LeafScaleMultiplier);F->SurfaceAtlas.ClosestPoint(VP,VH,H.Cell);MinDepth=FMath::Min(MinDepth,FVector::DotProduct(VP-VH.Position,F->SurfaceAtlas.Frames[VH.Cell].Normal));}
   LeafData+=FString::Printf(TEXT("%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n"),F->ArtSeed,I,F->LeafNodes[I],(Bounds.Origin.X+Bounds.BoxExtent.X)*L.GetScale3D().X*F->LeafScaleMultiplier,Bounds.BoxExtent.Y*2*L.GetScale3D().Y*F->LeafScaleMultiplier,F->LeafTints[I],P.X,P.Y,P.Z,N.X,N.Y,N.Z,Depth,H.Position.X,H.Position.Y,H.Position.Z,AttachmentError,MinDepth);
  }
   Check(Calibrated,TEXT("actual loaded leaf vertex bases match the petiole pivot and physical length convention"));
   Check(Connected,TEXT("all leaf petiole bases share an actual supporting branch node"));
  }
  FFileHelper::SaveStringToFile(LeafData,*(Dir/TEXT("leaves.csv")));
  FFileHelper::SaveStringToFile(Kit,*(Dir/TEXT("leaf-kit.csv")));
  FFileHelper::SaveStringToFile(StudyPerformance,*(Dir/TEXT("performance.csv")));
  FFileHelper::SaveStringToFile(A->GetGpuTimingSamples(),*(Dir/TEXT("core-gpu.csv")));
  FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("report.txt")));
  UE_LOG(LogTemp,Display,TEXT("CONTACT_CANOPY_CAPTURE_COMPLETE %s checks=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
 }
 return;
}
