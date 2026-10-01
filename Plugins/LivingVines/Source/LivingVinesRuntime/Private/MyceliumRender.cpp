#include "MyceliumRender.h"
#include "VineDevelopment.h"
#include "GlobalShader.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHIStats.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderTargetPool.h"
#include "ShaderParameterStruct.h"
class FMyceliumDisplayCS : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FMyceliumDisplayCS);
    SHADER_USE_PARAMETER_STRUCT(FMyceliumDisplayCS, FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
    SHADER_PARAMETER(FIntPoint, Grid)
    SHADER_PARAMETER(FIntPoint, OutputSize)
    SHADER_PARAMETER(int32, Mode)
    SHADER_PARAMETER(float, Time)
    SHADER_PARAMETER(FVector4f, Inhibitor)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>, Obstacles)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, Arrival)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, Coverage)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Resolved)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>, Exact)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Partial)
    SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, Output)
    END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FMyceliumDisplayCS, "/JFA/Display.usf", "DisplayCS", SF_Compute);
class FVineStateCS : public FGlobalShader
{
 DECLARE_GLOBAL_SHADER(FVineStateCS);
 SHADER_USE_PARAMETER_STRUCT(FVineStateCS,FGlobalShader);
 BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
 SHADER_PARAMETER(FIntPoint,Grid)
 SHADER_PARAMETER(uint32,NodeCount)
 SHADER_PARAMETER(float,Time)
 SHADER_PARAMETER(uint32,HasNodeRecovery)
 SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>,NodeRecovery)
 SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>,Nodes)
 SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>,Coverage)
 SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>,PlantOutput)
 END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVineStateCS,"/JFA/VineState.usf","VineStateCS",SF_Compute);
void RenderMycelium(FRHICommandListImmediate &Cmd, FMyceliumRenderState &S, const FMyceliumFrame &F,
                    FRHITexture *Output, FRHITexture *PlantOutput)
{
    for (int32 I = S.Pending.Num() - 1; I >= 0; --I)
    {
        uint64 A = 0, B = 0, C = 0, D = 0;
        if (RHIGetRenderQueryResult(S.Pending[I].End, B, false) &&
            RHIGetRenderQueryResult(S.Pending[I].Start, A, false) &&
            RHIGetRenderQueryResult(S.Pending[I].GrowthStart, C, false) &&
            RHIGetRenderQueryResult(S.Pending[I].DisplayStart, D, false))
        {
            ++S.Samples;
            S.Timings += FString::Printf(TEXT("%d,%d,%llu,%llu,%llu,%llu\n"), S.Pending[I].Dirty ? 1 : 0,
                                         S.Pending[I].Steps, C - A, D - C, B - D, B - A);
            S.Pending.RemoveAt(I);
        }
    }
    // Queries are polled without waiting; a bounded queue avoids accumulating work when GPU is behind.
    FMyceliumRenderState::FTimer Timer;
    const bool Measure = S.Pending.Num() < 8 && S.Samples + S.Pending.Num() < 2000;
    if (Measure)
    {
        Timer.Start = RHICreateRenderQuery(RQT_AbsoluteTime);
        Timer.End = RHICreateRenderQuery(RQT_AbsoluteTime);
        Timer.GrowthStart = RHICreateRenderQuery(RQT_AbsoluteTime);
        Timer.DisplayStart = RHICreateRenderQuery(RQT_AbsoluteTime);
        Timer.Dirty = F.Dirty;
        Timer.Steps = F.Steps;
        Cmd.EndRenderQuery(Timer.Start);
    }
    FRDGBuilder G(Cmd);
    FRDGBufferRef O, A, C, R, E, P;
    if (F.Dirty)
    {
        O = CreateStructuredBuffer(G, TEXT("Mycelium.Obstacles"), F.Obstacles);
        A = F.SurfaceMode ? JFA::AddSurfaceArrival(G,F.Grid,O,F.Seeds,CreateStructuredBuffer(G,TEXT("Surface.Links"),F.SurfaceLinks),F.IterationBound,F.Grid.X/192.f*.4f)
                          : JFA::AddArrival(G, F.Grid, O, F.Seeds, F.IterationBound, PlantOutput ? F.Grid.X / 192.f * .4f : 0.f);
        R = JFA::AddJFA(G, F.Grid, F.Seeds, true).Resolved;
        E = CreateStructuredBuffer(G, TEXT("Mycelium.ExactDebug"), F.Exact);
        TArray<float> Z;
        Z.Init(0, F.Grid.X * F.Grid.Y);
        C = F.PreserveCoverage && S.Coverage ? G.RegisterExternalBuffer(S.Coverage) : CreateStructuredBuffer(G, TEXT("Mycelium.Reset"), Z);
    }
    else
    {
        O = G.RegisterExternalBuffer(S.Obstacles);
        A = G.RegisterExternalBuffer(S.Arrival);
        R = G.RegisterExternalBuffer(S.Resolved);
        E = G.RegisterExternalBuffer(S.Exact);
        C = G.RegisterExternalBuffer(S.Coverage);
    }
    if (F.Dirty || F.PartialDirty)
        P = JFA::AddJFA(G, F.Grid, F.Seeds, false, F.Round).Resolved;
    else
        P = G.RegisterExternalBuffer(S.Partial);
    if (Measure)
        G.AddPass(RDG_EVENT_NAME("Mycelium.GrowthTimestamp"), ERDGPassFlags::None,
                  [Q = Timer.GrowthStart](FRHICommandList &RHICmd) { RHICmd.EndRenderQuery(Q); });
    FRDGBufferRef Edit = nullptr;
    if(F.RecoveryDirty) Edit = CreateStructuredBuffer(G, TEXT("Mycelium.Recovery"), F.Recovery);
    else if(S.Recovery) Edit = G.RegisterExternalBuffer(S.Recovery);
    for (int32 I = 0; I < F.Steps; ++I)
        C = JFA::AddGrowthStep(G, F.Grid, O, A, C, float((F.EndTick - F.Steps + I + 1) / 60.), 1.f / 60, F.Inhibitor,
                               24.f * F.Grid.X / 192.f, Edit);
    if (Measure)
        G.AddPass(RDG_EVENT_NAME("Mycelium.DisplayTimestamp"), ERDGPassFlags::None,
                  [Q = Timer.DisplayStart](FRHICommandList &RHICmd) { RHICmd.EndRenderQuery(Q); });
    auto T = G.RegisterExternalTexture(CreateRenderTarget(Output, TEXT("Mycelium.Display")));
    auto Params = G.AllocParameters<FMyceliumDisplayCS::FParameters>();
    Params->Grid = F.Grid;
    Params->OutputSize = FIntPoint(Output->GetSizeX(), Output->GetSizeY());
    Params->Mode = F.Mode;
    Params->Time = float(F.EndTick / 60.);
    Params->Inhibitor = F.Inhibitor;
    Params->Obstacles = G.CreateSRV(O);
    Params->Arrival = G.CreateSRV(A);
    Params->Coverage = G.CreateSRV(C);
    Params->Resolved = G.CreateSRV(R);
    Params->Exact = G.CreateSRV(E);
    Params->Partial = G.CreateSRV(P);
    Params->Output = G.CreateUAV(T);
    FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("Mycelium.Display"),
                                 TShaderMapRef<FMyceliumDisplayCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), Params,
                                 FIntVector(FMath::DivideAndRoundUp(Params->OutputSize.X, 8),
                                            FMath::DivideAndRoundUp(Params->OutputSize.Y, 8), 1));
    G.SetTextureAccessFinal(T, ERHIAccess::SRVMask);
    if(PlantOutput && !F.VineNodes.IsEmpty())
    {
      auto N=CreateStructuredBuffer(G,TEXT("Vines.Nodes"),F.VineNodes);
      auto PT=G.RegisterExternalTexture(CreateRenderTarget(PlantOutput,TEXT("Vines.State")));
      auto VP=G.AllocParameters<FVineStateCS::FParameters>();
      VP->Grid=F.Grid;VP->NodeCount=F.VineNodes.Num();VP->Time=float(F.EndTick/60.);
      VP->HasNodeRecovery=F.NodeRecovery.Num()==F.VineNodes.Num()?1:0;
      TArray<FVector4f> EmptyEdit={FVector4f(0,0,0,0)};
      auto NE=CreateStructuredBuffer(G,TEXT("Vines.SpatialRecovery"),VP->HasNodeRecovery?F.NodeRecovery:EmptyEdit);
      VP->NodeRecovery=G.CreateSRV(NE);
      VP->Nodes=G.CreateSRV(N);VP->Coverage=G.CreateSRV(C);VP->PlantOutput=G.CreateUAV(PT);
      FComputeShaderUtils::AddPass(G,RDG_EVENT_NAME("Vines.ConnectedState"),TShaderMapRef<FVineStateCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)),VP,FIntVector(1024,1,1));
      if(F.Development&&F.DevelopmentKeys.Num()==F.VineNodes.Num())
      {
        FRDGBufferRef Prev;
        if(S.VineAges&&!(F.Dirty&&!F.PreserveCoverage))Prev=G.RegisterExternalBuffer(S.VineAges);
        else {TArray<FVector4f> Zero;Zero.Init(FVector4f(-1,-1,0,0),65536);Prev=CreateStructuredBuffer(G,TEXT("Vines.ResetAge"),Zero);}
        auto Age=G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f),65536),TEXT("Vines.Ages"));
        auto Keys=CreateStructuredBuffer(G,TEXT("Vines.StableIdentity"),F.DevelopmentKeys);
        FRDGBufferRef Remap=nullptr;
        if(S.DevelopmentKeys!=F.DevelopmentKeys){
          auto KeyId=[](FVector2f V){return (uint64(uint32(V.X))<<32)|uint32(V.Y);};
          TMap<uint64,int32> Old;for(int I=0;I<S.DevelopmentKeys.Num();++I)Old.Add(KeyId(S.DevelopmentKeys[I]),I);
          TArray<int32> Map;Map.Reserve(F.DevelopmentKeys.Num());for(auto K:F.DevelopmentKeys){auto I=Old.Find(KeyId(K));Map.Add(I?*I:-1);}
          Remap=CreateStructuredBuffer(G,TEXT("Vines.RootIdentityRemap"),Map);
        }
        LivingVinesDevelopment::AddAge(G,PT,Prev,Age,Keys,F.VineNodes.Num(),F.Steps/60.f,F.UnfoldSeconds,Remap);
        S.DevelopmentKeys=F.DevelopmentKeys;
        G.QueueBufferExtraction(Age,&S.VineAges);
      }
      G.SetTextureAccessFinal(PT,ERHIAccess::SRVMask);
    }
    if(PlantOutput&&F.Development&&F.VineNodes.IsEmpty())
    {
      auto Empty=G.RegisterExternalTexture(CreateRenderTarget(PlantOutput,TEXT("Vines.EmptyState")));
      AddClearUAVPass(G,G.CreateUAV(Empty),FVector4f(0,0,0,0));G.SetTextureAccessFinal(Empty,ERHIAccess::SRVMask);
      S.VineAges.SafeRelease();S.DevelopmentKeys.Reset();
    }
    G.QueueBufferExtraction(O, &S.Obstacles);
    G.QueueBufferExtraction(A, &S.Arrival);
    G.QueueBufferExtraction(C, &S.Coverage);
    G.QueueBufferExtraction(R, &S.Resolved);
    G.QueueBufferExtraction(E, &S.Exact);
    G.QueueBufferExtraction(P, &S.Partial);
    if(Edit) G.QueueBufferExtraction(Edit, &S.Recovery);
    G.Execute();
    if (Measure)
    {
        Cmd.EndRenderQuery(Timer.End);
        S.Pending.Add(MoveTemp(Timer));
    }
    if (F.WriteTimings)
    {
        IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir() / TEXT("JFA")), true);
        FFileHelper::SaveStringToFile(S.Timings, *(FPaths::ProjectSavedDir() / TEXT("JFA/runtime-gpu.csv")));
        FTextureMemoryStats Memory;
        RHIGetTextureMemoryStats(Memory);
        FString Report = FString::Printf(TEXT("dedicated_video_bytes=%lld\nstreaming_texture_bytes=%llu\nnonstreaming_"
                                              "texture_bytes=%llu\ntexture_pool_bytes=%lld\n"),
                                         Memory.DedicatedVideoMemory, Memory.StreamingMemorySize,
                                         Memory.NonStreamingMemorySize, Memory.TexturePoolSize);
        FFileHelper::SaveStringToFile(Report, *(FPaths::ProjectSavedDir() / TEXT("JFA/runtime-memory.txt")));
    }
}
