#include "LivingVinesStaticBaker.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "LivingVineField.h"
#include "Materials/MaterialInterface.h"
#include "Math/Float16.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "PackedNormal.h"
#include "PhysicsEngine/BodySetup.h"
#include "ProceduralMeshComponent.h"
#include "RenderingThread.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "TextureResource.h"
#include "UObject/SavePackage.h"
#include "VineDevelopment.h"
namespace {
constexpr float Cut = .001f;
struct FVertex {
  FVector Position, Normal, Tangent;
  FVector2D UV;
  FVector2D Pose = FVector2D::ZeroVector, AxisXY = FVector2D::ZeroVector,
            AxisZHue = FVector2D::ZeroVector;
  FLinearColor Color = FLinearColor::White;
  float Life = 1;
  float Sign = 1;
};
FVertex Mix(const FVertex &A, const FVertex &B, float T) {
  FVertex V;
  V.Position = FMath::Lerp(A.Position, B.Position, T);
  V.Normal = FMath::Lerp(A.Normal, B.Normal, T).GetSafeNormal();
  V.Tangent = FMath::Lerp(A.Tangent, B.Tangent, T).GetSafeNormal();
  V.UV = FMath::Lerp(A.UV, B.UV, T);
  V.Pose = FMath::Lerp(A.Pose, B.Pose, T);
  V.Color = FMath::Lerp(A.Color, B.Color, T);
  V.Life = Cut;
  V.Sign = A.Sign;
  return V;
}
bool StaticMaterial(UMaterialInterface *M, FString &Error) {
  if (!M) {
    Error = TEXT("Choose both static materials.");
    return false;
  }
  TArray<FMaterialParameterInfo> Params;
  TArray<FGuid> IDs;
  M->GetAllTextureParameterInfo(Params, IDs);
  for (auto P : Params) {
    UTexture *T = nullptr;
    M->GetTextureParameterValue(P, T);
    if (P.Name == TEXT("PlantState") || Cast<UTextureRenderTarget2D>(T)) {
      Error = TEXT("Static materials must not reference PlantState or a "
                   "runtime render target.");
      return false;
    }
  }
  return true;
}
} // namespace
UStaticMesh *
ULivingVinesStaticBaker::BakeField(ALivingVineField *F, const FString &Path,
                                   bool Collision, UMaterialInterface *Stem,
                                   UMaterialInterface *Leaf,
                                   FLivingVineBakeInfo &Info, FString &Error) {
  Info = {};
  Error.Reset();
  if (!F || !F->SupportData || !F->PlantDevelopment) {
    Error = TEXT("Use a botanical field with baked support and "
                 "PlantDevelopment enabled.");
    return nullptr;
  }
  if (!FPackageName::IsValidLongPackageName(Path) ||
      IFileManager::Get().FileExists(*FPackageName::LongPackageNameToFilename(
          Path, FPackageName::GetAssetPackageExtension())) ||
      FPackageName::DoesPackageExist(Path) ||
      FindObject<UObject>(
          nullptr,
          *(Path + TEXT(".") + FPackageName::GetLongPackageAssetName(Path)))) {
    Error = TEXT("Choose a new asset path. Existing assets are preserved.");
    return nullptr;
  }
  if (!StaticMaterial(Stem, Error) || !StaticMaterial(Leaf, Error))
    return nullptr;
  // Baking is an explicit editor operation. Avoid returning a snapshot whose
  // first preview silently uses fallback materials.
  Stem->EnsureIsComplete();
  Leaf->EnsureIsComplete();
  const bool Live = F->HasSimulationState();
  if (Live && !F->IsSimulationPaused()) {
    Error = TEXT("Pause the source field before taking a live bake snapshot.");
    return nullptr;
  }
  if (F->GeneratedLeaves != F->LeafTransforms.Num()) {
    Error = TEXT("Wait for PCG leaf assembly to finish.");
    return nullptr;
  }
  TArray<FFloat16Color> States;
  FlushRenderingCommands();
  if (Live) {
    auto T = F->GetPlantStateTexture();
    if (!T ||
        !T->GameThread_GetRenderTargetResource()->ReadFloat16Pixels(States) ||
        States.Num() < F->Nodes.Num()) {
      Error = TEXT("GPU plant state readback failed.");
      return nullptr;
    }
  }
  auto State = [&](int I) {
    return Live ? (States.IsValidIndex(I) ? States[I].GetFloats()
                                          : FLinearColor::Black)
                : FLinearColor(1, 1, 0, 1);
  };
  Info.SimulationTime = Live ? F->GetSimulationTime() : 0;
  FMeshDescription MD;
  FStaticMeshAttributes Attr(MD);
  Attr.Register();
  auto Pos = Attr.GetVertexPositions();
  auto Norm = Attr.GetVertexInstanceNormals();
  auto Tan = Attr.GetVertexInstanceTangents();
  auto Sign = Attr.GetVertexInstanceBinormalSigns();
  auto Tex = Attr.GetVertexInstanceUVs();
  auto Col = Attr.GetVertexInstanceColors();
  Tex.SetNumChannels(4);
  auto SG = MD.CreatePolygonGroup(), LG = MD.CreatePolygonGroup();
  Attr.GetPolygonGroupMaterialSlotNames()[SG] = TEXT("Stem");
  Attr.GetPolygonGroupMaterialSlotNames()[LG] = TEXT("Leaf");
  int Total = 0;
  bool Budget = true;
  auto Triangle = [&](const FVertex &A, const FVertex &B, const FVertex &C,
                      FPolygonGroupID G) {
    if (G == SG &&
        FVector::CrossProduct(B.Position - A.Position, C.Position - A.Position)
                .SizeSquared() < 1.e-14)
      return;
    if (++Total > 2000000) {
      Budget = false;
      return;
    }
    TArray<FVertexInstanceID> VI;
    for (const auto &V : {A, B, C}) {
      auto P = MD.CreateVertex();
      Pos[P] = FVector3f(V.Position);
      auto I = MD.CreateVertexInstance(P);
      VI.Add(I);
      Norm[I] = FVector3f(V.Normal);
      Tan[I] = FVector3f(
          FVector::VectorPlaneProject(V.Tangent, V.Normal).GetSafeNormal());
      Sign[I] = V.Sign;
      Tex.Set(I, 0, FVector2f(V.UV));
      Tex.Set(I, 1, FVector2f(V.Pose));
      Tex.Set(I, 2, FVector2f(V.AxisXY));
      Tex.Set(I, 3, FVector2f(V.AxisZHue));
      Col[I] = FVector4f(V.Color.R, V.Color.G, V.Color.B, V.Color.A);
    }
    MD.CreateTriangle(G, VI);
    if (G == SG)
      ++Info.StemTriangles;
    else
      ++Info.LeafTriangles;
  };
  auto S = F->Vines->GetProcMeshSection(0);
  if (!S) {
    Error = TEXT("Generate the source field before baking.");
    return nullptr;
  }
  TArray<FVertex> V;
  V.Reserve(S->ProcVertexBuffer.Num());
  for (auto P : S->ProcVertexBuffer) {
    int I = LivingVinesDevelopment::DecodeStemStateIndex(P.UV1);
    auto St = State(I);
    FVertex A;
    A.Life = St.R;
    // New photo ivy uses the same age-driven stem maturation in both paths.
    // Legacy static materials ignore this channel.
    A.Pose = FVector2D(St.R, St.A);
    FVector RenderNormal =
        FVector(FPackedNormal(FVector3f(P.Normal)).ToFVector3f())
            .GetSafeNormal();
    A.Position = FVector(FVector3f(P.Position)) +
                 RenderNormal * FFloat16(P.UV2.X).GetFloat() *
                     (FMath::SmoothStep(0.f, 1.f, A.Life) - 1);
    A.Normal = RenderNormal;
    A.Tangent =
        FVector(FPackedNormal(FVector3f(P.Tangent.TangentX)).ToFVector3f())
            .GetSafeNormal();
    A.Sign = P.Tangent.bFlipTangentY ? -1 : 1;
    A.UV =
        FVector2D(FFloat16(P.UV0.X).GetFloat(), FFloat16(P.UV0.Y).GetFloat());
    V.Add(A);
  }
  for (int I = 0; I + 2 < S->ProcIndexBuffer.Num() && Budget; I += 3) {
    TArray<FVertex> Input = {V[S->ProcIndexBuffer[I]],
                             V[S->ProcIndexBuffer[I + 1]],
                             V[S->ProcIndexBuffer[I + 2]]},
                    Output;
    for (int K = 0; K < 3; ++K) {
      auto A = Input[K], B = Input[(K + 1) % 3];
      bool InA = A.Life >= Cut, InB = B.Life >= Cut;
      if (InA)
        Output.Add(A);
      if (InA != InB)
        Output.Add(Mix(A, B, (Cut - A.Life) / (B.Life - A.Life)));
    }
    for (int K = 1; K + 1 < Output.Num(); ++K)
      Triangle(Output[0], Output[K], Output[K + 1], SG);
  }
  TArray<UInstancedStaticMeshComponent *> Parts;
  F->GetComponents(Parts);
  const FTransform FT = F->GetActorTransform();
  for (auto C : Parts) {
    if (!Budget)
      break;
    auto Mesh = C->GetStaticMesh();
    if (!Mesh || !Mesh->GetRenderData() ||
        Mesh->GetRenderData()->LODResources.IsEmpty()) {
      Error = TEXT("Leaf source has no readable LOD0.");
      return nullptr;
    }
    auto &L = Mesh->GetRenderData()->LODResources[0];
    auto &VB = L.VertexBuffers;
    auto Index = L.IndexBuffer.GetArrayView();
    for (int J = 0; J < C->GetInstanceCount() && Budget; ++J) {
      int K = J * C->NumCustomDataFloats;
      if (!C->PerInstanceSMCustomData.IsValidIndex(K) ||
          C->NumCustomDataFloats < 1) {
        Error = TEXT("PCG leaf instance is missing its source node index.");
        return nullptr;
      }
      int Node = FMath::RoundToInt(C->PerInstanceSMCustomData[K]);
      if (!F->Nodes.IsValidIndex(Node)) {
        Error = TEXT("PCG leaf instance node index is invalid.");
        return nullptr;
      }
      auto St = State(Node);
      if (St.R < Cut)
        continue;
      FTransform T;
      if (!C->GetInstanceTransform(J, T, true)) {
        Error = TEXT("Leaf instance transform unavailable.");
        return nullptr;
      }
      const FVector Pivot = T.GetLocation();
      const float Phase = FVector::DotProduct(Pivot, FVector(.071, .053, .043));
      const float HueValue =
          FMath::Sin(
              float(FVector::DotProduct(Pivot, FVector(.037, .043, .031)))) *
          137.31f;
      float Hue = HueValue - FMath::FloorToFloat(HueValue);
      if(F->ResolvedArt&&F->ResolvedArt->OrganizedFoliage){
        if(C->NumCustomDataFloats<2||!C->PerInstanceSMCustomData.IsValidIndex(K+1)){
          Error=TEXT("Organized foliage is missing its stable tint for baking.");return nullptr;
        }
        Hue=C->PerInstanceSMCustomData[K+1];
      }
      TArray<FVertex> LV;
      LV.Reserve(VB.PositionVertexBuffer.GetNumVertices());
      for (uint32 I = 0; I < VB.PositionVertexBuffer.GetNumVertices(); ++I) {
        FVector P(VB.PositionVertexBuffer.VertexPosition(I)),
            N(VB.StaticMeshVertexBuffer.VertexTangentZ(I));
        FVector2D UV(VB.StaticMeshVertexBuffer.GetVertexUV(I, 0));
        FVertex A;
        auto Q = LivingVinesDevelopment::LeafPosition(
            P, UV, St.A, St.R, Info.SimulationTime, F->LeafWindAmplitude,
            Phase);
        A.Position = FT.InverseTransformPosition(T.TransformPosition(Q));
        // Preserve original vertex normals; the static pixel material applies
        // the live fold after interpolation, exactly as the source material
        // does.
        A.Normal =
            FT.InverseTransformVectorNoScale(T.TransformVectorNoScale(N));
        A.Tangent =
            FT
                .InverseTransformVectorNoScale(T.TransformVectorNoScale(
                    FVector(VB.StaticMeshVertexBuffer.VertexTangentX(I))))
                .GetSafeNormal();
        FVector Axis = FT.InverseTransformVectorNoScale(
                             T.TransformVectorNoScale(FVector::ForwardVector))
                           .GetSafeNormal();
        A.Pose = FVector2D(P.Y, St.A);
        A.AxisXY = FVector2D(Axis.X, Axis.Y);
        A.AxisZHue = FVector2D(Axis.Z, Hue);
        A.UV = UV;
        // StaticMesh builders serialize linear colors through sRGB bytes.
        // Maturity/hue are data channels consumed as normalized vertex bytes.
        A.Color = FLinearColor::FromSRGBColor(FColor(
            FMath::RoundToInt(FMath::Clamp(St.A, 0.f, 1.f) * 255),
            FMath::RoundToInt(FMath::Clamp(Hue, 0.f, 1.f) * 255), 0, 255));
        LV.Add(A);
      }
      for (auto Section : L.Sections)
        for (uint32 I = 0; I < Section.NumTriangles && Budget; ++I) {
          uint32 B = Section.FirstIndex + I * 3;
          Triangle(LV[Index[B]], LV[Index[B + 1]], LV[Index[B + 2]], LG);
        }
      ++Info.VisibleLeaves;
    }
  }
  if (!Budget) {
    Error = TEXT("Snapshot exceeds the 2,000,000 triangle bake budget. Bake "
                 "fields separately or reduce leaf density.");
    return nullptr;
  }
  if (Total == 0) {
    Error = TEXT("The current snapshot contains no visible plant geometry.");
    return nullptr;
  }
  auto Package = CreatePackage(*Path);
  auto Mesh = NewObject<UStaticMesh>(
      Package, *FPackageName::GetLongPackageAssetName(Path),
      RF_Public | RF_Standalone);
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Stem, TEXT("Stem")));
  Mesh->GetStaticMaterials().Add(FStaticMaterial(Leaf, TEXT("Leaf")));
  Mesh->bAllowCPUAccess = true;
  Mesh->SetNumSourceModels(1);
  auto &Settings = Mesh->GetSourceModel(0).BuildSettings;
  Settings.bRecomputeNormals = false;
  Settings.bRecomputeTangents = false;
  Settings.bRemoveDegenerates = false;
  Settings.bUseHighPrecisionTangentBasis = true;
  Settings.bUseFullPrecisionUVs = true;
  UStaticMesh::FBuildMeshDescriptionsParams BP;
  BP.bAllowCpuAccess = true;
  BP.bFastBuild = true;
  BP.PerLODOverrides.SetNum(1);
  BP.PerLODOverrides[0].bUseHighPrecisionTangentBasis = true;
  BP.PerLODOverrides[0].bUseFullPrecisionUVs = true;
  BP.bBuildSimpleCollision = Collision;
  if (!Mesh->BuildFromMeshDescriptions({&MD}, BP)) {
    Error = TEXT("Static plant mesh build failed.");
    return nullptr;
  }
  // Editor BuildFromMeshDescriptions does not implement bBuildSimpleCollision.
  Mesh->CreateBodySetup();
  auto Body = Mesh->GetBodySetup();
  Body->AggGeom.EmptyElements();
  Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
  if (Collision) {
    const auto Bounds = Mesh->GetBounds();
    FKBoxElem Box;
    Box.Center = Bounds.Origin;
    Box.X = Bounds.BoxExtent.X * 2;
    Box.Y = Bounds.BoxExtent.Y * 2;
    Box.Z = Bounds.BoxExtent.Z * 2;
    Body->AggGeom.BoxElems.Add(Box);
  }
  Body->InvalidatePhysicsData();
  Body->CreatePhysicsMeshes();
  FSavePackageArgs Args;
  Args.TopLevelFlags = RF_Public | RF_Standalone;
  auto File = FPackageName::LongPackageNameToFilename(
      Path, FPackageName::GetAssetPackageExtension());
  if (!UPackage::SavePackage(Package, Mesh, *File, Args)) {
    Error = TEXT("Static plant save failed.");
    return nullptr;
  }
  FAssetRegistryModule::AssetCreated(Mesh);
  return Mesh;
}
