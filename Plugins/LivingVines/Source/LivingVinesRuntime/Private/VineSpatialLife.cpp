#include "VineSpatialLife.h"
#include "GlobalShader.h"
#include "RHIGPUReadback.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "ShaderParameterStruct.h"
class FVineSpatialLifeCS:public FGlobalShader {
  DECLARE_GLOBAL_SHADER(FVineSpatialLifeCS);
  SHADER_USE_PARAMETER_STRUCT(FVineSpatialLifeCS,FGlobalShader);
  BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
  SHADER_PARAMETER(uint32,Count)
  SHADER_PARAMETER(uint32,CoverageCount)
  SHADER_PARAMETER(float,Time)
  SHADER_PARAMETER(FVector4f,Clear)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<SpatialNode>,SpatialNodes)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>,Coverage)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>,Hold)
  SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>,States)
  END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVineSpatialLifeCS,"/JFA/VineSpatialLife.usf","SpatialLifeCS",SF_Compute);
LivingVinesSpatialLife::FProbe LivingVinesSpatialLife::ReadbackProbe(
    TConstArrayView<FNode> Nodes,TConstArrayView<float> Coverage,TConstArrayView<float> Hold,
    float Time,FVector4f Clear) {
  FProbe R;
  if (Nodes.IsEmpty() || Nodes.Num()>65536 || Hold.Num()!=Nodes.Num() || Coverage.IsEmpty() ||
      !FMath::IsFinite(Time) || Clear.ContainsNaN()) return R;
  for (int I=0;I<Nodes.Num();++I) {
    const auto &N=Nodes[I]; int Parent=int(N.Life.X), Cell=int(N.Life.Z);
    if (N.PositionRadius.ContainsNaN() || N.Life.ContainsNaN() || N.PositionRadius.W<0 ||
        N.Life.X!=Parent || Parent < -1 || Parent>=I || !FMath::IsFinite(Hold[I]) ||
        (N.Life.W!=0 && N.Life.W!=1) ||
        (N.Life.W==0 && (Cell<0 || Cell>=Coverage.Num() || N.Life.Z!=Cell)) ||
        (N.Life.W==1 && Cell!=-1)) return R;
  }
  ENQUEUE_RENDER_COMMAND(SpatialLifeProbe)([&](FRHICommandListImmediate &Cmd){
    FRDGBuilder G(Cmd);
    auto Input=CreateStructuredBuffer(G,TEXT("Vines.SpatialNodes"),sizeof(FNode),Nodes.Num(),Nodes.GetData(),Nodes.Num()*sizeof(FNode));
    auto C=CreateStructuredBuffer(G,TEXT("Vines.SpatialCoverage"),sizeof(float),Coverage.Num(),Coverage.GetData(),Coverage.Num()*sizeof(float));
    auto H=CreateStructuredBuffer(G,TEXT("Vines.SpatialHold"),sizeof(float),Hold.Num(),Hold.GetData(),Hold.Num()*sizeof(float));
    auto Out=G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f),Nodes.Num()),TEXT("Vines.SpatialStates"));
    auto P=G.AllocParameters<FVineSpatialLifeCS::FParameters>();
    P->Count=Nodes.Num();P->CoverageCount=Coverage.Num();P->Time=Time;P->Clear=Clear;
    P->SpatialNodes=G.CreateSRV(Input);P->Coverage=G.CreateSRV(C);P->Hold=G.CreateSRV(H);P->States=G.CreateUAV(Out);
    FComputeShaderUtils::AddPass(G,RDG_EVENT_NAME("Vines.SpatialLifeProbe"),TShaderMapRef<FVineSpatialLifeCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)),P,FIntVector(FMath::DivideAndRoundUp(Nodes.Num(),64),1,1));
    FRHIGPUBufferReadback Readback(TEXT("Vines.SpatialLifeReadback"));
    AddEnqueueCopyPass(G,&Readback,Out,Nodes.Num()*sizeof(FVector4f));G.Execute();Cmd.SubmitAndBlockUntilGPUIdle();
    if(!Readback.IsReady())return;
    R.States.Append(static_cast<const FVector4f*>(Readback.Lock(Nodes.Num()*sizeof(FVector4f))),Nodes.Num());Readback.Unlock();R.Ready=true;
  });FlushRenderingCommands();return R;
}
