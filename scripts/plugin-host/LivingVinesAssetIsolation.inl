// Diagnostic only: freeze our actual mature PCG result, then swap art without
// regenerating its nodes, leaf attachment transforms, cameras, or lighting.
if(FParse::Param(FCommandLine::Get(),TEXT("IvyAssetIsolation"))){
 const bool Scene=FParse::Param(FCommandLine::Get(),TEXT("IvyReferenceScene"));
 const int Phase=Frame==10?10:Frame-1200; // Capture only after 30 seconds of actual simulation.
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("IvyAssetIsolation")/(Scene?TEXT("scene"):TEXT(""));
 static TArray<UInstancedStaticMeshComponent*> ReferenceParts;
 static TArray<TArray<FTransform>> FrozenLeaves;
 static TArray<TArray<FVector4f>> FrozenNodes;
 auto Capture=[&](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(Dir/Name,false,false);};
 if(Frame==10){
  IFileManager::Get().MakeDirectory(*Dir,true);ReferenceParts.Reset();FrozenLeaves.Reset();FrozenNodes.Reset();
  for(TActorIterator<ALivingVineField> It(GetWorld());It;++It){StudyFields.Add(*It);if(It->ActorHasTag(TEXT("Canopy317")))A=*It;}
  Check(A&&StudyFields.Num()==3,TEXT("asset isolation loads the original three fixed seeds"));
  if(!A){FPlatformMisc::RequestExitWithStatus(false,1);return;}
  if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.FullyLoadUsedTextures")))C->Set(1,ECVF_SetByCode);
  if(auto C=IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage")))C->Set(100,ECVF_SetByCode);
  View(TEXT("CanopyFront317"));
 }
 if(!A)return;
 if(Phase==600){
  for(auto F:StudyFields){F->SetPaused(true);FrozenLeaves.Add(F->LeafTransforms);FrozenNodes.Add(F->Nodes);const auto Life=IvyState(F);bool Mature=true;for(int Node:F->LeafNodes)Mature &= Life.IsValidIndex(Node)&&Life[Node].R.GetFloat()>.99f&&Life[Node].A.GetFloat()>.99f;Check(Mature,TEXT("all compared leaves are fully grown on the GPU"));Check(F->GeneratedLeaves==F->LeafTransforms.Num()&&RootLife(F)>.9,TEXT("asset isolation baseline is actual mature GPU and PCG output"));}
  Capture(TEXT("original-front-317.png"));
 }
 if(Phase==610)View(TEXT("CanopySide317"));if(Phase==630)Capture(TEXT("original-side-317.png"));
 if(Phase==640)View(TEXT("CanopyFront911"));if(Phase==660)Capture(TEXT("original-front-911.png"));
 if(Phase==670)View(TEXT("CanopyFront2027"));if(Phase==690)Capture(TEXT("original-front-2027.png"));
 if(Phase==700){if(Scene)View(TEXT("SceneMacro"));else Macro(FVector(-35,-3,175),FVector(-30,-120,10),46);}
 if(Phase==720)Capture(TEXT("original-cluster.png"));
 if(Phase==730){
  TArray<UStaticMesh*> Pool;
  for(int I=1;I<=8;++I)Pool.Add(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/CrazyIvy/Statics/Meshes/Leaves/leaf%02d.leaf%02d"),I,I)));
  auto Adult=LoadObject<UMaterialInterface>(nullptr,TEXT("/CrazyIvy/Statics/Materials/foliage/MI_ivy_HederaHelix_leaf_adult_NoWind.MI_ivy_HederaHelix_leaf_adult_NoWind"));
  auto Young=LoadObject<UMaterialInterface>(nullptr,TEXT("/CrazyIvy/Statics/Materials/foliage/MI_ivy_HederaHelix_leaf_young_NoWind.MI_ivy_HederaHelix_leaf_young_NoWind"));
  bool Loaded=Adult&&Young;for(auto M:Pool)Loaded&=M!=nullptr;
  Check(Loaded,TEXT("eight original Crazy Ivy meshes and original no-wind materials load"));
  if(!Loaded){FPlatformMisc::RequestExitWithStatus(false,1);return;}
#if WITH_EDITOR
  Adult->EnsureIsComplete();Young->EnsureIsComplete();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
#endif
  Adult->SetForceMipLevelsToBeResident(true,true,120,0,true);Young->SetForceMipLevelsToBeResident(true,true,120,0,true);
  StudyGeometry=TEXT("seed,nodes,original_leaves,reference_leaves,reference_triangles,min_scale_ratio,max_scale_ratio\n");
  for(auto F:StudyFields){
   TArray<UInstancedStaticMeshComponent*> Original;F->GetComponents(Original);for(auto C:Original)C->SetVisibility(false);
   TArray<UInstancedStaticMeshComponent*> Parts;
   for(int K=0;K<16;++K){auto C=NewObject<UInstancedStaticMeshComponent>(F);F->AddInstanceComponent(C);C->SetupAttachment(F->GetRootComponent());C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetStaticMesh(Pool[K%8]);C->SetMaterial(0,K<8?Adult:Young);C->RegisterComponent();Parts.Add(C);ReferenceParts.Add(C);}
   int Count=0;double Lo=100,Hi=0;auto Old=F->GetLeafMeshes();
   for(int I=0;I<F->LeafTransforms.Num();++I){
    const int OldIndex=F->LeafMeshIndices[I],Variant=HashCombine(GetTypeHash(F->LeafNodes[I]),GetTypeHash(F->ArtSeed))%8;
    const bool Tip=OldIndex==Old.Num()-1;auto T=F->LeafTransforms[I];
    // Both kits have +X blade length, +Z face normal and a base-adjacent pivot.
    // Match the old blade/petiole X extent; preserve rotation and attachment point.
    const double Ratio=Old[OldIndex]->GetBounds().BoxExtent.X/Pool[Variant]->GetBounds().BoxExtent.X;
    T.SetScale3D(T.GetScale3D()*F->LeafScaleMultiplier*Ratio);Parts[Variant+(Tip?8:0)]->AddInstance(T);
    Lo=FMath::Min(Lo,Ratio);Hi=FMath::Max(Hi,Ratio);++Count;
   }
   int Actual=0;for(auto C:Parts)Actual+=C->GetInstanceCount();Check(Actual==F->GeneratedLeaves,TEXT("reference swap preserves every original leaf attachment and leaf count"));
   StudyGeometry+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%.9f,%.9f\n"),F->ArtSeed,F->Nodes.Num(),F->GeneratedLeaves,Actual,Actual*2,Lo,Hi);
  }
  IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();View(TEXT("CanopyFront317"));
 }
 if(Phase==780)Capture(TEXT("reference-front-317.png"));
 if(Phase==790)View(TEXT("CanopySide317"));if(Phase==820)Capture(TEXT("reference-side-317.png"));
 if(Phase==830)View(TEXT("CanopyFront911"));if(Phase==860)Capture(TEXT("reference-front-911.png"));
 if(Phase==870)View(TEXT("CanopyFront2027"));if(Phase==900)Capture(TEXT("reference-front-2027.png"));
 if(Phase==910){if(Scene)View(TEXT("SceneMacro"));else Macro(FVector(-35,-3,175),FVector(-30,-120,10),46);}
 if(Phase==940)Capture(TEXT("reference-cluster.png"));
 if(Phase==950){
  auto Bark=LoadObject<UMaterialInterface>(nullptr,TEXT("/CrazyIvy/Statics/Materials/foliage/MI_ivy_bark_tile_01.MI_ivy_bark_tile_01"));Check(Bark!=nullptr,TEXT("reference bark material loads"));
#if WITH_EDITOR
  if(Bark)Bark->EnsureIsComplete();if(GShaderCompilingManager)GShaderCompilingManager->FinishAllCompilation();
#endif
  if(Bark){Bark->SetForceMipLevelsToBeResident(true,true,120,0,true);for(auto F:StudyFields)F->Vines->SetMaterial(0,Bark);}
  IStreamingManager::Get().StreamAllResources(0);FlushRenderingCommands();
 }
 if(Phase==980)Capture(TEXT("reference-leaf-and-bark-cluster.png"));
 if(Phase==990)View(TEXT("CanopyFront317"));if(Phase==1020)Capture(TEXT("reference-leaf-and-bark-front-317.png"));
 if(Phase==1030){
  for(int K=0;K<StudyFields.Num();++K){auto F=StudyFields[K];bool Same=FrozenNodes[K]==F->Nodes&&FrozenLeaves[K].Num()==F->LeafTransforms.Num();for(int I=0;Same&&I<F->LeafTransforms.Num();++I)Same&=FrozenLeaves[K][I].Equals(F->LeafTransforms[I],0);Check(Same,TEXT("asset-only comparison leaves generator nodes and leaf transforms exactly unchanged"));}
  FFileHelper::SaveStringToFile(Report,*(Dir/TEXT("report.txt")));FFileHelper::SaveStringToFile(StudyGeometry,*(Dir/TEXT("geometry.csv")));
  UE_LOG(LogTemp,Display,TEXT("IVY_ASSET_ISOLATION_COMPLETE %s checks=%d; static appearance comparison only"),Passed?TEXT("PASS"):TEXT("FAIL"),Checks);FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
 }
 return;
}
