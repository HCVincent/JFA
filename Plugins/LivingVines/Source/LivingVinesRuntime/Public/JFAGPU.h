#pragma once
#include "JFAReference.h"
#include "RenderGraphResources.h"
namespace JFA
{
struct LIVINGVINESRUNTIME_API FGPUField
{
    FRDGBufferRef Nearest = nullptr;
    FRDGBufferRef Resolved = nullptr;
    int32 Passes = 0;
};
LIVINGVINESRUNTIME_API FGPUField AddJFA(FRDGBuilder &Graph, FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep,
                 int32 MaxRounds = MAX_int32);
struct LIVINGVINESRUNTIME_API FGPUResult
{
    TArray<FSeed> Nearest;
    TArray<FVector4f> Resolved;
    double GPUUs = 0;
    double WallMs = 0;
    int32 Passes = 0;
    bool ReadbackReady = false;
};
// Deliberately blocking test-only path. Never call from the interactive frame loop.
LIVINGVINESRUNTIME_API FGPUResult ReadbackJFA(FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep);
} // namespace JFA
