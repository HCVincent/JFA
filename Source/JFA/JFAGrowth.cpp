#include "JFAGrowth.h"
#include "DynamicRHI.h"
#include "GlobalShader.h"
#include "RHIGPUReadback.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "ShaderParameterStruct.h"
class FArrivalInitCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FArrivalInitCS);
    SHADER_USE_PARAMETER_STRUCT(FArrivalInitCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER(uint32, SeedCount)
    SHADER_PARAMETER(float, SeedTickCost)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, Seeds)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, Obstacles)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, OutArrival)
    END_SHADER_PARAMETER_STRUCT()
};
class FArrivalStepCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FArrivalStepCS);
    SHADER_USE_PARAMETER_STRUCT(FArrivalStepCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, Obstacles)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InArrival)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, OutArrival)
    END_SHADER_PARAMETER_STRUCT()
};
class FGrowthCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FGrowthCS);
    SHADER_USE_PARAMETER_STRUCT(FGrowthCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER(float, Time)
    SHADER_PARAMETER(float, Delta)
    SHADER_PARAMETER(float, Speed)
    SHADER_PARAMETER(FVector4f, Inhibitor)
    SHADER_PARAMETER(uint32, HasRecovery)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Recovery)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, Obstacles)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InArrival)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, InCoverage)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>, OutCoverage)
    END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FArrivalInitCS, "/JFA/Growth.usf", "ArrivalInitCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FArrivalStepCS, "/JFA/Growth.usf", "ArrivalStepCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FGrowthCS, "/JFA/Growth.usf", "GrowthCS", SF_Compute);
namespace JFA
{
FRDGBufferRef AddArrival(FRDGBuilder &G, FIntPoint Size, FRDGBufferRef Obstacles, TConstArrayView<FSeed> Seeds,
                         int32 Iterations, float SeedTickCost)
{
    const int32 N = Size.X * Size.Y;
    FSeed Dummy;
    auto S = CreateStructuredBuffer(G, TEXT("Growth.Seeds"), 16, FMath::Max(1, Seeds.Num()),
                                    Seeds.Num() ? Seeds.GetData() : &Dummy, 16 * FMath::Max(1, Seeds.Num()));
    auto A = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(4, N), TEXT("Growth.ArrivalPing"));
    auto B = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(4, N), TEXT("Growth.ArrivalPong"));
    const FIntVector Groups(FMath::DivideAndRoundUp(Size.X, 8), FMath::DivideAndRoundUp(Size.Y, 8), 1);
    auto P = G.AllocParameters<FArrivalInitCS::FParameters>();
    P->Size = Size;
    P->SeedCount = Seeds.Num();
    P->SeedTickCost = SeedTickCost;
    P->Seeds = G.CreateSRV(S);
    P->Obstacles = G.CreateSRV(Obstacles);
    P->OutArrival = G.CreateUAV(A);
    FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("Growth.ArrivalInit"),
                                 TShaderMapRef<FArrivalInitCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P, Groups);
    for (int32 I = 0; I < Iterations; ++I)
    {
        auto Q = G.AllocParameters<FArrivalStepCS::FParameters>();
        Q->Size = Size;
        Q->Obstacles = G.CreateSRV(Obstacles);
        Q->InArrival = G.CreateSRV(A);
        Q->OutArrival = G.CreateUAV(B);
        FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("Growth.CardinalRelaxation"),
                                     TShaderMapRef<FArrivalStepCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), Q, Groups);
        Swap(A, B);
    }
    return A;
}
FRDGBufferRef AddGrowthStep(FRDGBuilder &G, FIntPoint Size, FRDGBufferRef Obstacles, FRDGBufferRef Arrival,
                            FRDGBufferRef Previous, float Time, float Delta, FVector4f Inhibitor, float Speed, FRDGBufferRef Recovery)
{
    auto Out = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(4, Size.X * Size.Y), TEXT("Growth.Coverage"));
    auto P = G.AllocParameters<FGrowthCS::FParameters>();
    P->Size = Size;
    P->Time = Time;
    P->Delta = Delta;
    P->Speed = Speed;
    P->Inhibitor = Inhibitor;
    P->HasRecovery = Recovery != nullptr;
    TArray<FVector4f> Dummy = {FVector4f(0, 0, 0, 0)};
    P->Recovery = G.CreateSRV(Recovery ? Recovery : CreateStructuredBuffer(G, TEXT("Growth.NoEdit"), Dummy));
    P->Obstacles = G.CreateSRV(Obstacles);
    P->InArrival = G.CreateSRV(Arrival);
    P->InCoverage = G.CreateSRV(Previous);
    P->OutCoverage = G.CreateUAV(Out);
    FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("Growth.FixedStep"),
                                 TShaderMapRef<FGrowthCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P,
                                 FIntVector(FMath::DivideAndRoundUp(Size.X, 8), FMath::DivideAndRoundUp(Size.Y, 8), 1));
    return Out;
}
FGrowthResult ReadbackGrowth(FIntPoint Size, const TArray<uint32> &Obstacles, const TArray<FSeed> &Seeds,
                             const TArray<FGrowthPhase> &Phases, int32 Iterations, float SeedTickCost)
{
    FGrowthResult R;
    if (!ValidSize(Size) || Obstacles.Num() != Size.X * Size.Y || GUsingNullRHI)
        return R;
    ENQUEUE_RENDER_COMMAND(GrowthReadback)([&](FRHICommandListImmediate &Cmd) {
        const int32 N = Size.X * Size.Y;
        TRefCountPtr<FRDGPooledBuffer> Arr, Obs;
        auto QA = RHICreateRenderQuery(RQT_AbsoluteTime), QB = RHICreateRenderQuery(RQT_AbsoluteTime),
             QC = RHICreateRenderQuery(RQT_AbsoluteTime);
        Cmd.EndRenderQuery(QA);
        {
            FRDGBuilder G(Cmd);
            auto O = CreateStructuredBuffer(G, TEXT("Growth.Obstacles"), Obstacles);
            auto A = AddArrival(G, Size, O, Seeds, Iterations < 0 ? N : Iterations, SeedTickCost);
            G.QueueBufferExtraction(A, &Arr);
            G.QueueBufferExtraction(O, &Obs);
            G.Execute();
        }
        Cmd.EndRenderQuery(QB);
        FRHIGPUBufferReadback RA(TEXT("Growth.ArrivalReadback")), RC(TEXT("Growth.CoverageReadback"));
        {
            FRDGBuilder G(Cmd);
            auto A = G.RegisterExternalBuffer(Arr);
            auto O = G.RegisterExternalBuffer(Obs);
            TArray<float> Zero;
            Zero.Init(0, N);
            auto C = CreateStructuredBuffer(G, TEXT("Growth.Zero"), Zero);
            int32 Tick = 0;
            for (const auto &Phase : Phases)
                for (int32 I = 0; I < Phase.Steps; ++I)
                {
                    ++Tick;
                    C = AddGrowthStep(G, Size, O, A, C, float(Tick / 60.), 1.f / 60, Phase.Inhibitor);
                }
            AddEnqueueCopyPass(G, &RA, A, N * 4);
            AddEnqueueCopyPass(G, &RC, C, N * 4);
            G.Execute();
        }
        Cmd.EndRenderQuery(QC);
        Cmd.SubmitAndBlockUntilGPUIdle();
        R.Ready = RA.IsReady() && RC.IsReady();
        if (R.Ready)
        {
            R.Arrival.SetNum(N);
            R.Coverage.SetNum(N);
            FMemory::Memcpy(R.Arrival.GetData(), RA.Lock(N * 4), N * 4);
            RA.Unlock();
            FMemory::Memcpy(R.Coverage.GetData(), RC.Lock(N * 4), N * 4);
            RC.Unlock();
        }
        uint64 A = 0, B = 0, C = 0;
        if (RHIGetRenderQueryResult(QA, A, true) && RHIGetRenderQueryResult(QB, B, true) &&
            RHIGetRenderQueryResult(QC, C, true))
        {
            R.ArrivalGPUUs = double(B - A);
            R.UpdateGPUUs = double(C - B);
        }
    });
    FlushRenderingCommands();
    return R;
}
} // namespace JFA
