#pragma once
#include "CoreMinimal.h"
namespace LivingVinesFoliage {
/** Deterministic along-branch clusters. No time or array-global index input. */
LIVINGVINESRUNTIME_API float ClusterEnvelope(float Arc,float Length,int32 IdentitySeed,float Strength);
/** X is connected petiole direction, Z is outward blade normal. */
LIVINGVINESRUNTIME_API FTransform AttachedLeaf(FVector Center,FVector Tangent,FVector Side,
 FVector SurfaceNormal,int32 Order,int32 Depth,float Progress,int32 IdentitySeed,
 float Scale,float OutwardPitch,bool Canopy=false);
}
