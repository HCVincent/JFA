#include "LivingVineSupportData.h"
void ULivingVineSupportData::StoreAtlas(const JFA::FSurfaceAtlas &A)
{
    ActiveNodes = A.ActiveNodes;
    CellSize = A.WorldUnitsPerCell;
    GridSize = A.Size;
    Positions.Reset();
    Normals.Reset();
    LinkTargets.Reset();
    LinkCosts.Reset();
    for (const auto &F : A.Frames)
    {
        Positions.Add(F.Position);
        Normals.Add(F.Normal);
    }
    for (const auto &L : A.Links)
    {
        LinkTargets.Add(L.Target);
        LinkCosts.Add(L.Cost);
    }
    MeshPositions = A.MeshPositions;
    MeshTriangles = A.MeshTriangles;
    TriangleCells = A.TriangleCells;
    NodeTriangles = A.NodeTriangles;
}
bool ULivingVineSupportData::LoadAtlas(JFA::FSurfaceAtlas &A, FString &Error) const
{
    A = JFA::FSurfaceAtlas();
    const int64 N = int64(GridSize.X) * GridSize.Y;
    auto Fail = [&]() {
        Error = TEXT("Invalid or incompatible support data; rebake in the editor.");
        A = JFA::FSurfaceAtlas();
        return false;
    };
    if (FormatVersion != 1 || ActiveNodes < 1 || ActiveNodes > 32768 || N < ActiveNodes || N > 32768 ||
        GridSize.X != 128 || GridSize.Y < 1 || Positions.Num() != N || Normals.Num() != N ||
        LinkTargets.Num() != N * 8 || LinkCosts.Num() != N * 8 || NodeTriangles.Num() != N ||
        !FMath::IsFinite(CellSize) || CellSize <= 0 || MeshTriangles.IsEmpty() ||
        TriangleCells.Num() != MeshTriangles.Num())
        return Fail();
    A.GenericMesh = true;
    A.ActiveNodes = ActiveNodes;
    A.Size = GridSize;
    A.WorldUnitsPerCell = CellSize;
    A.Frames.SetNum(N);
    A.Links.SetNum(N * 8);
    for (int I = 0; I < N; ++I)
    {
        if (Positions[I].ContainsNaN() || Normals[I].ContainsNaN() || !Normals[I].IsNormalized())
            return Fail();
        auto &F = A.Frames[I];
        F.Position = Positions[I];
        F.Normal = Normals[I];
        F.TangentU = FVector::CrossProduct(F.Normal, FMath::Abs(F.Normal.Z) < .9 ? FVector::UpVector
                                                                                 : FVector::ForwardVector)
                         .GetSafeNormal();
        F.TangentV = FVector::CrossProduct(F.Normal, F.TangentU).GetSafeNormal();
        for (int K = 0; K < 8; ++K)
        {
            int S = I * 8 + K, T = LinkTargets[S];
            float C = LinkCosts[S];
            if (T < -1 || T >= ActiveNodes || T == I || (I >= ActiveNodes && T >= 0) || !FMath::IsFinite(C) ||
                (T >= 0 && C <= 0))
                return Fail();
            A.Links[S] = {T, C};
        }
    }
    for (int I = 0; I < N; ++I)
        for (int K = 0; K < 8; ++K)
        {
            const auto L = A.Links[I * 8 + K];
            if (L.Target < 0)
                continue;
            bool Back = false;
            for (int J = 0; J < 8; ++J)
            {
                const auto B = A.Links[L.Target * 8 + J];
                Back |= B.Target == I && FMath::IsNearlyEqual(B.Cost, L.Cost);
            }
            if (!Back)
                return Fail();
        }
    for (FVector P : MeshPositions)
        if (P.ContainsNaN())
            return Fail();
    for (int I = 0; I < MeshTriangles.Num(); ++I)
    {
        auto T = MeshTriangles[I];
        if (!MeshPositions.IsValidIndex(T.X) || !MeshPositions.IsValidIndex(T.Y) ||
            !MeshPositions.IsValidIndex(T.Z) || TriangleCells[I] < 0 || TriangleCells[I] >= ActiveNodes ||
            FVector::CrossProduct(MeshPositions[T.Y] - MeshPositions[T.X],
                                  MeshPositions[T.Z] - MeshPositions[T.X])
                    .SizeSquared() < 1.e-12)
            return Fail();
    }
    for (int I = 0; I < ActiveNodes; ++I)
        if (!MeshTriangles.IsValidIndex(NodeTriangles[I].X) ||
            (NodeTriangles[I].Y >= 0 && !MeshTriangles.IsValidIndex(NodeTriangles[I].Y)))
            return Fail();
    A.MeshPositions = MeshPositions;
    A.MeshTriangles = MeshTriangles;
    A.TriangleCells = TriangleCells;
    A.NodeTriangles = NodeTriangles;
    Error.Reset();
    return true;
}
