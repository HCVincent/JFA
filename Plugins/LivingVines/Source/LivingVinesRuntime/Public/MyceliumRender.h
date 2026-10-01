#pragma once
#include "JFAGrowth.h"
#include "JFASurface.h"
#include "RHIResources.h"
#include "RenderGraphResources.h"
struct LIVINGVINESRUNTIME_API FMyceliumRenderState
{
    TRefCountPtr<FRDGPooledBuffer> Obstacles, Arrival, Coverage, Resolved, Exact, Partial, VineNodes, Recovery, VineAges;
    TArray<FVector2f> DevelopmentKeys;
    struct FTimer
    {
        FRenderQueryRHIRef Start, GrowthStart, DisplayStart, End;
        bool Dirty;
        int32 Steps;
    };
    TArray<FTimer> Pending;
    int32 Samples = 0;
    FString Timings = TEXT("dirty,steps,setup_us,growth_us,display_us,gpu_graph_us\n");
};
struct LIVINGVINESRUNTIME_API FMyceliumFrame
{
    FIntPoint Grid;
    int32 Steps = 0, IterationBound = 0, Mode = 0, Round = 3;
    uint64 EndTick = 0;
    bool Dirty = false, PartialDirty = false, WriteTimings = false, PreserveCoverage = false;
    TArray<JFA::FSurfaceLink> SurfaceLinks;
    bool SurfaceMode=false;
    TArray<FVector4f> VineNodes;
    TArray<FVector4f> NodeRecovery;
    TArray<FVector2f> DevelopmentKeys;
    bool Development=false;
    float UnfoldSeconds=2.8f;
    TArray<FVector4f> Recovery;
    bool RecoveryDirty = false;
    FVector4f Inhibitor;
    TArray<uint32> Obstacles;
    TArray<JFA::FSeed> Seeds;
    TArray<float> Exact;
};
LIVINGVINESRUNTIME_API void RenderMycelium(FRHICommandListImmediate &Cmd, FMyceliumRenderState &State, const FMyceliumFrame &Frame,
                    FRHITexture *Output, FRHITexture *PlantOutput = nullptr);
