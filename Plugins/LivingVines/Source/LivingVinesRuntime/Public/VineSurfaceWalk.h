#pragma once
#include "LivingVineArt.h"
namespace LivingVinesShape {
struct LIVINGVINESRUNTIME_API FSurfaceSample {
  FVector Position, Normal, Direction;
  int32 Cell = INDEX_NONE;
  // Used by contact growth only. Position is its actual centreline, not a later lifted surface path.
  bool Attached = true;
  float UnsupportedLength = 0;
  float Radius = 0;
  FVector Velocity = FVector::ZeroVector;
};
/** Bounded continuous motion. The graph certifies connectivity, not shape.
 * Projection is restricted to the current triangle and its topological neighbours.
 * This M0 study does not implement free segments or multi-actor supports. */
LIVINGVINESRUNTIME_API TArray<FSurfaceSample> WalkSurface(
    const JFA::FSurfaceAtlas &Atlas, TConstArrayView<uint32> Obstacles,
    TConstArrayView<FLivingVineGuide> Guides, const ULivingVineArtPreset *Art,
    FVector Start, int32 Cell, FVector Heading, float Length, float Radius,
    int32 RandomSeed, int32 MaxSamples = 320);
}
