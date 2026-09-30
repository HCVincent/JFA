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
