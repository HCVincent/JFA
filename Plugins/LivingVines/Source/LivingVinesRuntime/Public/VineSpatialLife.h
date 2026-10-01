#pragma once
#include "CoreMinimal.h"
namespace LivingVinesSpatialLife {
/** Explicit world/local 3D segments. Kind0 attached, Kind1 free. Free nodes
 * never borrow a wall cell. M0 diagnostic only: not yet the runtime field path. */
struct LIVINGVINESRUNTIME_API FNode {
  FVector4f PositionRadius; // position cm, segment radius cm
  FVector4f Life; // parent, absolute birth sec, support cell (-1 free), kind
};
static_assert(sizeof(FNode) == 32);
struct LIVINGVINESRUNTIME_API FProbe { bool Ready=false; TArray<FVector4f> States; };
/** Hold is a per-node persistent removal mask prepared by the caller.
 * Negative Clear.w disables sphere-to-segment removal. */
LIVINGVINESRUNTIME_API FProbe ReadbackProbe(TConstArrayView<FNode> Nodes,
    TConstArrayView<float> Coverage,TConstArrayView<float> Hold,float Time,
    FVector4f Clear=FVector4f(0,0,0,-1));
}
