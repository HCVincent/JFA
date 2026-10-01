#include "VineGarden.h"
#include "ProceduralMeshComponent.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "Data/PCGPointData.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "MeshSelectors/PCGMeshSelectorWeighted.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"
#include "InstanceDataPackers/PCGInstanceDataPackerByAttribute.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
#include "JFAScene.h"
#include "LivingVineSupportData.h"
#include "LivingVineGuideVolume.h"
#include "EngineUtils.h"

class FVinePointsElement : public IPCGElement
{
 bool CanExecuteOnlyOnMainThread(FPCGContext*) const override { return true; }
 bool IsCacheable(const UPCGSettings*) const override { return false; }
 bool ExecuteInternal(FPCGContext* C) const override
 {
  auto A=Cast<AVineGarden>(C->GetTargetActor(nullptr));
  if(!A)return true;
  auto D=NewObject<UPCGPointData>();
  auto Attr=D->Metadata->CreateAttribute<float>(TEXT("StateIndex"),0,false,true);
  const bool Organized=A->ResolvedArt&&A->ResolvedArt->OrganizedFoliage;
  auto Tint=Organized?D->Metadata->CreateAttribute<float>(TEXT("LeafTint"),.5f,false,true):nullptr;
  auto MeshPath=Organized?D->Metadata->CreateAttribute<FSoftObjectPath>(TEXT("LeafMesh"),FSoftObjectPath(),false,true):nullptr;
  const auto Pool=A->GetLeafMeshes();
  auto& Points=D->GetMutablePoints();
  for(int32 I=0;I<A->LeafTransforms.Num();++I){FPCGPoint P;P.Transform=A->LeafTransforms[I];P.Transform.SetScale3D(P.Transform.GetScale3D()*A->LeafScaleMultiplier);P.Transform=P.Transform*A->GetActorTransform();P.Density=1;P.Seed=I*71+19;
   if(A->ResolvedArt&&A->ResolvedArt->NaturalFoliage){const auto K=A->DevelopmentKeys[A->LeafNodes[I]];P.Seed=int32(HashCombine(GetTypeHash(int32(K.X)),GetTypeHash(int32(K.Y))));}
   P.BoundsMin=FVector(-12);P.BoundsMax=FVector(12);
   if(A->ResolvedArt&&A->ResolvedArt->NaturalFoliage){FBox Bounds(ForceInit);for(auto Mesh:A->GetLeafMeshes())if(Mesh)Bounds+=Mesh->GetBoundingBox();if(Bounds.IsValid){Bounds=Bounds.ExpandBy(2.2f+A->LeafWindAmplitude);P.BoundsMin=Bounds.Min;P.BoundsMax=Bounds.Max;}}
   P.MetadataEntry=D->Metadata->AddEntry();Attr->SetValue(P.MetadataEntry,float(A->LeafNodes[I]));
   if(Organized){
    if(!A->LeafMeshIndices.IsValidIndex(I)||!A->LeafTints.IsValidIndex(I)||!Pool.IsValidIndex(A->LeafMeshIndices[I])){
     UE_LOG(LogTemp,Error,TEXT("Organized foliage is missing its leaf phenotype."));return true;
    }
    Tint->SetValue(P.MetadataEntry,A->LeafTints[I]);MeshPath->SetValue(P.MetadataEntry,FSoftObjectPath(Pool[A->LeafMeshIndices[I]]));
   }
   Points.Add(P);}
  auto& Out=C->OutputData.TaggedData.Emplace_GetRef();Out.Data=D;Out.Pin=PCGPinConstants::DefaultOutputLabel;
  return true;
 }
};
TArray<FPCGPinProperties> UVinePointsSettings::OutputPinProperties() const { return {FPCGPinProperties(PCGPinConstants::DefaultOutputLabel,EPCGDataType::Point)}; }
FPCGElementPtr UVinePointsSettings::CreateElement() const {return MakeShared<FVinePointsElement>();}
TArray<UStaticMesh*> AVineGarden::GetLeafMeshes() const {
 TArray<UStaticMesh*> Out;
 if(LeafMesh)Out.Add(LeafMesh);
 if(LeafMeshB)Out.Add(LeafMeshB);
 for(auto Mesh:LeafVariants)if(Mesh)Out.AddUnique(Mesh.Get());
 return Out;
}
AVineGarden::AVineGarden()
{
 Vines=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("ContinuousVines"));RootComponent=Vines;
 Vines->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Support=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LivingSupport"));Support->SetupAttachment(RootComponent);Support->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 StaticSupport=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticSupport"));StaticSupport->SetupAttachment(RootComponent);StaticSupport->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Foliage=CreateDefaultSubobject<UPCGComponent>(TEXT("PCGLeafAssembly"));
 Foliage->GenerationTrigger=EPCGComponentGenerationTrigger::GenerateOnDemand;
}
void AVineGarden::BindState(UTextureRenderTarget2D* Texture)
{
 StateTexture=Texture;
 if(StemMaterial){StemMID=UMaterialInstanceDynamic::Create(StemMaterial,this);StemMID->SetTextureParameterValue(TEXT("PlantState"),Texture);Vines->SetMaterial(0,StemMID);}
 if(LeafMaterial){LeafMID=UMaterialInstanceDynamic::Create(LeafMaterial,this);LeafMID->SetTextureParameterValue(TEXT("PlantState"),Texture);}
 if(PlantDevelopment&&StemMID&&LeafMID){StemMID->SetScalarParameterValue(TEXT("FieldScale"),GetActorScale3D().X);LeafMID->SetScalarParameterValue(TEXT("Wind"),LeafWindAmplitude);}
 OnFoliageGenerated(Foliage);
}
void AVineGarden::OnFoliageGenerated(UPCGComponent*)
{
 GeneratedLeaves=0;
 TArray<UInstancedStaticMeshComponent*> Parts;GetComponents(Parts);
 for(auto C:Parts){GeneratedLeaves+=C->GetInstanceCount();if(LeafMID)for(int Slot=0;Slot<C->GetNumMaterials();++Slot)C->SetMaterial(Slot,LeafMID);if(Cinematic)C->SetForcedLodModel(1);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 UE_LOG(LogTemp,Display,TEXT("VINE_PCG_INSTANCES %d expected=%d"),GeneratedLeaves,LeafTransforms.Num());
}
bool AVineGarden::IsGardenGenerating() const { return Foliage && (Foliage->IsGenerating() || Foliage->IsCleaningUp()); }
void AVineGarden::PreviewGarden()
{
 if(SupportData){if(!RefreshArtDirection()||!LoadSupportSurface())return;TArray<JFA::FSeed> S;TArray<uint32> O;O.Init(0,SurfaceAtlas.Frames.Num());int Best=0;for(int I=0;I<SurfaceAtlas.MeshTriangles.Num();++I)if(SurfaceAtlas.Frames[I].Position.Z+FMath::Abs(SurfaceAtlas.Frames[I].Position.X)*.4<SurfaceAtlas.Frames[Best].Position.Z+FMath::Abs(SurfaceAtlas.Frames[Best].Position.X)*.4)Best=I;if(ResolvedArt)LivingVinesArt::ConstrainSupport(SurfaceAtlas,O,ActiveGuides);if(O[Best]){for(int I=0;I<SurfaceAtlas.MeshTriangles.Num();++I)if(!O[I]){Best=I;break;}}S.Add({Best%128,Best/128,0,0});RebuildMeshSurface(SurfaceAtlas.Size,S,O);return;}
 if(SurfaceGrowth){TArray<JFA::FSeed> S;TArray<uint32> O;SurfaceAtlas.Build(FIntPoint(128,96));JFA::BuildSurfaceScene(SurfaceAtlas,1,S,O);RebuildSurface(SurfaceAtlas.Size,S,O);return;}
 TArray<JFA::FSeed> S;TArray<uint32> O;JFA::BuildScene(FIntPoint(192,128),1,S,O);for(int Y=0;Y<128;++Y)for(int X=0;X<192;++X){float U=float(X)/192,V=float(Y)/128;O[Y*192+X]=(U>.44&&U<.51&&V>.62&&V<.71)||(U>.77&&U<.82&&V>.49&&V<.56);}Rebuild(FIntPoint(192,128),S,O);
}
void AVineGarden::Rebuild(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles)
{
 if(SurfaceGrowth){RebuildSurface(Grid,Seeds,Obstacles);return;}
 Foliage->CleanupLocalImmediate(true);
 TArray<UStaticMeshComponent*> OldRocks;GetComponents(OldRocks);for(auto R:OldRocks)if(R->ComponentTags.Contains(TEXT("GardenObstacle")))R->DestroyComponent();
 // Greedy disjoint rectangles partition the exact grid mask. Rock bounds stay inside each rectangle.
 if(RockMesh){TArray<uint8> Used;Used.Init(0,Obstacles.Num());
  auto Bounds=RockMesh->GetBounds();
  for(int Y=0;Y<Grid.Y;++Y)for(int X=0;X<Grid.X;++X){int I=Y*Grid.X+X;if(!Obstacles[I]||Used[I])continue;
   int W=1,H=1;while(X+W<Grid.X&&Obstacles[I+W]&&!Used[I+W])++W;
   bool More=true;while(Y+H<Grid.Y&&More){for(int K=0;K<W;++K)if(!Obstacles[(Y+H)*Grid.X+X+K]||Used[(Y+H)*Grid.X+X+K]){More=false;break;}if(More)++H;}
   for(int J=0;J<H;++J)for(int K=0;K<W;++K)Used[(Y+J)*Grid.X+X+K]=1;
   float WW=W*1200.f/Grid.X,HH=H*800.f/Grid.Y;int NX=FMath::Max(1,FMath::CeilToInt(WW/65)),NY=FMath::Max(1,FMath::CeilToInt(HH/65));
   for(int J=0;J<NY;++J)for(int K=0;K<NX;++K){auto R=NewObject<UStaticMeshComponent>(this);R->ComponentTags.Add(TEXT("GardenObstacle"));R->SetStaticMesh(RockMesh);R->SetCollisionEnabled(ECollisionEnabled::NoCollision);R->SetupAttachment(RootComponent);R->RegisterComponent();FVector Scale(WW/NX/(2*Bounds.BoxExtent.X),HH/NY/(2*Bounds.BoxExtent.Y),.42);R->SetRelativeScale3D(Scale);R->SetRelativeLocation(FVector((X+(K+.5f)*W/NX)*1200/Grid.X-600,(Y+(J+.5f)*H/NY)*800/Grid.Y-400,0)-FVector(Bounds.Origin.X*Scale.X,Bounds.Origin.Y*Scale.Y,(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale.Z));}
  }
 }
 Nodes.Reset();LeafTransforms.Reset();LeafNodes.Reset();
 TArray<FVector> Vertices,Normals;TArray<int32> Triangles;TArray<FVector2D> UV,StateUV,RadiusUV;
 TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
 TArray<FVector> Centers;
 TArray<float> Radii;
 FRandomStream Random(34017);
 auto Cell=[&](FVector P){return FVector2D((P.X/1200+.5)*Grid.X,(P.Y/800+.5)*Grid.Y);};
 auto Clear=[&](FVector P,float Margin){for(int32 K=0;K<9;++K){double Ang=K*PI/4;FVector Q=P+(K<8?FVector(cos(Ang)*Margin,sin(Ang)*Margin,0):FVector::ZeroVector);auto C=Cell(Q);int32 X=FMath::FloorToInt(C.X),Y=FMath::FloorToInt(C.Y);if(X<3||Y<3||X>=Grid.X-3||Y>=Grid.Y-3||Obstacles[Y*Grid.X+X])return false;}return true;};
 struct FBranch{FVector P;float Angle,Radius;int32 Parent,Steps,Depth;float Distance,Birth;bool Routed=false;};
 TArray<FBranch> Queue;
 for(auto S:Seeds){
 const int32 SeedNodeEnd=Nodes.Num()+2048;
 Queue.Reset();Random.Initialize(34017+S.Id*971+ArtSeed);
 // A clearance-aware guide strand crosses reachable passages. GPU arrival remains authoritative.
 TArray<FVector> Route;
 int Occupied=0;for(uint32 O:Obstacles)Occupied+=O!=0;
 if(Occupied>Grid.X*Grid.Y*.025f){
  TArray<int32> PrevCell,Open;PrevCell.Init(-2,Grid.X*Grid.Y);int Start=S.Y*Grid.X+S.X;PrevCell[Start]=-1;Open.Add(Start);
  auto WorldCell=[&](int I){return FVector((I%Grid.X+.5)*1200/Grid.X-600,(I/Grid.X+.5)*800/Grid.Y-400,4);};
  int Goal=Start;float Best=MAX_flt;FVector Target(440,100,4);
  for(int Head=0;Head<Open.Num();++Head){int I=Open[Head],X=I%Grid.X,Y=I/Grid.X;float D=FVector::DistSquared2D(WorldCell(I),Target);if(D<Best){Best=D;Goal=I;}
   for(int DY=-1;DY<=1;++DY)for(int DX=-1;DX<=1;++DX){if(!DX&&!DY)continue;int NX=X+DX,NY=Y+DY;if(NX<3||NY<3||NX>=Grid.X-3||NY>=Grid.Y-3)continue;int N=NY*Grid.X+NX;
    if(PrevCell[N]!=-2||!Clear(WorldCell(N),Cinematic?10:5)||!Clear((WorldCell(I)+WorldCell(N))*.5,Cinematic?10:5))continue;
    if(DX&&DY&&(!Clear(WorldCell(Y*Grid.X+NX),Cinematic?10:5)||!Clear(WorldCell(NY*Grid.X+X),Cinematic?10:5)))continue;
    PrevCell[N]=I;Open.Add(N);}}
  for(int I=Goal;I>=0;I=PrevCell[I])Route.Insert(WorldCell(I),0);
  for(int Pass=0;Pass<4;++Pass)for(int I=1;I<Route.Num()-1;++I){auto P=(Route[I-1]+Route[I]*2+Route[I+1])*.25;if(Clear(P,Cinematic?10:5))Route[I]=P;}
  if(Route.Num()>1)Queue.Add({Route[0],0,2.7f,-1,Route.Num(),0,0,float(S.Pad)/60.f,true});
 }
 FVector SeedPosition((float(S.X)+.5)/Grid.X*1200-600,(float(S.Y)+.5)/Grid.Y*800-400,4);for(int K=0;K<5;++K)Queue.Add({SeedPosition,float(K*2*PI/5+S.Id*.8),(Cinematic?3.8f:2.3f),-1,84,0,0,float(S.Pad)/60.f});
 for(int32 B=0;B<Queue.Num()&&Nodes.Num()<SeedNodeEnd-128;++B)
 {
  auto Q=Queue[B];FVector P=Q.P;float Angle=Q.Angle,Dist=Q.Distance;int32 Prev=Q.Parent,PreviousRing=-1,PreviousTwin=-1;
  for(int32 J=0;J<Q.Steps&&Nodes.Num()<SeedNodeEnd;++J)
  {
   if(Q.Routed){if(J)Dist+=FVector::Dist2D(P,Route[J]);P=Route[J];auto D=Route[FMath::Min(J+1,Route.Num()-1)]-Route[FMath::Max(0,J-1)];Angle=FMath::Atan2(D.Y,D.X);}
   else if(J){float Desired=Angle+.07f*FMath::Sin(J*.19f+B*2.1f)+Random.FRandRange(-.09f,.09f);bool Found=false;for(int K=0;K<17;++K){float A=Desired+(K?((K%2?1:-1)*((K+1)/2)*.18f):0);FVector N=P+FVector(cos(A)*5,sin(A)*5,0);if(Clear(N,Cinematic?Q.Radius*1.9f+3:Q.Radius+2)){P=N;Angle=A;Found=true;break;}}if(!Found)break;Dist+=5;}
   if(!Clear(P,Cinematic?Q.Radius*1.9f+3:Q.Radius+2))break;
   // Stable vertical weave; each branch has a distinct phase. Ground clearance remains positive.
   P.Z=4+Q.Radius+((Q.Depth==0)?(7+6*FMath::Sin(J*.105f+B*1.9f)):2.0f*FMath::Sin(J*.16f+B));
   if(Cinematic)P.Z=Q.Radius+1+(18+16*FMath::Pow(FMath::Sin(B*.9f),2))*FMath::Pow(FMath::Sin(J*.065f),2);
   if(Q.Parent>=0&&J<7)P.Z=FMath::Lerp(Centers[Q.Parent].Z,float(P.Z),J/7.f);
   if(J==0&&Q.Parent>=0)P=Centers[Q.Parent];
   float R=Q.Radius*FMath::Pow(FMath::Max(.035f,1.f-float(J)/Q.Steps),.65f);
   if(J>8)for(int Old=0;Old<Centers.Num()-20;++Old){float D=FVector::Dist2D(P,Centers[Old]);float Sum=R+Radii[Old]+1;
    if(D<Sum+14&&P.Z<Centers[Old].Z+Sum&&P.Z>Centers[Old].Z-Sum){float Fade=FMath::Clamp((Sum+14-D)/14.f,0.f,1.f);P.Z=FMath::Max(P.Z,FMath::Lerp(float(P.Z),float(Centers[Old].Z)+Sum,Fade));}}
   auto C=Cell(P);int32 Id=Nodes.Num();Nodes.Add(FVector4f(C.X,C.Y,float(Prev),Q.Birth+Dist/130.f));Centers.Add(P);Radii.Add(R);
   FVector Direction(cos(Angle),sin(Angle),0),Side(-sin(Angle),cos(Angle),0);
   const int Sides=Cinematic?16:8;
   if(Cinematic&&Prev>=0){auto D=(P-Centers[Prev]).GetSafeNormal();if(!D.IsNearlyZero())Direction=D;}
   FVector UpAxis=Cinematic?FVector::CrossProduct(Direction,Side).GetSafeNormal():FVector::UpVector;
   int32 Ring=Vertices.Num();
   for(int K=0;K<=Sides;++K){float A=K*2*PI/Sides;FVector N=Side*cos(A)+UpAxis*sin(A);Vertices.Add(P+N*R);Normals.Add(N);UV.Add(FVector2D(float(K)/Sides,Dist/40.f));StateUV.Add(FVector2D((Id+.5f)/8192.f,.5f));RadiusUV.Add(FVector2D(R,0));Colors.Add(FLinearColor::White);Tangents.Add(FProcMeshTangent(Cinematic?(-Side*sin(A)+UpAxis*cos(A)):Direction,false));}
   if(PreviousRing>=0)for(int K=0;K<Sides;++K){Triangles.Append({PreviousRing+K,PreviousRing+K+1,Ring+K,PreviousRing+K+1,Ring+K+1,Ring+K});}
   if(Cinematic){
    const float Phase=Dist*.045f+Q.Birth+B*.8f;const float Offset=R*1.45f+1.2f;
    FVector TwinCenter=P+(Side*cos(Phase)+FVector::UpVector*sin(Phase))*Offset;int TwinRing=Vertices.Num();
    for(int K=0;K<=Sides;++K){float A=K*2*PI/Sides;FVector N=Side*cos(A)+UpAxis*sin(A);float TR=R*.36f;
     Vertices.Add(TwinCenter+N*TR);Normals.Add(N);UV.Add(FVector2D(float(K)/Sides,Dist/29.f));StateUV.Add(FVector2D((Id+.5f)/8192.f,.5f));RadiusUV.Add(FVector2D(TR,0));Colors.Add(FLinearColor(.3f,.65f,.35f));Tangents.Add(FProcMeshTangent(Cinematic?(-Side*sin(A)+UpAxis*cos(A)):Direction,false));}
    if(PreviousTwin>=0)for(int K=0;K<Sides;++K)Triangles.Append({PreviousTwin+K,PreviousTwin+K+1,TwinRing+K,PreviousTwin+K+1,TwinRing+K+1,TwinRing+K});PreviousTwin=TwinRing;
   }
   if(J>3&&J<Q.Steps-5&&J%(Cinematic?3:4)==0&&Clear(P,Cinematic?23:18)){float LeafScale=Cinematic?Random.FRandRange(.55f,.9f):Random.FRandRange(.55f,.95f)*(Q.Depth? .8f:1);float Yaw=FMath::RadiansToDegrees(Angle)+(J%8?70:-70);LeafTransforms.Add(FTransform(FRotator(Random.FRandRange(8,28),Yaw,Random.FRandRange(-22,22)),P,FVector(LeafScale)));LeafNodes.Add(Id);if(Cinematic&&J%2==0){LeafTransforms.Add(FTransform(FRotator(Random.FRandRange(20,48),Yaw+135,Random.FRandRange(-25,25)),P+Direction*2,FVector(LeafScale*.72f)));LeafNodes.Add(Id);}}
   if(Q.Depth==0&&(J==20||J==42||J==62)){Queue.Add({P,Angle+(J==42?-1.0f:1.1f),Q.Radius*.46f,Id,44,1,Dist,Q.Birth});}
   PreviousRing=Ring;Prev=Id;
  }
 }
 } // Each seed owns a stable subsequence: appending a seed preserves existing geometry.
 Vines->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UV,StateUV,RadiusUV,{},Colors,Tangents,false,false);
 if(StemMID)Vines->SetMaterial(0,StemMID);else if(StemMaterial)Vines->SetMaterial(0,StemMaterial);
 GenerateFoliage();
 UE_LOG(LogTemp,Display,TEXT("VINE_BUILD nodes=%d leaves=%d triangles=%d"),Nodes.Num(),LeafTransforms.Num(),Triangles.Num()/3);
}

void AVineGarden::GenerateFoliage()
{
 const bool Organized=ResolvedArt&&ResolvedArt->OrganizedFoliage;
 // A saved preview graph may still describe the previously selected assets.
 // Rebuild only when its mesh/material configuration actually changes.
 if(AssemblyGraph){bool Found=false,Matches=true;
  for(auto Node:AssemblyGraph->GetNodes())if(auto Settings=Cast<UPCGStaticMeshSpawnerSettings>(Node->GetSettings())){
   Found=true;
   if(Organized){
    auto Selector=Cast<UPCGMeshSelectorByAttribute>(Settings->MeshSelectorParameters);
    auto Packer=Cast<UPCGInstanceDataPackerByAttribute>(Settings->InstanceDataPackerParameters);
    Matches&=Selector&&Selector->AttributeName==TEXT("LeafMesh")&&Packer&&Packer->AttributeSelectors.Num()==2;
    if(Selector&&LeafMaterial)Matches&=Selector->TemplateDescriptor.OverrideMaterials.Num()==1&&Selector->TemplateDescriptor.OverrideMaterials[0]==TSoftObjectPtr<UMaterialInterface>(LeafMaterial);
    continue;
   }
   auto Selector=Cast<UPCGMeshSelectorWeighted>(Settings->MeshSelectorParameters);int I=0;
   if(!Selector){Matches=false;break;}
   for(auto Mesh:GetLeafMeshes())if(Mesh){
    if(!Selector->MeshEntries.IsValidIndex(I)){Matches=false;break;}
    auto &D=Selector->MeshEntries[I++].Descriptor;
    Matches&=D.StaticMesh==TSoftObjectPtr<UStaticMesh>(Mesh);
    for(int Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)if(LeafMaterial)Matches&=D.OverrideMaterials.IsValidIndex(Slot)&&D.OverrideMaterials[Slot]==TSoftObjectPtr<UMaterialInterface>(LeafMaterial);
   }
   Matches&=I==Selector->MeshEntries.Num();
  }
  if(!Found||!Matches){Foliage->SetGraph(nullptr);AssemblyGraph=nullptr;}
 }
 if(!AssemblyGraph)
 {
  AssemblyGraph=NewObject<UPCGGraph>(this,TEXT("VineLeafGraph"));
  UVinePointsSettings* PointSettings=nullptr;auto PointsNode=AssemblyGraph->AddNodeOfType(PointSettings);
  UPCGStaticMeshSpawnerSettings* SpawnSettings=nullptr;auto SpawnNode=AssemblyGraph->AddNodeOfType(SpawnSettings);
  if(Organized){
   SpawnSettings->SetMeshSelectorType(UPCGMeshSelectorByAttribute::StaticClass());
   auto Selector=CastChecked<UPCGMeshSelectorByAttribute>(SpawnSettings->MeshSelectorParameters);
   Selector->AttributeName=TEXT("LeafMesh");
   if(LeafMaterial)Selector->TemplateDescriptor.OverrideMaterials.Add(TSoftObjectPtr<UMaterialInterface>(LeafMaterial));
  }else{
   SpawnSettings->SetMeshSelectorType(UPCGMeshSelectorWeighted::StaticClass());auto Selector=CastChecked<UPCGMeshSelectorWeighted>(SpawnSettings->MeshSelectorParameters);
   for(auto Mesh:GetLeafMeshes())if(Mesh){FPCGMeshSelectorWeightedEntry E;E.Descriptor.StaticMesh=Mesh;E.Weight=1;if(LeafMaterial)for(int Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)E.Descriptor.OverrideMaterials.Add(TSoftObjectPtr<UMaterialInterface>(LeafMaterial));Selector->MeshEntries.Add(E);}
  }
  SpawnSettings->SetInstancePackerType(UPCGInstanceDataPackerByAttribute::StaticClass());auto Packer=CastChecked<UPCGInstanceDataPackerByAttribute>(SpawnSettings->InstanceDataPackerParameters);FPCGAttributePropertyInputSelector Attr;Attr.SetAttributeName(TEXT("StateIndex"));Packer->AttributeSelectors.Add(Attr);
  if(Organized){Attr.SetAttributeName(TEXT("LeafTint"));Packer->AttributeSelectors.Add(Attr);}
  AssemblyGraph->AddEdge(PointsNode,PCGPinConstants::DefaultOutputLabel,SpawnNode,PCGPinConstants::DefaultInputLabel);
  AssemblyGraph->AddEdge(SpawnNode,PCGPinConstants::DefaultOutputLabel,AssemblyGraph->GetOutputNode(),PCGPinConstants::DefaultOutputLabel);
 }
 Foliage->OnPCGGraphGeneratedExternal.AddUniqueDynamic(this,&AVineGarden::OnFoliageGenerated);
 Foliage->SetGraph(AssemblyGraph);Foliage->GenerateLocal(true);
}

bool AVineGarden::LoadSupportSurface()
{
 if(!SupportData)return false;
 if(!SupportData->LoadAtlas(SurfaceAtlas,SupportError)){UE_LOG(LogTemp,Error,TEXT("LIVING_SUPPORT_INVALID %s"),*SupportError);return false;}
 SurfaceGrowth=true;BuildSurfaceSupport();return true;
}

bool AVineGarden::RefreshArtDirection()
{
 TArray<FLivingVineGuide> NewGuides=LocalGuides;ArtDirectionError.Reset();
 if(LeafVariants.Num()>6 || LeafVariants.Contains(nullptr)){ArtDirectionError=TEXT("Leaf pool allows at most six additional valid meshes.");return false;}
 if(PlantDevelopment&&(!SupportData||!FMath::IsFinite(LeafUnfoldSeconds)||LeafUnfoldSeconds<.1f||LeafUnfoldSeconds>30||!FMath::IsFinite(LeafWindAmplitude)||LeafWindAmplitude<0||LeafWindAmplitude>.75f)){ArtDirectionError=TEXT("Development requires baked support, unfold duration0.1..30 seconds and wind0..0.75 local cm.");return false;}
 TArray<ALivingVineGuideVolume*> Volumes;if(UseSceneGuides&&GetWorld())for(TActorIterator<ALivingVineGuideVolume> It(GetWorld());It;++It)if(It->TargetField==this)Volumes.Add(*It);
 Volumes.Sort([](const ALivingVineGuideVolume& A,const ALivingVineGuideVolume& B){return A.GetPathName()<B.GetPathName();});
 for(auto V:Volumes){FLivingVineGuide G;if(!V->Resolve(*this,G,ArtDirectionError))return false;NewGuides.Add(G);}
 for(const auto& G:NewGuides)if(!G.Validate(ArtDirectionError))return false;
 if(!ArtPreset&&NewGuides.IsEmpty()){ActiveGuides.Reset();ResolvedArt=nullptr;return true;}
 if(!SupportData){ArtDirectionError=TEXT("Art presets and guides require baked static support data. Legacy studies retain their original generation.");return false;}
 auto* NewArt=ArtPreset?DuplicateObject<ULivingVineArtPreset>(ArtPreset,this):NewObject<ULivingVineArtPreset>(this);
 if(!NewArt->Validate(ArtDirectionError))return false;ResolvedArt=NewArt;ActiveGuides=MoveTemp(NewGuides);return true;
}

void AVineGarden::SetDevelopmentTime(float Time){if(!PlantDevelopment)return;if(StemMID)StemMID->SetScalarParameterValue(TEXT("SimulationTime"),Time);if(LeafMID)LeafMID->SetScalarParameterValue(TEXT("SimulationTime"),Time);}
