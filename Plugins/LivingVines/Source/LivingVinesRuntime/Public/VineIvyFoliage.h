#pragma once
#include "CoreMinimal.h"
namespace LivingVinesFoliage {
struct FLeafPlacement {
 FTransform Transform;
 float Tint = .5f;
 int32 MatureVariant = 0;
 bool Terminal = false;
};
LIVINGVINESRUNTIME_API float CanopyDensity(FVector Position,int32 Seed);
LIVINGVINESRUNTIME_API FLeafPlacement ContactLeaf(FVector Center,FVector Tangent,FVector Side,
 FVector Normal,int32 Order,float Progress,int32 BranchSeed,int32 LeafSeed,float Scale);
/** Stable branch phenotype with restrained per-leaf variation; independent of world transform. */
LIVINGVINESRUNTIME_API FLeafPlacement OrganizedLeaf(FVector Center,FVector Tangent,FVector Side,
 FVector SurfaceNormal,int32 Order,int32 Depth,float Progress,int32 BranchSeed,int32 LeafSeed,
 float Scale,float OutwardPitch);
/** Deterministic along-branch clusters. No time or array-global index input. */
LIVINGVINESRUNTIME_API float ClusterEnvelope(float Arc,float Length,int32 IdentitySeed,float Strength);
/** X is connected petiole direction, Z is outward blade normal. */
LIVINGVINESRUNTIME_API FTransform AttachedLeaf(FVector Center,FVector Tangent,FVector Side,
 FVector SurfaceNormal,int32 Order,int32 Depth,float Progress,int32 IdentitySeed,
 float Scale,float OutwardPitch,bool Canopy=false);
}
