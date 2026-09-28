#pragma once
#include "JFAGPU.h"
namespace JFA
{
struct LIVINGVINESRUNTIME_API FFixedClock
{
    double Accumulator = 0;
    uint64 Tick = 0;
    static constexpr double Step = 1. / 60.;
    int32 Advance(double Delta, bool Paused, int32 Limit = MAX_int32)
    {
        if (Paused)
            return 0;
        Accumulator += FMath::Max(0., Delta);
        int32 N = FMath::Min(int32((Accumulator + 1.e-9) / Step), Limit);
        Accumulator -= N * Step;
        Tick += N;
        return N;
    }
    void Reset()
    {
        Accumulator = 0;
        Tick = 0;
    }
};
LIVINGVINESRUNTIME_API FRDGBufferRef AddArrival(FRDGBuilder &Graph, FIntPoint Size, FRDGBufferRef Obstacles, TConstArrayView<FSeed> Seeds,
                         int32 Iterations, float SeedTickCost = 0);
LIVINGVINESRUNTIME_API FRDGBufferRef AddGrowthStep(FRDGBuilder &Graph, FIntPoint Size, FRDGBufferRef Obstacles, FRDGBufferRef Arrival,
                            FRDGBufferRef Previous, float Time, float Delta, FVector4f Inhibitor, float Speed = 16.f, FRDGBufferRef Recovery = nullptr);
struct LIVINGVINESRUNTIME_API FGrowthPhase
{
    int32 Steps = 0;
    FVector4f Inhibitor = FVector4f(-100, -100, 0, 0);
};
struct LIVINGVINESRUNTIME_API FGrowthResult
{
    TArray<float> Arrival;
    TArray<float> Coverage;
    bool Ready = false;
    double ArrivalGPUUs = 0, UpdateGPUUs = 0;
};
LIVINGVINESRUNTIME_API FGrowthResult ReadbackGrowth(FIntPoint Size, const TArray<uint32> &Obstacles, const TArray<FSeed> &Seeds,
                             const TArray<FGrowthPhase> &Phases, int32 Iterations = -1, float SeedTickCost = 0);
} // namespace JFA
