#include "LivingVinesSupportBaker.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "LivingVineSupportData.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "MeshDescription.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
ULivingVineSupportData *ULivingVinesSupportBaker::BakeStaticMesh(UStaticMesh *Mesh, float Spacing, bool Weld,
                                                                 const FString &Path, FString &Error)
{
    Error.Reset();
    if (!Mesh)
    {
        Error = TEXT("Select a Static Mesh first.");
        return nullptr;
    }
    if (!FPackageName::IsValidLongPackageName(Path) || FPackageName::DoesPackageExist(Path) ||
        FindObject<UObject>(nullptr, *(Path + TEXT(".") + FPackageName::GetLongPackageAssetName(Path))))
    {
        Error = TEXT("Choose a new writable long package path; existing assets are preserved.");
        return nullptr;
    }
    JFA::FSurfaceAtlas A;
    if (!BuildStaticMeshAtlas(Mesh, Spacing, Weld, A, Error)) return nullptr;
    UPackage *Package = CreatePackage(*Path);
    auto Data = NewObject<ULivingVineSupportData>(Package, *FPackageName::GetLongPackageAssetName(Path),
                                                  RF_Public | RF_Standalone);
    Data->SourceMesh = Mesh;
    Data->SourceMeshPath = Mesh->GetPathName();
    Data->RequestedEdgeLength = Spacing;
    Data->WeldedCoincidentVertices = Weld;
    Data->StoreAtlas(A);
    const FString Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    if (!UPackage::SavePackage(Package, Data, *Filename, Args)) {
        Error = TEXT("Support graph built, but saving the asset failed. Choose a writable Content path.");
        return nullptr;
    }
    FAssetRegistryModule::AssetCreated(Data);
    UE_LOG(LogTemp, Display, TEXT("LIVING_SUPPORT_BAKED asset=%s source=%s nodes=%d triangles=%d"), *Path,
           *Data->SourceMeshPath, A.ActiveNodes, A.MeshTriangles.Num());
    return Data;
}

bool ULivingVinesSupportBaker::BuildStaticMeshAtlas(UStaticMesh *Mesh, float Spacing, bool Weld,
                                                   JFA::FSurfaceAtlas &Atlas, FString &Error)
{
    Error.Reset();
    Atlas=JFA::FSurfaceAtlas();
    const FMeshDescription *MD = Mesh && Mesh->GetNumSourceModels() > 0 ? Mesh->GetMeshDescription(0) : nullptr;
    if (!MD)
    {
        Error = TEXT(
            "LOD0 MeshDescription is unavailable; use an imported static mesh or an editor-authored proxy.");
        return false;
    }
    TArray<FVector> P;
    TArray<FIntVector> T;
    TMap<int, int> Map;
    for (FVertexID V : MD->Vertices().GetElementIDs())
    {
        Map.Add(V.GetValue(), P.Add(FVector(MD->GetVertexPosition(V))));
    }
    const auto Normals=FStaticMeshConstAttributes(*MD).GetVertexInstanceNormals();
    int32 Reoriented=0;
    for (FTriangleID F : MD->Triangles().GetElementIDs())
    {
        auto V = MD->GetTriangleVertices(F);
        FIntVector Face(Map.FindChecked(V[0].GetValue()), Map.FindChecked(V[1].GetValue()), Map.FindChecked(V[2].GetValue()));
        FVector AuthoredNormal=FVector::ZeroVector;
        for(auto VI:MD->GetTriangleVertexInstances(F)) AuthoredNormal+=FVector(Normals[VI]);
        const FVector GeometricNormal=FVector::CrossProduct(P[Face.Y]-P[Face.X],P[Face.Z]-P[Face.X]);
        // UE imported render winding can oppose a right-handed geometric cross.
        // Our graph normal drives physical offsets, so it must point to the
        // authored visible side rather than bury shoots inside the support.
        if(FVector::DotProduct(GeometricNormal,AuthoredNormal)<0){Swap(Face.Y,Face.Z);++Reoriented;}
        T.Add(Face);
    }
    UE_LOG(LogTemp, Display,TEXT("LIVING_SUPPORT_NORMALS source=%s reoriented=%d total=%d"),*Mesh->GetPathName(),Reoriented,T.Num());
    return JFA::BuildTriangleSurface(P, T, Spacing, Weld, Atlas, Error, true);
}

UStaticMesh *ULivingVinesSupportBaker::CreateProxyMesh(const TArray<FVector> &P, const TArray<FIntVector> &T,
                                                       const FString &Path, FString &Error)
{
    JFA::FSurfaceAtlas Check;
    if (!JFA::BuildTriangleSurface(P, T, 1000, false, Check, Error))
        return nullptr;
    if (!FPackageName::IsValidLongPackageName(Path) || FPackageName::DoesPackageExist(Path) ||
        FindObject<UObject>(nullptr, *(Path + TEXT(".") + FPackageName::GetLongPackageAssetName(Path))))
    {
        Error = TEXT("Choose a new proxy package path.");
        return nullptr;
    }
    FMeshDescription MD;
    FStaticMeshAttributes A(MD);
    A.Register();
    auto VP = A.GetVertexPositions();
    auto VN = A.GetVertexInstanceNormals();
    auto VT = A.GetVertexInstanceTangents();
    auto VB = A.GetVertexInstanceBinormalSigns();
    auto UV = A.GetVertexInstanceUVs();
    UV.SetNumChannels(1);
    auto PG = MD.CreatePolygonGroup();
    A.GetPolygonGroupMaterialSlotNames()[PG] = TEXT("Support");
    TArray<FVertexID> IDs;
    for (FVector V : P)
    {
        auto Id = MD.CreateVertex();
        IDs.Add(Id);
        VP[Id] = FVector3f(V);
    }
    for (auto F : T)
    {
        FVector N = FVector::CrossProduct(P[F.Y] - P[F.X], P[F.Z] - P[F.X]).GetSafeNormal(),
                Tangent = (P[F.Y] - P[F.X]).GetSafeNormal();
        TArray<FVertexInstanceID> VI;
        for (int I : {F.X, F.Y, F.Z})
        {
            auto V = MD.CreateVertexInstance(IDs[I]);
            VI.Add(V);
            VN[V] = FVector3f(N);
            VT[V] = FVector3f(Tangent);
            VB[V] = 1;
            UV.Set(V, 0, FVector2f(P[I].X / 100, P[I].Z / 100));
        }
        MD.CreateTriangle(PG, VI);
    }
    auto Package = CreatePackage(*Path);
    auto Mesh = NewObject<UStaticMesh>(Package, *FPackageName::GetLongPackageAssetName(Path),
                                       RF_Public | RF_Standalone);
    Mesh->GetStaticMaterials().Add(
        FStaticMaterial(UMaterial::GetDefaultMaterial(MD_Surface), TEXT("Support")));
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bFastBuild = false;
    Params.bBuildSimpleCollision = false;
    Params.bAllowCpuAccess = false;
    if (!Mesh->BuildFromMeshDescriptions({&MD}, Params))
    {
        Error = TEXT("Proxy static mesh build failed.");
        return nullptr;
    }
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    const auto Filename =
        FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    if (!UPackage::SavePackage(Package, Mesh, *Filename, Args))
    {
        Error = TEXT("Proxy save failed.");
        return nullptr;
    }
    FAssetRegistryModule::AssetCreated(Mesh);
    Error.Reset();
    return Mesh;
}
