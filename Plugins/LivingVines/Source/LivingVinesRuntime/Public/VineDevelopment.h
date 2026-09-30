#pragma once
#include "CoreMinimal.h"
#include "RenderGraphResources.h"
namespace LivingVinesDevelopment {
/** Integer byte pairs survive ProceduralMeshComponent half precision UV
 * storage. */
inline FVector2D EncodeStemStateIndex(int32 Index) {
  return FVector2D(Index & 255, Index >> 8);
}
inline int32 DecodeStemStateIndex(FVector2D UV) {
  return FMath::RoundToInt(UV.X) + 256 * FMath::RoundToInt(UV.Y);
}
LIVINGVINESRUNTIME_API TArray<FVector4f>
ReadbackPackedIndices(const TArray<FVector2f> &UVs);
/** Leaf geometry is authored in local cm, with X along its petiole and UV.x
 * from base to tip. */
LIVINGVINESRUNTIME_API FVector LeafPosition(FVector Position, FVector2D UV,
                                            float Open, float Life, float Time,
                                            float Wind, float Phase);
LIVINGVINESRUNTIME_API FVector LeafNormal(FVector Position, FVector Normal,
                                          FVector2D UV, float Open);
LIVINGVINESRUNTIME_API void AddAge(FRDGBuilder &Graph, FRDGTextureRef Plant,
                                   FRDGBufferRef Previous, FRDGBufferRef Output,
                                   FRDGBufferRef Keys, uint32 Count,
                                   float Delta, float Duration,
                                   FRDGBufferRef Remap = nullptr);
/** Real-RHI diagnostic for age transitions and shader/CPU leaf-pose agreement.
 */
struct LIVINGVINESRUNTIME_API FProbe {
  TArray<FVector4f> Ages;
  TArray<FVector4f> States;
  TArray<FVector4f> Positions;
  bool Ready = false;
};
LIVINGVINESRUNTIME_API FProbe ReadbackProbe(const TArray<FVector4f> &States,
                                            const TArray<FVector4f> &Previous,
                                            const TArray<FVector2f> &Keys,
                                            float Delta, float Duration,
                                            const TArray<int32> &Remap = {});
} // namespace LivingVinesDevelopment
