#pragma once
#include "CoreMinimal.h"
#include "JFAGrowth.h"

namespace JFA
{
// Fixed adjacency slots keep the HLSL graph independent of atlas packing.
struct LIVINGVINESRUNTIME_API FSurfaceLink
{ int32 Target=-1; float Cost=0; };
static_assert(sizeof(FSurfaceLink)==8);
struct LIVINGVINESRUNTIME_API FSurfaceFrame
{
    FVector Position=FVector::ZeroVector;
    FVector Normal=FVector::UpVector;
    FVector TangentU=FVector::ForwardVector;
    FVector TangentV=FVector::RightVector;
};
struct LIVINGVINESRUNTIME_API FSurfaceHit
{
    int32 Cell=INDEX_NONE;
    float Distance=MAX_flt;
    FVector Position=FVector::ZeroVector;
};
struct LIVINGVINESRUNTIME_API FSurfaceAtlas
{
    static constexpr int32 MaxLinks=8;
    FIntPoint Size=FIntPoint::ZeroValue;
    float WorldUnitsPerCell=1;
    bool GenericMesh=false;
    int32 ActiveNodes=0;
    TArray<FVector> MeshPositions;
    TArray<FIntVector> MeshTriangles;
    TArray<int32> TriangleCells;
    TArray<FIntPoint> NodeTriangles;
    TArray<FSurfaceFrame> Frames;
    TArray<FSurfaceLink> Links;
    TArray<FIntVector> Triangles;
    int32 FloorPortal=INDEX_NONE, TrunkPortal=INDEX_NONE;
    FSurfaceFrame Evaluate(int32 Chart,double U,double V) const;
    bool Build(FIntPoint InSize,bool ConnectTrunk=true);
    bool Raycast(FVector Origin,FVector Direction,FSurfaceHit& Hit) const;
    bool AddPortal(int32 A,int32 B);
    bool ClosestPoint(FVector Position,FSurfaceHit& Hit,int32 Hint=INDEX_NONE) const;
    // Safe, seed-independent bound: every shortest path has at most N-1 edges.
    int32 IterationBound(const TArray<uint32>& Obstacles,const TArray<FSeed>& Seeds,float SeedTickCost) const;
    int32 IterationBound() const { return FMath::Max(0,Frames.Num()-1); }
};
// Existing direct callers retain uniform sampling; the mesh import baker opts
// into conforming local refinement. Persisted atlases are never regenerated.
LIVINGVINESRUNTIME_API bool BuildTriangleSurface(TConstArrayView<FVector> Positions,TConstArrayView<FIntVector> Triangles,float TargetEdgeLength,bool WeldCoincidentVertices,FSurfaceAtlas& Out,FString& Error,bool AdaptiveRefinement=false);
LIVINGVINESRUNTIME_API void BuildSurfaceScene(const FSurfaceAtlas& Atlas,int32 Scenario,TArray<FSeed>& Seeds,TArray<uint32>& Obstacles);
LIVINGVINESRUNTIME_API TArray<float> SurfaceEditDistances(const FSurfaceAtlas& Atlas,int32 Start,const TArray<uint32>& Obstacles,float Limit=MAX_flt,const TArray<FVector4f>* Held=nullptr);
LIVINGVINESRUNTIME_API FRDGBufferRef AddSurfaceArrival(FRDGBuilder& Graph,FIntPoint Size,FRDGBufferRef Obstacles,
    TConstArrayView<FSeed> Seeds,FRDGBufferRef Links,int32 Iterations,float SeedTickCost=0);
LIVINGVINESRUNTIME_API FGrowthResult ReadbackSurfaceGrowth(const FSurfaceAtlas& Atlas,const TArray<uint32>& Obstacles,
    const TArray<FSeed>& Seeds,int32 Steps,float SeedTickCost=0);
}
