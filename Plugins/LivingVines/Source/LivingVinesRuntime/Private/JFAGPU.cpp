#include "JFAGPU.h"
#include "DynamicRHI.h"
#include "GlobalShader.h"
#include "RHIGPUReadback.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "ShaderParameterStruct.h"
class FJFAInitCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FJFAInitCS);
    SHADER_USE_PARAMETER_STRUCT(FJFAInitCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER(uint32, SeedCount)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, Seeds)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int4>, OutNearest)
    END_SHADER_PARAMETER_STRUCT()
};
class FJFAStepCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FJFAStepCS);
    SHADER_USE_PARAMETER_STRUCT(FJFAStepCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER(int32, Jump)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, InNearest)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<int4>, OutNearest)
    END_SHADER_PARAMETER_STRUCT()
};
class FJFAResolveCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FJFAResolveCS);
    SHADER_USE_PARAMETER_STRUCT(FJFAResolveCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Size)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int4>, InNearest)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, OutResolved)
    END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FJFAInitCS, "/JFA/JFA.usf", "InitCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FJFAStepCS, "/JFA/JFA.usf", "StepCS", SF_Compute);
IMPLEMENT_GLOBAL_SHADER(FJFAResolveCS, "/JFA/JFA.usf", "ResolveCS", SF_Compute);
namespace JFA
{
FGPUField AddJFA(FRDGBuilder &G, FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep, int32 MaxRounds)
{
    check(ValidSize(Size));
    const int32 N = Size.X * Size.Y;
    const FIntVector Groups(FMath::DivideAndRoundUp(Size.X, 8), FMath::DivideAndRoundUp(Size.Y, 8), 1);
    FSeed Dummy;
    auto SeedBuffer = CreateStructuredBuffer(G, TEXT("JFA.Seeds"), 16, FMath::Max(Seeds.Num(), 1),
                                             Seeds.Num() ? Seeds.GetData() : &Dummy, FMath::Max(Seeds.Num(), 1) * 16);
    auto A = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(16, N), TEXT("JFA.Ping"));
    auto B = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(16, N), TEXT("JFA.Pong"));
    auto Init = G.AllocParameters<FJFAInitCS::FParameters>();
    Init->Size = Size;
    Init->SeedCount = Seeds.Num();
    Init->Seeds = G.CreateSRV(SeedBuffer);
    Init->OutNearest = G.CreateUAV(A);
    FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("JFA.Init"),
                                 TShaderMapRef<FJFAInitCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), Init, Groups);
    int32 Passes = 1;
    int32 Jump = 1;
    while (Jump < FMath::Max(Size.X, Size.Y))
        Jump *= 2;
    Jump /= 2;
    auto Step = [&](int32 J) {
        auto P = G.AllocParameters<FJFAStepCS::FParameters>();
        P->Size = Size;
        P->Jump = J;
        P->InNearest = G.CreateSRV(A);
        P->OutNearest = G.CreateUAV(B);
        FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("JFA.Jump%d", J),
                                     TShaderMapRef<FJFAStepCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P, Groups);
        Swap(A, B);
        ++Passes;
    };
    for (int32 Round = 0; Jump >= 1 && Round < MaxRounds; Jump /= 2, ++Round)
        Step(Jump);
    if (ExtraStep)
        Step(1);
    auto R = G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(16, N), TEXT("JFA.DistanceGradientID"));
    auto P = G.AllocParameters<FJFAResolveCS::FParameters>();
    P->Size = Size;
    P->InNearest = G.CreateSRV(A);
    P->OutResolved = G.CreateUAV(R);
    FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("JFA.Resolve"),
                                 TShaderMapRef<FJFAResolveCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P, Groups);
    return {A, R, Passes + 1};
}
FGPUResult ReadbackJFA(FIntPoint Size, TConstArrayView<FSeed> Seeds, bool ExtraStep)
{
    FGPUResult R;
    if (!ValidSize(Size) || GUsingNullRHI)
        return R;
    const double Start = FPlatformTime::Seconds();
    TArray<FSeed> Copy(Seeds);
    ENQUEUE_RENDER_COMMAND(JFAReadback)([&R, Size, Copy = MoveTemp(Copy), ExtraStep](FRHICommandListImmediate &Cmd) {
        FRHIGPUBufferReadback NearestRead(TEXT("JFA.TestNearest")), ResolvedRead(TEXT("JFA.TestResolved"));
        auto StartQuery = RHICreateRenderQuery(RQT_AbsoluteTime), EndQuery = RHICreateRenderQuery(RQT_AbsoluteTime);
        Cmd.EndRenderQuery(StartQuery);
        FRDGBuilder G(Cmd);
        auto F = AddJFA(G, Size, Copy, ExtraStep);
        R.Passes = F.Passes;
        AddEnqueueCopyPass(G, &NearestRead, F.Nearest, Size.X * Size.Y * 16);
        AddEnqueueCopyPass(G, &ResolvedRead, F.Resolved, Size.X * Size.Y * 16);
        G.Execute();
        Cmd.EndRenderQuery(EndQuery);
        Cmd.SubmitAndBlockUntilGPUIdle();
        R.ReadbackReady = NearestRead.IsReady() && ResolvedRead.IsReady();
        if (R.ReadbackReady)
        {
            R.Nearest.SetNum(Size.X * Size.Y);
            R.Resolved.SetNum(Size.X * Size.Y);
            FMemory::Memcpy(R.Nearest.GetData(), NearestRead.Lock(Size.X * Size.Y * 16), Size.X * Size.Y * 16);
            NearestRead.Unlock();
            FMemory::Memcpy(R.Resolved.GetData(), ResolvedRead.Lock(Size.X * Size.Y * 16), Size.X * Size.Y * 16);
            ResolvedRead.Unlock();
        }
        uint64 A = 0, B = 0;
        if (RHIGetRenderQueryResult(StartQuery, A, true) && RHIGetRenderQueryResult(EndQuery, B, true))
            R.GPUUs = double(B - A);
    });
    FlushRenderingCommands();
    R.WallMs = (FPlatformTime::Seconds() - Start) * 1000.;
    return R;
}
} // namespace JFA
