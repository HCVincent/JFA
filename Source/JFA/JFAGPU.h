#pragma once
#include "JFAReference.h"
#include "RenderGraphResources.h"
namespace JFA
{
struct FGPUField
{
    FRDGBufferRef Nearest = nullptr;
    FRDGBufferRef Resolved = nullptr;
    int32 Passes = 0;
};
FGPUField AddJFA(FRDGBuilder &Graph, FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep,
                 int32 MaxRounds = MAX_int32);
struct FGPUResult
{
    TArray<FSeed> Nearest;
    TArray<FVector4f> Resolved;
    double GPUUs = 0;
    double WallMs = 0;
    int32 Passes = 0;
    bool ReadbackReady = false;
};
// Deliberately blocking test-only path. Never call from the interactive frame loop.
FGPUResult ReadbackJFA(FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep);
} // namespace JFA
