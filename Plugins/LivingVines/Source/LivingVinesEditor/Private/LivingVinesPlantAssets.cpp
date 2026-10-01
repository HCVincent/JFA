#include "LivingVinesPlantAssets.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/StaticMesh.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LivingVineField.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
namespace {
bool NewPath(const FString &Path, FString &E) {
  if (!FPackageName::IsValidLongPackageName(Path) ||
      FPackageName::DoesPackageExist(Path) ||
      FindObject<UObject>(
          nullptr,
          *(Path + TEXT(".") + FPackageName::GetLongPackageAssetName(Path)))) {
    E = TEXT("Choose a new asset path. Existing assets are preserved.");
    return false;
  }
  return true;
}
bool Save(UObject *O, const FString &Path, FString &E) {
  FSavePackageArgs Args;
  Args.TopLevelFlags = RF_Public | RF_Standalone;
  auto File = FPackageName::LongPackageNameToFilename(
      Path, FPackageName::GetAssetPackageExtension());
  if (!UPackage::SavePackage(O->GetPackage(), O, *File, Args)) {
    E = TEXT("Asset save failed.");
    return false;
  }
  FAssetRegistryModule::AssetCreated(O);
  E.Reset();
  return true;
}
} // namespace
UStaticMesh *ULivingVinesPlantAssets::CreateLeaf(bool Lobed,
                                                 const FString &Path,
                                                 UMaterialInterface *Material,
                                                 FString &Error) {
  if (!Material || !NewPath(Path, Error))
    return nullptr;
  TArray<FVector> Points, Normals;
  TArray<FVector2D> Tex;
  TArray<FIntVector> Faces;
  const int L = 40, W = 10;
  for (int I = 0; I <= L; ++I) {
    double U = double(I) / L;
    double Half =
        U < .13 ? .13
                : 5.2 * FMath::Pow(
                            FMath::Max(.0001, FMath::Sin((U - .13) / .87 * PI)),
                            .7);
    if (Lobed && U >= .13)
      Half *=
          .8 + .25 * FMath::Cos((U - .13) * 7 * PI) + .06 * FMath::Sin(U * 67);
    for (int J = 0; J <= W; ++J) {
      double V = double(J) / W * 2 - 1;
      double X = U * 14, Y = V * Half;
      double Z = U < .13 ? 0
                         : (.8 * FMath::Sin(U * PI) * (1 - V * V) +
                            .35 * V * V * FMath::Sin(U * 9) +
                            .08 * FMath::Sin(U * 47 + V * 19));
      Points.Add(FVector(X, Y, Z));
      Tex.Add(FVector2D(U, (V + 1) * .5));
    }
  }
  for (int I = 0; I < L; ++I)
    for (int J = 0; J < W; ++J) {
      int A = I * (W + 1) + J, B = A + W + 1;
      Faces.Add(FIntVector(A, B, B + 1));
      Faces.Add(FIntVector(A, B + 1, A + 1));
    }
  Normals.Init(FVector::ZeroVector, Points.Num());
  for (auto T : Faces) {
    auto N = FVector::CrossProduct(Points[T.Y] - Points[T.X],
                                   Points[T.Z] - Points[T.X]);
    Normals[T.X] += N;
    Normals[T.Y] += N;
    Normals[T.Z] += N;
  }
  FMeshDescription MD;
  FStaticMeshAttributes Attr(MD);
  Attr.Register();
  auto VP = Attr.GetVertexPositions();
  auto VN = Attr.GetVertexInstanceNormals();
  auto VT = Attr.GetVertexInstanceTangents();
  auto VS = Attr.GetVertexInstanceBinormalSigns();
  auto UV = Attr.GetVertexInstanceUVs();
  UV.SetNumChannels(1);
  auto PG = MD.CreatePolygonGroup();
  Attr.GetPolygonGroupMaterialSlotNames()[PG] = TEXT("Leaf");
  TArray<FVertexID> IDs;
  for (auto P : Points) {
    auto ID = MD.CreateVertex();
    IDs.Add(ID);
    VP[ID] = FVector3f(P);
  }
  for (auto T : Faces) {
    TArray<FVertexInstanceID> VI;
    for (int I : {T.X, T.Y, T.Z}) {
      auto V = MD.CreateVertexInstance(IDs[I]);
      VI.Add(V);
      auto N = Normals[I].GetSafeNormal();
      VN[V] = FVector3f(N);
      VT[V] = FVector3f(FVector::VectorPlaneProject(FVector::ForwardVector, N)
                            .GetSafeNormal());
      VS[V] = 1;
      UV.Set(V, 0, FVector2f(Tex[I]));
    }
    MD.CreateTriangle(PG, VI);
  }
  auto Package = CreatePackage(*Path);
  auto Mesh = NewObject<UStaticMesh>(
      Package, *FPackageName::GetLongPackageAssetName(Path),
      RF_Public | RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Leaf")));
  UStaticMesh::FBuildMeshDescriptionsParams Params;
  Params.bAllowCpuAccess = true;
  if (!Mesh->BuildFromMeshDescriptions({&MD}, Params)) {
    Error = TEXT("Leaf build failed.");
    return nullptr;
  }
  if (!Save(Mesh, Path, Error))
    return nullptr;
  return Mesh;
}
bool ULivingVinesPlantAssets::CreateCinematicBlueprint(FString &Error) {
  const FString Path = TEXT("/LivingVines/Blueprints/BP_LivingVineCinematic");
  if (FPackageName::DoesPackageExist(Path)) {
    Error.Reset();
    return true;
  }
  if (!NewPath(Path, Error))
    return false;
  auto Parent = LoadClass<ALivingVineField>(
      nullptr,
      TEXT("/LivingVines/Blueprints/BP_LivingVineField.BP_LivingVineField_C"));
  if (!Parent) {
    Error = TEXT("Create the base example Blueprint first.");
    return false;
  }
  auto Package = CreatePackage(*Path);
  auto BP = FKismetEditorUtilities::CreateBlueprint(
      Parent, Package, *FPackageName::GetLongPackageAssetName(Path),
      BPTYPE_Normal, UBlueprint::StaticClass(),
      UBlueprintGeneratedClass::StaticClass());
  if (!BP) {
    Error = TEXT("Blueprint creation failed.");
    return false;
  }
  FKismetEditorUtilities::CompileBlueprint(BP);
  return Save(BP, Path, Error);
}

void ULivingVinesPlantAssets::ResetMaterialGraph(UMaterial *M) {
  if (!M)
    return;
  M->Modify();
  auto D = M->GetEditorOnlyData();
  D->BaseColor.Expression = nullptr;
  D->Metallic.Expression = nullptr;
  D->Specular.Expression = nullptr;
  D->Roughness.Expression = nullptr;
  D->Anisotropy.Expression = nullptr;
  D->Normal.Expression = nullptr;
  D->Tangent.Expression = nullptr;
  D->EmissiveColor.Expression = nullptr;
  D->Opacity.Expression = nullptr;
  D->OpacityMask.Expression = nullptr;
  D->WorldPositionOffset.Expression = nullptr;
  D->Displacement.Expression = nullptr;
  D->SubsurfaceColor.Expression = nullptr;
  D->ClearCoat.Expression = nullptr;
  D->ClearCoatRoughness.Expression = nullptr;
  D->AmbientOcclusion.Expression = nullptr;
  D->Refraction.Expression = nullptr;
  D->MaterialAttributes.Expression = nullptr;
  D->PixelDepthOffset.Expression = nullptr;
  D->FrontMaterial.Expression = nullptr;
  for (auto &U : D->CustomizedUVs)
    U.Expression = nullptr;
  M->GetExpressionCollection().Empty();
  M->MaterialGraph = nullptr;
}

UStaticMesh *ULivingVinesPlantAssets::CreateArtMesh(
    const TArray<FVector> &Points, const TArray<FIntVector> &Faces,
    const TArray<FVector2D> &Tex, UMaterialInterface *Material,
    const FString &Path, FString &Error) {
  if (!Material || Points.Num() != Tex.Num() || Points.Num() < 3 ||
      Faces.IsEmpty() || Points.Num() > 100000 || Faces.Num() > 200000 ||
      !NewPath(Path, Error)) {
    if (Error.IsEmpty())
      Error = TEXT("Invalid or over-budget art mesh input.");
    return nullptr;
  }
  for (auto P : Points)
    if (P.ContainsNaN()) {
      Error = TEXT("Nonfinite art mesh position.");
      return nullptr;
    }
  for (auto U : Tex)
    if (U.ContainsNaN()) {
      Error = TEXT("Nonfinite art mesh UV.");
      return nullptr;
    }
  TArray<FVector> Normals;
  Normals.Init(FVector::ZeroVector, Points.Num());
  for (auto T : Faces) {
    if (T.X < 0 || T.Y < 0 || T.Z < 0 || T.X >= Points.Num() ||
        T.Y >= Points.Num() || T.Z >= Points.Num()) {
      Error = TEXT("Invalid art mesh triangle.");
      return nullptr;
    }
    auto N = FVector::CrossProduct(Points[T.Y] - Points[T.X],
                                   Points[T.Z] - Points[T.X]);
    if (N.SizeSquared() < 1.e-10) {
      Error = TEXT("Degenerate art mesh triangle.");
      return nullptr;
    }
    Normals[T.X] += N;
    Normals[T.Y] += N;
    Normals[T.Z] += N;
  }
  FMeshDescription MD;
  FStaticMeshAttributes Attr(MD);
  Attr.Register();
  auto VP = Attr.GetVertexPositions();
  auto VN = Attr.GetVertexInstanceNormals();
  auto VT = Attr.GetVertexInstanceTangents();
  auto VS = Attr.GetVertexInstanceBinormalSigns();
  auto UV = Attr.GetVertexInstanceUVs();
  UV.SetNumChannels(1);
  auto PG = MD.CreatePolygonGroup();
  Attr.GetPolygonGroupMaterialSlotNames()[PG] = TEXT("Surface");
  TArray<FVertexID> IDs;
  for (auto P : Points) {
    auto ID = MD.CreateVertex();
    IDs.Add(ID);
    VP[ID] = FVector3f(P);
  }
  for (auto T : Faces) {
    TArray<FVertexInstanceID> VI;
    FVector E1 = Points[T.Y] - Points[T.X], E2 = Points[T.Z] - Points[T.X];
    FVector2D U1 = Tex[T.Y] - Tex[T.X], U2 = Tex[T.Z] - Tex[T.X];
    double Det = U1.X * U2.Y - U1.Y * U2.X;
    FVector Tan = FMath::Abs(Det) > 1.e-8 ? (E1 * U2.Y - E2 * U1.Y) / Det : E1;
    for (int I : {T.X, T.Y, T.Z}) {
      auto V = MD.CreateVertexInstance(IDs[I]);
      VI.Add(V);
      auto N = Normals[I].GetSafeNormal();
      VN[V] = FVector3f(N);
      VT[V] = FVector3f(FVector::VectorPlaneProject(Tan, N).GetSafeNormal());
      VS[V] = Det < 0 ? -1 : 1;
      UV.Set(V, 0, FVector2f(Tex[I]));
    }
    MD.CreateTriangle(PG, VI);
  }
  auto Package = CreatePackage(*Path);
  auto Mesh = NewObject<UStaticMesh>(
      Package, *FPackageName::GetLongPackageAssetName(Path),
      RF_Public | RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Surface")));
  UStaticMesh::FBuildMeshDescriptionsParams Params;
  Params.bAllowCpuAccess = true;
  if (!Mesh->BuildFromMeshDescriptions({&MD}, Params)) {
    Error = TEXT("Art mesh build failed.");
    return nullptr;
  }
  if (!Save(Mesh, Path, Error))
    return nullptr;
  return Mesh;
}

UStaticMesh *ULivingVinesPlantAssets::CreateIvyLeaf(bool Young, const FString &Path,
    UMaterialInterface *Material, FString &Error) {
  if (!Material || !NewPath(Path, Error)) return nullptr;
  TArray<FMeshDescription> Descriptions; Descriptions.SetNum(3);
  const int Lengths[]={28,16,8}, Widths[]={8,4,2}, PetioleSides[]={6,5,4};
  for(int LOD=0;LOD<3;++LOD) {
    TArray<FVector> P; TArray<FVector2D> Tex; TArray<FIntVector> Faces;
    const int L=Lengths[LOD],W=Widths[LOD];
    const double BladeLength=Young?11.5:15.5,Stem=BladeLength*4.5/15.5;
    // Cross sections sampled from the inspected top-center 4K A32 ivy atlas leaf.
    // UVs follow physical coordinates; veins do not stretch at the lobes.
    const double Top[]={1748,1682,1322,1298,1275,1255,1235,1220,1203,1185,1170,1171,1191,1211,1230,1258,1383,1397,1404,1415,1427,1442,1457,1474,1494,1515,1536,1551,1566};
    const double Bottom[]={1770,1851,1867,1872,1880,1893,1910,1923,1936,1950,1965,1979,1992,2005,2017,1902,1755,1743,1734,1720,1706,1692,1678,1662,1642,1621,1603,1591,1568};
    const double Unit=BladeLength/697.;
    for(int I=0;I<=L;++I) {
      double U=double(I)/L,K=U*28;int A=FMath::Min(27,int(K));
      // Envelope the photographed lobes between samples. The alpha outline
      // trims the margin; polygon chords must not cut rounded leaf edges.
      const int Span=FMath::CeilToInt(28./L);
      double Low=DBL_MAX,High=-DBL_MAX;
      for(int Sample=FMath::Max(0,A-Span);Sample<=FMath::Min(28,A+1+Span);++Sample){Low=FMath::Min(Low,Top[Sample]);High=FMath::Max(High,Bottom[Sample]);}
      Low-=16;High+=16;
      for(int J=0;J<=W;++J) {
        double V=double(J)/W,PixelY=FMath::Lerp(Low,High,V);
        double X=Stem+(-196+893*U)*Unit,Y=(PixelY-1575)*Unit;
        double Z=.10+.45*FMath::Sin(U*PI)*(1-FMath::Square(V*2-1))+.14*FMath::Sin(U*8.2)*FMath::Square(V*2-1);
        P.Add(FVector(X,Y,Z));
        Tex.Add(FVector2D(X/(Stem+BladeLength),.5+Y/(2*BladeLength)));
      }
    }
    for(int I=0;I<L;++I)for(int J=0;J<W;++J) {
      int A=I*(W+1)+J,B=A+W+1;
      Faces.Add(FIntVector(A,B,B+1));Faces.Add(FIntVector(A,B+1,A+1));
    }
    const int Base=P.Num(),Sides=PetioleSides[LOD],Rings=LOD==0?5:3;
    for(int I=0;I<=Rings;++I)for(int K=0;K<=Sides;++K) {
      double T=double(I)/Rings,A=2*PI*K/Sides,R=.13*(1-.25*T);
      P.Add(FVector(Stem*T,R*FMath::Cos(A),.45*T*T+R*FMath::Sin(A)));
      Tex.Add(FVector2D(Stem*T/(Stem+BladeLength),-1));
    }
    for(int I=0;I<Rings;++I)for(int K=0;K<Sides;++K) {
      int A=Base+I*(Sides+1)+K,B=A+Sides+1;
      Faces.Add(FIntVector(A,A+1,B));Faces.Add(FIntVector(A+1,B+1,B));
    }
    TArray<FVector> Normals;Normals.Init(FVector::ZeroVector,P.Num());
    for(auto F:Faces){auto N=FVector::CrossProduct(P[F.Y]-P[F.X],P[F.Z]-P[F.X]);Normals[F.X]+=N;Normals[F.Y]+=N;Normals[F.Z]+=N;}
    auto &MD=Descriptions[LOD];FStaticMeshAttributes Attr(MD);Attr.Register();
    auto Pos=Attr.GetVertexPositions();auto Nrm=Attr.GetVertexInstanceNormals();auto Tan=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();auto UV=Attr.GetVertexInstanceUVs();UV.SetNumChannels(1);
    auto PG=MD.CreatePolygonGroup();Attr.GetPolygonGroupMaterialSlotNames()[PG]=TEXT("Leaf");
    TArray<FVertexID> IDs;for(auto V:P){auto ID=MD.CreateVertex();IDs.Add(ID);Pos[ID]=FVector3f(V);}
    for(auto F:Faces){TArray<FVertexInstanceID> VI;for(int I:{F.X,F.Y,F.Z}) {
      auto V=MD.CreateVertexInstance(IDs[I]);VI.Add(V);auto N=Normals[I].GetSafeNormal();
      Nrm[V]=FVector3f(N);Tan[V]=FVector3f(FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal());
      Signs[V]=1;UV.Set(V,0,FVector2f(Tex[I]));
    } MD.CreateTriangle(PG,VI);}
  }
  auto Package=CreatePackage(*Path);
  auto Mesh=NewObject<UStaticMesh>(Package,*FPackageName::GetLongPackageAssetName(Path),RF_Public|RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Leaf")));
  UStaticMesh::FBuildMeshDescriptionsParams Params;Params.bAllowCpuAccess=true;
  if(!Mesh->BuildFromMeshDescriptions({&Descriptions[0],&Descriptions[1],&Descriptions[2]},Params)){Error=TEXT("Ivy LOD build failed.");return nullptr;}
  Mesh->SetAutoComputeLODScreenSize(false);
  const float Screens[]={1.f,.06f,.014f};for(int I=0;I<3;++I)Mesh->GetSourceModel(I).ScreenSize.Default=Screens[I];
  Mesh->Build(false);
  return Save(Mesh,Path,Error)?Mesh:nullptr;
}

UStaticMesh *ULivingVinesPlantAssets::CreateCanopyLeaf(int32 Variant,FVector2D AtlasBase,
    float TipY,float MinY,float MaxY,const TArray<FVector2D>& Sections,float BladeLength,
    const FString& Path,UMaterialInterface* Material,FString& Error,bool Sculpted) {
  if(!Material || !NewPath(Path,Error))return nullptr;
  if(Variant<0 || Variant>7 || Sections.Num()<8 || Sections.Num()>256 ||
     AtlasBase.ContainsNaN() || !FMath::IsFinite(TipY) || !FMath::IsFinite(MinY) ||
     !FMath::IsFinite(MaxY) || !FMath::IsFinite(BladeLength) || MaxY<=MinY ||
     AtlasBase.Y-TipY<20 || BladeLength<2 || BladeLength>30){Error=TEXT("Invalid leaf atlas profile.");return nullptr;}
  for(auto S:Sections)if(S.ContainsNaN()||S.X>=S.Y){Error=TEXT("Invalid leaf cross section.");return nullptr;}
  TArray<FMeshDescription> Descriptions;Descriptions.SetNum(3);
  const int Lengths[]={28,16,8},Widths[]={8,4,2};
  const double Pixels=AtlasBase.Y-TipY,Unit=BladeLength/Pixels,Stem=BladeLength*.24;
  for(int LOD=0;LOD<3;++LOD){
    const int L=Lengths[LOD],W=Widths[LOD];TArray<FVector>P;TArray<FVector2D>Tex;TArray<FIntVector>Faces;
    for(int I=0;I<=L;++I){
      const double U=double(I)/L,Row=(1-U)*(Sections.Num()-1);
      const int Center=FMath::RoundToInt(Row),Span=FMath::CeilToInt(double(Sections.Num())/L);
      double Lo=DBL_MAX,Hi=-DBL_MAX;
      for(int K=FMath::Max(0,Center-Span);K<=FMath::Min(Sections.Num()-1,Center+Span);++K){Lo=FMath::Min(Lo,Sections[K].X);Hi=FMath::Max(Hi,Sections[K].Y);}
      const double PixelY=FMath::Lerp(double(MaxY),double(MinY),U);
      for(int J=0;J<=W;++J){
        const double PixelX=FMath::Lerp(Lo,Hi,double(J)/W),X=Stem+(AtlasBase.Y-PixelY)*Unit,Y=(PixelX-AtlasBase.X)*Unit;
        const double V=Y/BladeLength,T=(X-Stem)/BladeLength;
        double Z=.15+(.25+.04*Variant)*FMath::Sin(T*PI)+.36*V*V+(Variant%2?-.22:.18)*V*T;
        if(Sculpted){
          const double Uc=FMath::Clamp(T,0.,1.),Arch=FMath::Sin(Uc*PI);
          const double Droop[]={.065,.018,.04,.085,.012,-.035};
          // Distinct arched, cupped, twisted and pendant families share the photographed atlas.
          // Deformation is zero at the petiole join and does not stretch its UV footprint.
          Z=.15+BladeLength*(.035*Arch-Droop[Variant%6]*Uc*Uc*Uc+
             (Variant==5?.22:.055)*FMath::Abs(V)*Arch+
             (Variant%2?-.065:.045)*V*Arch+.02*FMath::Sin(Uc*7+Variant)*V*V*Arch);
        }
        P.Add(FVector(X,Y,Z));Tex.Add(FVector2D(X/(Stem+BladeLength),Variant*2+.5+Y/(2*BladeLength)));
      }
    }
    for(int I=0;I<L;++I)for(int J=0;J<W;++J){int A=I*(W+1)+J,B=A+W+1;Faces.Add(FIntVector(A,B,B+1));Faces.Add(FIntVector(A,B+1,A+1));}
    const int Base=P.Num(),Sides=LOD?4:6,Rings=LOD?3:5;
    for(int I=0;I<=Rings;++I)for(int K=0;K<=Sides;++K){double T=double(I)/Rings,A=2*PI*K/Sides,R=.085*(1-.45*T);
      P.Add(FVector(Stem*T,R*FMath::Cos(A),.15*T*T+R*FMath::Sin(A)));Tex.Add(FVector2D(Stem*T/(Stem+BladeLength),-1));}
    for(int I=0;I<Rings;++I)for(int K=0;K<Sides;++K){int A=Base+I*(Sides+1)+K,B=A+Sides+1;Faces.Add(FIntVector(A,A+1,B));Faces.Add(FIntVector(A+1,B+1,B));}
    TArray<FVector> Normals;Normals.Init(FVector::ZeroVector,P.Num());for(auto F:Faces){auto N=FVector::CrossProduct(P[F.Y]-P[F.X],P[F.Z]-P[F.X]);for(int I:{F.X,F.Y,F.Z})Normals[I]+=N;}
    auto& MD=Descriptions[LOD];FStaticMeshAttributes Attr(MD);Attr.Register();auto Pos=Attr.GetVertexPositions();auto Nrm=Attr.GetVertexInstanceNormals();auto Tan=Attr.GetVertexInstanceTangents();auto Sign=Attr.GetVertexInstanceBinormalSigns();auto UV=Attr.GetVertexInstanceUVs();UV.SetNumChannels(1);
    auto PG=MD.CreatePolygonGroup();Attr.GetPolygonGroupMaterialSlotNames()[PG]=TEXT("Leaf");TArray<FVertexID> IDs;
    for(auto V:P){auto ID=MD.CreateVertex();IDs.Add(ID);Pos[ID]=FVector3f(V);}
    for(auto F:Faces){TArray<FVertexInstanceID> VI;for(int I:{F.X,F.Y,F.Z}){auto V=MD.CreateVertexInstance(IDs[I]);VI.Add(V);auto N=Normals[I].GetSafeNormal();Nrm[V]=FVector3f(N);Tan[V]=FVector3f(FVector::VectorPlaneProject(FVector::ForwardVector,N).GetSafeNormal());Sign[V]=1;UV.Set(V,0,FVector2f(Tex[I]));}MD.CreateTriangle(PG,VI);}
  }
  auto Package=CreatePackage(*Path);auto Mesh=NewObject<UStaticMesh>(Package,*FPackageName::GetLongPackageAssetName(Path),RF_Public|RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Material,TEXT("Leaf")));UStaticMesh::FBuildMeshDescriptionsParams Params;Params.bAllowCpuAccess=true;
  if(!Mesh->BuildFromMeshDescriptions({&Descriptions[0],&Descriptions[1],&Descriptions[2]},Params)){Error=TEXT("Canopy leaf build failed.");return nullptr;}
  Mesh->SetAutoComputeLODScreenSize(false);const float Screens[]={1,.055f,.012f};for(int I=0;I<3;++I){Mesh->GetSourceModel(I).ScreenSize.Default=Screens[I];Mesh->GetSourceModel(I).BuildSettings.bUseFullPrecisionUVs=true;}
  Mesh->Build(false);return Save(Mesh,Path,Error)?Mesh:nullptr;
}
