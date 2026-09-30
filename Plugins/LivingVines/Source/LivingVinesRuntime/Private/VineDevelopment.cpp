#include "VineDevelopment.h"
#include "GlobalShader.h"
#include "RHIGPUReadback.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RenderingThread.h"
#include "ShaderParameterStruct.h"
namespace LivingVinesDevelopment {
void AddProbeUpload(FRDGBuilder &, FRDGTextureRef, FRDGBufferRef);
FVector LeafPosition(FVector P, FVector2D UV, float Open, float Life,
                     float Time, float Wind, float Phase) {
  float O = FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Open, 0.f, 1.f));
  float A = (1 - O) * 1.25f * FMath::Sign(P.Y), S = FMath::Sin(A),
        C = FMath::Cos(A);
  FVector Q(P.X, P.Y * C - P.Z * S, P.Y * S + P.Z * C);
  Q.Z += (1 - O) * 2.2f * FMath::Sin(UV.X * PI);
  Q *= FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Life, 0.f, 1.f)) *
       (.18f + .82f * O);
  Q.Z += Wind * UV.X * UV.X * O * FMath::Sin(Time * 1.7f + Phase);
  return Q;
}
FVector LeafNormal(FVector P, FVector N, FVector2D, float Open) {
  float A = (1 - FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Open, 0.f, 1.f))) *
            1.25f * FMath::Sign(P.Y),
        S = FMath::Sin(A), C = FMath::Cos(A);
  return FVector(N.X, N.Y * C - N.Z * S, N.Y * S + N.Z * C).GetSafeNormal();
}
} // namespace LivingVinesDevelopment
class FVineAgeCS : public FGlobalShader {
  DECLARE_GLOBAL_SHADER(FVineAgeCS);
  SHADER_USE_PARAMETER_STRUCT(FVineAgeCS, FGlobalShader);
  BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
  SHADER_PARAMETER(uint32, Count)
  SHADER_PARAMETER(float, Delta)
  SHADER_PARAMETER(float, Duration)
  SHADER_PARAMETER(uint32, UseRemap)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<int>, Remap)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Previous)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float2>, Keys)
  SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, Ages)
  SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, Plant)
  SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, StateInput)
  END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVineAgeCS, "/JFA/VineDevelopment.usf", "AgeCS",
                        SF_Compute);
class FVinePoseCS : public FGlobalShader {
  DECLARE_GLOBAL_SHADER(FVinePoseCS);
  SHADER_USE_PARAMETER_STRUCT(FVinePoseCS, FGlobalShader);
  BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
  SHADER_PARAMETER(uint32, Count)
  SHADER_PARAMETER_RDG_TEXTURE(Texture2D<float4>, StateInput)
  SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, Poses)
  END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVinePoseCS, "/JFA/VineDevelopment.usf", "PoseCS",
                        SF_Compute);
void LivingVinesDevelopment::AddAge(FRDGBuilder &G, FRDGTextureRef Plant,
                                    FRDGBufferRef Prev, FRDGBufferRef Out,
                                    FRDGBufferRef Keys, uint32 Count,
                                    float Delta, float Duration,
                                    FRDGBufferRef Remap) {
  auto P = G.AllocParameters<FVineAgeCS::FParameters>();
  P->Count = Count;
  P->Delta = Delta;
  P->Duration = Duration;
  P->UseRemap = Remap ? 1 : 0;
  if (!Remap) {
    TArray<int32> Dummy = {-1};
    Remap = CreateStructuredBuffer(G, TEXT("Vines.IdentityRemap"), Dummy);
  }
  P->Remap = G.CreateSRV(Remap);
  P->Previous = G.CreateSRV(Prev);
  P->Keys = G.CreateSRV(Keys);
  P->Ages = G.CreateUAV(Out);
  auto Input = G.CreateTexture(Plant->Desc, TEXT("Vines.AgeInput"));
  AddCopyTexturePass(G, Plant, Input);
  P->StateInput = Input;
  P->Plant = G.CreateUAV(Plant);
  FComputeShaderUtils::AddPass(
      G, RDG_EVENT_NAME("Vines.BirthAge"),
      TShaderMapRef<FVineAgeCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P,
      FIntVector(1024, 1, 1));
}
LivingVinesDevelopment::FProbe LivingVinesDevelopment::ReadbackProbe(
    const TArray<FVector4f> &States, const TArray<FVector4f> &Previous,
    const TArray<FVector2f> &Keys, float Delta, float Duration,
    const TArray<int32> &Remap) {
  FProbe Result;
  if (!Remap.IsEmpty()) {
    if (Remap.Num() != Keys.Num())
      return Result;
    for (int I : Remap)
      if (I < -1 || I >= Previous.Num())
        return Result;
  }
  if (States.IsEmpty() || States.Num() != Previous.Num() ||
      States.Num() != Keys.Num() || States.Num() > 65536)
    return Result;
  ENQUEUE_RENDER_COMMAND(
      VineDevelopmentProbe)([&](FRHICommandListImmediate &Cmd) {
    FRDGBuilder G(Cmd);
    auto T = G.CreateTexture(
        FRDGTextureDesc::Create2D(FIntPoint(8192, 8), PF_A32B32G32R32F,
                                  FClearValueBinding::Black,
                                  TexCreate_ShaderResource | TexCreate_UAV),
        TEXT("Vines.ProbeState"));
    TArray<FVector4f> Init;
    Init.Init(FVector4f(0, 0, 0, 0), 65536);
    for (int I = 0; I < States.Num(); ++I)
      Init[I] = States[I];
    auto Upload = CreateStructuredBuffer(G, TEXT("Vines.ProbeUpload"), Init);
    // Buffer-to-texture upload through a compute pass shares the actual state
    // atlas layout.
    auto Age = G.CreateBuffer(
        FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f), 65536),
        TEXT("Vines.ProbeAge"));
    FRDGBufferRef Prev;
    Init.Init(FVector4f(0, 0, 0, 0), 65536);
    for (int I = 0; I < Previous.Num(); ++I)
      Init[I] = Previous[I];
    Prev = CreateStructuredBuffer(G, TEXT("Vines.ProbePreviousValues"), Init);
    auto Key = CreateStructuredBuffer(G, TEXT("Vines.ProbeKeys"), Keys);
    AddProbeUpload(G, T, Upload);
    auto Map = Remap.IsEmpty()
                   ? nullptr
                   : CreateStructuredBuffer(G, TEXT("Vines.ProbeRemap"), Remap);
    AddAge(G, T, Prev, Age, Key, Keys.Num(), Delta, Duration, Map);
    auto Pose = G.CreateBuffer(
        FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f), Keys.Num()),
        TEXT("Vines.ProbePose"));
    auto P = G.AllocParameters<FVinePoseCS::FParameters>();
    P->Count = Keys.Num();
    P->StateInput = T;
    P->Poses = G.CreateUAV(Pose);
    FComputeShaderUtils::AddPass(
        G, RDG_EVENT_NAME("Vines.ProbeLeafPose"),
        TShaderMapRef<FVinePoseCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)), P,
        FIntVector(FMath::DivideAndRoundUp(Keys.Num(), 64), 1, 1));
    FRHIGPUBufferReadback AR(TEXT("Vines.AgeReadback")),
        PR(TEXT("Vines.PoseReadback"));
    FRHIGPUTextureReadback TR(TEXT("Vines.StateReadback"));
    AddEnqueueCopyPass(G, &AR, Age, Keys.Num() * sizeof(FVector4f));
    AddEnqueueCopyPass(G, &PR, Pose, Keys.Num() * sizeof(FVector4f));
    AddEnqueueCopyPass(G, &TR, T);
    G.Execute();
    Cmd.SubmitAndBlockUntilGPUIdle();
    if (!AR.IsReady() || !PR.IsReady() || !TR.IsReady())
      return;
    Result.Ages.Append(
        static_cast<const FVector4f *>(AR.Lock(Keys.Num() * sizeof(FVector4f))),
        Keys.Num());
    AR.Unlock();
    Result.Positions.Append(
        static_cast<const FVector4f *>(PR.Lock(Keys.Num() * sizeof(FVector4f))),
        Keys.Num());
    PR.Unlock();
    int32 Pitch;
    auto Data = static_cast<const FVector4f *>(TR.Lock(Pitch));
    for (int I = 0; I < Keys.Num(); ++I)
      Result.States.Add(Data[(I / 8192) * Pitch + I % 8192]);
    TR.Unlock();
    Result.Ready = true;
  });
  FlushRenderingCommands();
  return Result;
}
class FVineProbeUploadCS : public FGlobalShader {
  DECLARE_GLOBAL_SHADER(FVineProbeUploadCS);
  SHADER_USE_PARAMETER_STRUCT(FVineProbeUploadCS, FGlobalShader);
  BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float4>, Upload)
  SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, Plant)
  END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVineProbeUploadCS, "/JFA/VineDevelopment.usf",
                        "UploadCS", SF_Compute);
void LivingVinesDevelopment::AddProbeUpload(FRDGBuilder &G,
                                            FRDGTextureRef Plant,
                                            FRDGBufferRef Upload) {
  auto P = G.AllocParameters<FVineProbeUploadCS::FParameters>();
  P->Upload = G.CreateSRV(Upload);
  P->Plant = G.CreateUAV(Plant);
  FComputeShaderUtils::AddPass(G, RDG_EVENT_NAME("Vines.ProbeUpload"),
                               TShaderMapRef<FVineProbeUploadCS>(
                                   GetGlobalShaderMap(GMaxRHIFeatureLevel)),
                               P, FIntVector(1024, 1, 1));
}

class FVineDecodeCS : public FGlobalShader {
  DECLARE_GLOBAL_SHADER(FVineDecodeCS);
  SHADER_USE_PARAMETER_STRUCT(FVineDecodeCS, FGlobalShader);
  BEGIN_SHADER_PARAMETER_STRUCT(FParameters, )
  SHADER_PARAMETER(uint32, Count)
  SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float2>, PackedUVs)
  SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float4>, DecodedIndices)
  END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FVineDecodeCS, "/JFA/VineDevelopment.usf", "DecodeCS",
                        SF_Compute);
TArray<FVector4f>
LivingVinesDevelopment::ReadbackPackedIndices(const TArray<FVector2f> &UVs) {
  TArray<FVector4f> Result;
  if (UVs.IsEmpty() || UVs.Num() > 65536)
    return Result;
  ENQUEUE_RENDER_COMMAND(
      VinePackedIndexProbe)([&](FRHICommandListImmediate &Cmd) {
    FRDGBuilder G(Cmd);
    auto Input = CreateStructuredBuffer(G, TEXT("Vines.PackedUVs"), UVs);
    auto Output = G.CreateBuffer(
        FRDGBufferDesc::CreateStructuredDesc(sizeof(FVector4f), UVs.Num()),
        TEXT("Vines.DecodedIndices"));
    auto P = G.AllocParameters<FVineDecodeCS::FParameters>();
    P->Count = UVs.Num();
    P->PackedUVs = G.CreateSRV(Input);
    P->DecodedIndices = G.CreateUAV(Output);
    FComputeShaderUtils::AddPass(
        G, RDG_EVENT_NAME("Vines.PackedIdentity"),
        TShaderMapRef<FVineDecodeCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)),
        P, FIntVector(FMath::DivideAndRoundUp(UVs.Num(), 64), 1, 1));
    FRHIGPUBufferReadback Readback(TEXT("Vines.DecodedIdentityReadback"));
    AddEnqueueCopyPass(G, &Readback, Output, UVs.Num() * sizeof(FVector4f));
    G.Execute();
    Cmd.SubmitAndBlockUntilGPUIdle();
    if (!Readback.IsReady())
      return;
    Result.Append(static_cast<const FVector4f *>(
                      Readback.Lock(UVs.Num() * sizeof(FVector4f))),
                  UVs.Num());
    Readback.Unlock();
  });
  FlushRenderingCommands();
  return Result;
}
