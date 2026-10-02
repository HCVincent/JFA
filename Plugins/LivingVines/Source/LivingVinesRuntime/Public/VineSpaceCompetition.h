#pragma once
#include "VineSurfaceWalk.h"
namespace LivingVinesShape {
struct LIVINGVINESRUNTIME_API FAttractor { FVector Position;int32 Cell;bool Served=false; };
/** Per-root space occupation: adding another root never reflows existing roots.
 * Candidate influence must pass an explicit short triangle walk. Valid only
 * while the atlas/mask passed to Initialize remain immutable and alive. */
struct LIVINGVINESRUNTIME_API FSpaceCompetition {
  TArray<FAttractor> Attractors;
  TArray<FVector> Occupied;
  TArray<int32> OccupiedCells;
  const JFA::FSurfaceAtlas *Support=nullptr;
  TConstArrayView<uint32> Mask;
  TMap<FIntVector,TArray<int32>> SpatialBuckets;
  TArray<FLivingVineGuide> PreparedGuides;
  void Initialize(const JFA::FSurfaceAtlas &,TConstArrayView<uint32>,
    TConstArrayView<FLivingVineGuide>,int32 RootCell,float Range,int32 Seed);
  FVector Attraction(const JFA::FSurfaceAtlas &,TConstArrayView<uint32>,
    int32 Cell,FVector P,FVector Heading,float Radius) const;
  void Occupy(FVector P,int32 Cell);
  bool Crowded(FVector P,int32 Cell,int32 IgnoreTail=0,float Radius=14) const;
};
LIVINGVINESRUNTIME_API TArray<FSurfaceSample> WalkNaturalSurface(
  const JFA::FSurfaceAtlas &,TConstArrayView<uint32>,TConstArrayView<FLivingVineGuide>,
  const ULivingVineArtPreset *,FSpaceCompetition &,FVector Start,int32 Cell,
  FVector Heading,float Length,float Radius,int32 Seed,int32 Depth);
/** Parallel transport tangent frames; surface normal is a gentle roll preference,
 * not recomputed as a discontinuous cross product at each vertex. */
LIVINGVINESRUNTIME_API FVector TransportSide(FVector OldTangent,FVector Tangent,FVector Side,FVector SurfaceNormal);
LIVINGVINESRUNTIME_API bool AdvanceAttached(const JFA::FSurfaceAtlas &,
  TConstArrayView<uint32>,TConstArrayView<FLivingVineGuide>,FVector P,int32 Cell,
  FVector Heading,float Length,float Radius,FSurfaceSample &Out,TArray<FSurfaceSample>* Crossings=nullptr);
}
