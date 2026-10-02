#pragma once
#include "VineSpaceCompetition.h"
namespace LivingVinesShape {
enum class EShootRole : uint8 { Attached, Bearing, Explorer };
struct LIVINGVINESRUNTIME_API FExploringBranch {
 TArray<FSurfaceSample> Samples;
 int32 ParentBranch=INDEX_NONE,ParentSample=INDEX_NONE,Depth=0;
 float Radius=1;
 EShootRole Role=EShootRole::Attached;
};
/** Incremental attached-tip scaffold, evaluated deterministically before GPU
 * playback. This version does not claim free-flight, gravity or reattachment. */
LIVINGVINESRUNTIME_API TArray<FExploringBranch> BuildExploringScaffold(
 const JFA::FSurfaceAtlas&,TConstArrayView<uint32>,TConstArrayView<FLivingVineGuide>,
 const ULivingVineArtPreset*,FVector Start,int32 Cell,FVector Heading,int32 Seed,int32 MaxNodes=2048);
/** Original contact-aware implementation: no depth-based display lift. */
LIVINGVINESRUNTIME_API TArray<FExploringBranch> BuildContactScaffold(
 const JFA::FSurfaceAtlas&,TConstArrayView<uint32>,TConstArrayView<FLivingVineGuide>,
 const ULivingVineArtPreset*,FVector Start,int32 Cell,FVector Heading,int32 Seed,int32 MaxNodes=2048);
/** One deterministic physical step, also exercised independently by contact fixtures. */
LIVINGVINESRUNTIME_API bool AdvanceFreeShoot(const JFA::FSurfaceAtlas&,TConstArrayView<uint32>,
 TConstArrayView<uint8> Reachable,TConstArrayView<FLivingVineGuide>,const FSurfaceSample&,
 FVector Aim,EShootRole,float Step,float Radius,float MaxFreeLength,float Gravity,FSurfaceSample&);
}
