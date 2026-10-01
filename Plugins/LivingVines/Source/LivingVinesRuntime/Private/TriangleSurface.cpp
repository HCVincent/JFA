#include "JFASurface.h"
namespace JFA
{
namespace
{
uint64 EdgeKey(int A, int B)
{
    return (uint64(uint32(FMath::Min(A, B))) << 32) | uint32(FMath::Max(A, B));
}
FSurfaceFrame FrameAt(FVector P, FVector N)
{
    FSurfaceFrame F;
    F.Position = P;
    F.Normal = N;
    F.TangentU = FVector::CrossProduct(N, FMath::Abs(N.Z) < .9 ? FVector::UpVector : FVector::ForwardVector)
                     .GetSafeNormal();
    F.TangentV = FVector::CrossProduct(N, F.TangentU).GetSafeNormal();
    return F;
}
} // namespace
bool BuildTriangleSurface(TConstArrayView<FVector> Input, TConstArrayView<FIntVector> Faces, float Spacing,
                          bool Weld, FSurfaceAtlas &Out, FString &Error, bool AdaptiveRefinement)
{
    Out = FSurfaceAtlas();
    auto Fail = [&](const TCHAR *Message) {
        Error = Message;
        return false;
    };
    if (Input.IsEmpty() || Faces.IsEmpty() || Faces.Num() > 32768 || !FMath::IsFinite(Spacing) ||
        Spacing < 1 || Spacing > 1000)
        return Fail(TEXT(
            "Require nonempty triangle mesh and edge length 1..1000 cm (maximum 32768 source triangles)."));
    TArray<FVector> P;
    TArray<int> Remap;
    TMap<FIntVector, int> WeldMap;
    for (FVector V : Input)
    {
        if (V.ContainsNaN() || V.GetAbsMax() > 100000)
            return Fail(TEXT("Invalid mesh coordinates or extent above 100000 cm."));
        int Id = P.Num();
        if (Weld)
        {
            FIntVector Key(FMath::RoundToInt(V.X * 1000), FMath::RoundToInt(V.Y * 1000),
                           FMath::RoundToInt(V.Z * 1000));
            if (int *Found = WeldMap.Find(Key))
                Id = *Found;
            else
            {
                WeldMap.Add(Key, Id);
                P.Add(V);
            }
        }
        else
            P.Add(V);
        Remap.Add(Id);
    }
    TArray<FIntVector> T;
    double Longest = 0;
    struct FEdge
    {
        int A, B, Face, Other = -1;
    };
    TMap<uint64, FEdge> SourceEdges;
    for (int I = 0; I < Faces.Num(); ++I)
    {
        auto F = Faces[I];
        if (!Remap.IsValidIndex(F.X) || !Remap.IsValidIndex(F.Y) || !Remap.IsValidIndex(F.Z))
            return Fail(TEXT("Triangle vertex index outside source mesh."));
        F = FIntVector(Remap[F.X], Remap[F.Y], Remap[F.Z]);
        if (F.X == F.Y || F.Y == F.Z || F.Z == F.X ||
            FVector::CrossProduct(P[F.Y] - P[F.X], P[F.Z] - P[F.X]).SizeSquared() < 1.e-12)
            return Fail(TEXT("Degenerate triangle after optional seam welding; repair the proxy."));
        int V[3] = {F.X, F.Y, F.Z};
        for (int K = 0; K < 3; ++K)
        {
            int A = V[K], B = V[(K + 1) % 3];
            Longest = FMath::Max(Longest, FVector::Distance(P[A], P[B]));
            uint64 Key = EdgeKey(A, B);
            if (auto E = SourceEdges.Find(Key))
            {
                if (E->Other >= 0 || E->A != B || E->B != A)
                    return Fail(TEXT("Non-manifold or inconsistent triangle winding at a shared edge; repair "
                                     "mesh or disable seam welding."));
                E->Other = I;
            }
            else
                SourceEdges.Add(Key, {A, B, I});
        }
        T.Add(F);
    }
    if(AdaptiveRefinement)
    {
        // Mark shared edges, not individual faces: both incident triangles use
        // the same midpoint, including across differently sized source faces.
        // Small source details remain intact instead of being multiplied by the
        // refinement level required by a distant long edge.
        for(int Pass=0;;++Pass)
        {
            TMap<uint64,int> Midpoints;
            for(auto F:T)
            {
                const int V[3]={F.X,F.Y,F.Z};
                for(int K=0;K<3;++K)
                {
                    const int X=V[K],Y=V[(K+1)%3];const uint64 Key=EdgeKey(X,Y);
                    if(FVector::DistSquared(P[X],P[Y])>double(Spacing)*Spacing && !Midpoints.Contains(Key))
                    {const FVector Mid=(P[X]+P[Y])*.5;Midpoints.Add(Key,P.Add(Mid));}
                }
            }
            if(Midpoints.IsEmpty())break;
            if(Pass>=24)return Fail(TEXT("Adaptive support refinement did not converge; repair the proxy."));
            TArray<FIntVector> Next;
            auto Mid=[&](int X,int Y){const int* Id=Midpoints.Find(EdgeKey(X,Y));return Id?*Id:INDEX_NONE;};
            for(auto F:T)
            {
                int V[3]={F.X,F.Y,F.Z};int M[3]={Mid(V[0],V[1]),Mid(V[1],V[2]),Mid(V[2],V[0])};
                const int Count=int(M[0]>=0)+int(M[1]>=0)+int(M[2]>=0);
                if(Count==0)Next.Add(F);
                else if(Count==3)Next.Append({FIntVector(V[0],M[0],M[2]),FIntVector(M[0],V[1],M[1]),FIntVector(M[2],M[1],V[2]),FIntVector(M[0],M[1],M[2])});
                else
                {
                    int R=0;
                    while(Count==1 ? M[R]<0 : !(M[R]>=0&&M[(R+1)%3]>=0))++R;
                    const int X=V[R],Y=V[(R+1)%3],Z=V[(R+2)%3],XY=M[R];
                    if(Count==1)Next.Append({FIntVector(X,XY,Z),FIntVector(XY,Y,Z)});
                    else
                    {
                        const int YZ=M[(R+1)%3];Next.Add(FIntVector(XY,Y,YZ));
                        // Split the remaining quad along its shorter diagonal.
                        if(FVector::DistSquared(P[X],P[YZ])<=FVector::DistSquared(P[XY],P[Z]))
                            Next.Append({FIntVector(X,XY,YZ),FIntVector(X,YZ,Z)});
                        else Next.Append({FIntVector(X,XY,Z),FIntVector(XY,YZ,Z)});
                    }
                }
                if(Next.Num()>32768)return Fail(TEXT("Adaptive sampling exceeds the 32768-node graph budget; increase target edge length or use a simpler proxy. No links were truncated."));
            }
            T=MoveTemp(Next);
        }
    }
    else
    {
    int Levels = 0;
    while (Longest > Spacing && Levels < 10)
    {
        Longest *= .5;
        ++Levels;
    }
    int64 FaceBudget = T.Num();
    for (int L = 0; L < Levels; ++L)
    {
        FaceBudget *= 4;
        if (FaceBudget > 32768)
            return Fail(TEXT("Sampling exceeds the 32768-node graph budget; increase target edge length or "
                             "use a simpler proxy. No links were truncated."));
    }
    for (int L = 0; L < Levels; ++L)
    {
        TMap<uint64, int> Midpoints;
        auto Mid = [&](int A, int B) {
            uint64 Key = EdgeKey(A, B);
            if (auto Id = Midpoints.Find(Key))
                return *Id;
            int Id = P.Add((P[A] + P[B]) * .5);
            Midpoints.Add(Key, Id);
            return Id;
        };
        TArray<FIntVector> Next;
        Next.Reserve(T.Num() * 4);
        for (auto F : T)
        {
            int AB = Mid(F.X, F.Y), BC = Mid(F.Y, F.Z), CA = Mid(F.Z, F.X);
            Next.Append({FIntVector(F.X, AB, CA), FIntVector(AB, F.Y, BC), FIntVector(CA, BC, F.Z),
                         FIntVector(AB, BC, CA)});
        }
        T = MoveTemp(Next);
    }
    }
    FSurfaceAtlas A;
    A.GenericMesh = true;
    A.MeshPositions = MoveTemp(P);
    A.MeshTriangles = MoveTemp(T);
    A.WorldUnitsPerCell = Spacing;
    TMap<uint64, int> EdgeNodes;
    for (int I = 0; I < A.MeshTriangles.Num(); ++I)
    {
        auto F = A.MeshTriangles[I];
        FVector X = A.MeshPositions[F.X], Y = A.MeshPositions[F.Y], Z = A.MeshPositions[F.Z];
        FVector N = FVector::CrossProduct(Y - X, Z - X).GetSafeNormal();
        A.TriangleCells.Add(A.Frames.Add(FrameAt((X + Y + Z) / 3, N)));
        A.NodeTriangles.Add(FIntPoint(I, -1));
    }
    for (int I = 0; I < A.MeshTriangles.Num(); ++I)
    {
        auto F = A.MeshTriangles[I];
        int V[3] = {F.X, F.Y, F.Z};
        for (int K = 0; K < 3; ++K)
        {
            int X = V[K], Y = V[(K + 1) % 3];
            uint64 Key = EdgeKey(X, Y);
            if (auto Id = EdgeNodes.Find(Key))
            {
                auto &NF = A.NodeTriangles[*Id];
                NF.Y = I;
                A.Frames[*Id] = FrameAt(A.Frames[*Id].Position,
                                        (A.Frames[*Id].Normal + A.Frames[I].Normal).GetSafeNormal());
                if (A.Frames[*Id].Normal.IsNearlyZero())
                    return Fail(TEXT("Opposed coincident faces produce an invalid edge normal."));
            }
            else
            {
                int NewId =
                    A.Frames.Add(FrameAt((A.MeshPositions[X] + A.MeshPositions[Y]) * .5, A.Frames[I].Normal));
                EdgeNodes.Add(Key, NewId);
                A.NodeTriangles.Add(FIntPoint(I, -1));
            }
        }
    }
    A.ActiveNodes = A.Frames.Num();
    if (A.ActiveNodes > 32768)
        return Fail(TEXT("Graph exceeds 32768 nodes; increase target edge length or simplify proxy."));
    A.Size = FIntPoint(128, FMath::DivideAndRoundUp(A.ActiveNodes, 128));
    const int N = A.Size.X * A.Size.Y;
    while (A.Frames.Num() < N)
    {
        A.Frames.Add(FrameAt(FVector::ZeroVector, FVector::UpVector));
        A.NodeTriangles.Add(FIntPoint(-1, -1));
    }
    A.Links.Init(FSurfaceLink(), N * 8);
    for (int I = 0; I < A.MeshTriangles.Num(); ++I)
    {
        auto F = A.MeshTriangles[I];
        int V[3] = {F.X, F.Y, F.Z};
        for (int K = 0; K < 3; ++K)
            if (!A.AddPortal(I, EdgeNodes.FindChecked(EdgeKey(V[K], V[(K + 1) % 3]))))
                return Fail(TEXT("Invalid zero-cost mesh edge; repair mesh geometry."));
    }
    Out = MoveTemp(A);
    Error.Reset();
    return true;
}
bool FSurfaceAtlas::ClosestPoint(FVector P, FSurfaceHit &Hit, int32 Hint) const
{
    Hit = FSurfaceHit();
    if (!GenericMesh || P.ContainsNaN())
        return false;
    auto Check = [&](int Face) {
        if (!MeshTriangles.IsValidIndex(Face))
            return;
        auto T = MeshTriangles[Face];
        FVector Q = FMath::ClosestPointOnTriangleToPoint(P, MeshPositions[T.X], MeshPositions[T.Y],
                                                         MeshPositions[T.Z]);
        double D = FVector::Distance(P, Q);
        if (D < Hit.Distance)
        {
            Hit.Distance = D;
            Hit.Position = Q;
            Hit.Cell = TriangleCells[Face];
        }
    };
    if (NodeTriangles.IsValidIndex(Hint) && Hint < ActiveNodes)
    {
        auto F = NodeTriangles[Hint];
        Check(F.X);
        Check(F.Y);
        for (int K = 0; K < MaxLinks; ++K)
        {
            int J = Links[Hint * MaxLinks + K].Target;
            if (J >= 0)
            {
                auto NF = NodeTriangles[J];
                Check(NF.X);
                Check(NF.Y);
            }
        }
    }
    else
        for (int I = 0; I < MeshTriangles.Num(); ++I)
            Check(I);
    return Hit.Cell >= 0;
}
} // namespace JFA
