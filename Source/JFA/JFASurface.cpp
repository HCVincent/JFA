#include "JFASurface.h"
#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "RHIGPUReadback.h"
#include "RenderingThread.h"
#include "DynamicRHI.h"

namespace
{
FVector SurfacePosition(int32 Chart,double U,double V)
{
    if(Chart==0)
    {
        const double S=V*800, Bend=260, Radius=42, Arc=Radius*PI*.5;
        if(S<=Bend)return FVector(U*600-600,S-Bend,0);
        if(S<Bend+Arc){double A=(S-Bend)/Radius;return FVector(U*600-600,Radius*sin(A),Radius*(1-cos(A)));}
        return FVector(U*600-600,Radius,Radius+S-Bend-Arc);
    }
    // Canonicalize the periodic parameter before trig: U=0 and U=1 must
    // produce identical positions, not merely near-equal sin(PI)/sin(3*PI).
    U-=FMath::FloorToDouble(U);
    const double A=UE_DOUBLE_PI+U*2*UE_DOUBLE_PI, Z=V*720;
    const double Radius=90*(1-.26*V)+2.5*sin(A*7+V*5)*sin(V*PI);
    return FVector(90+V*48+cos(A)*Radius,-100+V*V*30+sin(A)*Radius,Z);
}
}
namespace JFA
{
FSurfaceFrame FSurfaceAtlas::Evaluate(int32 Chart,double U,double V) const
{
    FSurfaceFrame F;const double E=1.e-4;
    F.Position=SurfacePosition(Chart,U,V);
    F.TangentU=(SurfacePosition(Chart,U+E,V)-SurfacePosition(Chart,U-E,V)).GetSafeNormal();
    const FVector DV=SurfacePosition(Chart,U,V+E)-SurfacePosition(Chart,U,V-E);
    F.Normal=FVector::CrossProduct(F.TangentU,DV).GetSafeNormal();
    F.TangentV=FVector::CrossProduct(F.Normal,F.TangentU).GetSafeNormal();
    return F;
}
bool FSurfaceAtlas::AddPortal(int32 A,int32 B)
{
    if(!Frames.IsValidIndex(A)||!Frames.IsValidIndex(B)||A==B)return false;
    int32 SA=-1,SB=-1;
    for(int32 K=0;K<MaxLinks;++K)
    {
        if(Links[A*MaxLinks+K].Target==B)return true;
        if(Links[A*MaxLinks+K].Target<0)SA=A*MaxLinks+K;
        if(Links[B*MaxLinks+K].Target<0)SB=B*MaxLinks+K;
    }
    if(SA<0||SB<0)return false;
    float Cost=FVector::Distance(Frames[A].Position,Frames[B].Position)/WorldUnitsPerCell;
    if(!FMath::IsFinite(Cost)||Cost<=0)return false;
    Links[SA]={B,Cost};Links[SB]={A,Cost};return true;
}
bool FSurfaceAtlas::Build(FIntPoint InSize,bool ConnectTrunk)
{
    Size=FIntPoint::ZeroValue;Frames.Reset();Links.Reset();Triangles.Reset();FloorPortal=TrunkPortal=INDEX_NONE;
    if(InSize.X<8||InSize.Y<4||InSize.X%2||InSize.X>512||InSize.Y>512)return false;
    Size=InSize;const int32 W=Size.X/2,N=Size.X*Size.Y;
    WorldUnitsPerCell=600.f/W;Frames.SetNum(N);Links.Init(FSurfaceLink(),N*MaxLinks);
    for(int32 Y=0;Y<Size.Y;++Y)for(int32 X=0;X<Size.X;++X)
        Frames[Y*Size.X+X]=Evaluate(X/W,(double(X%W)+.5)/W,(double(Y)+.5)/Size.Y);
    for(int32 Y=0;Y<Size.Y;++Y)for(int32 X=0;X<Size.X;++X)
    {
        const int32 I=Y*Size.X+X,Chart=X/W,Local=X%W;
        if(Local<W-1)AddPortal(I,I+1);else if(Chart==1)AddPortal(I,Y*Size.X+W);
        if(Y<Size.Y-1)AddPortal(I,I+Size.X);
        if(Y<Size.Y-1&&(Local<W-1||Chart==1))
        {
            int32 Right=Local<W-1?I+1:Y*Size.X+W;
            Triangles.Add(FIntVector(I,Right,I+Size.X));Triangles.Add(FIntVector(Right,Right+Size.X,I+Size.X));
        }
    }
    FloorPortal=FMath::Clamp(FMath::RoundToInt(.2*Size.Y-.5),0,Size.Y-1)*Size.X+W-1;
    TrunkPortal=W;
    if(ConnectTrunk)AddPortal(FloorPortal,TrunkPortal);
    return true;
}
bool FSurfaceAtlas::Raycast(FVector Origin,FVector Direction,FSurfaceHit& Hit) const
{
    Hit=FSurfaceHit();Direction=Direction.GetSafeNormal();if(Direction.IsNearlyZero())return false;
    for(FIntVector T:Triangles)
    {
        const FVector A=Frames[T.X].Position,E1=Frames[T.Y].Position-A,E2=Frames[T.Z].Position-A;
        FVector P=FVector::CrossProduct(Direction,E2);double Det=FVector::DotProduct(E1,P);
        if(FMath::Abs(Det)<1.e-8)continue;
        const FVector S=Origin-A,Q=FVector::CrossProduct(S,E1);
        const double U=FVector::DotProduct(S,P)/Det,V=FVector::DotProduct(Direction,Q)/Det,D=FVector::DotProduct(E2,Q)/Det;
        if(U<0||V<0||U+V>1||D<0||D>=Hit.Distance)continue;
        Hit.Distance=D;Hit.Position=Origin+Direction*D;
        // Nearest triangle vertex gives a valid cell even across the periodic seam.
        Hit.Cell=T.X;double Best=FVector::DistSquared(Hit.Position,A);
        for(int32 I:{T.Y,T.Z}){double Dist=FVector::DistSquared(Hit.Position,Frames[I].Position);if(Dist<Best){Hit.Cell=I;Best=Dist;}}
    }
    return Hit.Cell!=INDEX_NONE;
}
}
class FSurfaceArrivalCS:public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FSurfaceArrivalCS);
    SHADER_USE_PARAMETER_STRUCT(FSurfaceArrivalCS,FGlobalShader);
    BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
    SHADER_PARAMETER(uint32,NodeCount)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<FSurfaceLink>,Links)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<uint>,Obstacles)
    SHADER_PARAMETER_RDG_BUFFER_SRV(StructuredBuffer<float>,InArrival)
    SHADER_PARAMETER_RDG_BUFFER_UAV(RWStructuredBuffer<float>,OutArrival)
    END_SHADER_PARAMETER_STRUCT()
};
IMPLEMENT_GLOBAL_SHADER(FSurfaceArrivalCS,"/JFA/Surface.usf","SurfaceArrivalCS",SF_Compute);
namespace JFA
{
FRDGBufferRef AddSurfaceArrival(FRDGBuilder& G,FIntPoint Size,FRDGBufferRef Obstacles,TConstArrayView<FSeed> Seeds,
    FRDGBufferRef Links,int32 Iterations,float SeedTickCost)
{
    auto A=AddArrival(G,Size,Obstacles,Seeds,0,SeedTickCost);
    auto B=G.CreateBuffer(FRDGBufferDesc::CreateStructuredDesc(4,Size.X*Size.Y),TEXT("Surface.ArrivalPong"));
    for(int32 I=0;I<Iterations;++I)
    {
        auto P=G.AllocParameters<FSurfaceArrivalCS::FParameters>();
        P->NodeCount=Size.X*Size.Y;P->Links=G.CreateSRV(Links);P->Obstacles=G.CreateSRV(Obstacles);
        P->InArrival=G.CreateSRV(A);P->OutArrival=G.CreateUAV(B);
        FComputeShaderUtils::AddPass(G,RDG_EVENT_NAME("Surface.MetricRelaxation"),TShaderMapRef<FSurfaceArrivalCS>(GetGlobalShaderMap(GMaxRHIFeatureLevel)),P,FIntVector(FMath::DivideAndRoundUp(Size.X*Size.Y,64),1,1));
        Swap(A,B);
    }
    return A;
}
FGrowthResult ReadbackSurfaceGrowth(const FSurfaceAtlas& Atlas,const TArray<uint32>& Obstacles,const TArray<FSeed>& Seeds,int32 Steps,float SeedTickCost)
{
    FGrowthResult R;const int32 N=Atlas.Frames.Num();
    if(!N||Atlas.Links.Num()!=N*FSurfaceAtlas::MaxLinks||Obstacles.Num()!=N||GUsingNullRHI)return R;
    ENQUEUE_RENDER_COMMAND(SurfaceReadback)([&](FRHICommandListImmediate& Cmd){
        FRHIGPUBufferReadback RA(TEXT("Surface.ArrivalReadback")),RC(TEXT("Surface.CoverageReadback"));
        auto Q0=RHICreateRenderQuery(RQT_AbsoluteTime),Q1=RHICreateRenderQuery(RQT_AbsoluteTime),Q2=RHICreateRenderQuery(RQT_AbsoluteTime);
        TRefCountPtr<FRDGPooledBuffer> Arr,Obs;Cmd.EndRenderQuery(Q0);
        {FRDGBuilder G(Cmd);auto O=CreateStructuredBuffer(G,TEXT("Surface.Obstacles"),Obstacles);
        auto L=CreateStructuredBuffer(G,TEXT("Surface.Links"),Atlas.Links);
        auto A=AddSurfaceArrival(G,Atlas.Size,O,Seeds,L,Atlas.IterationBound(),SeedTickCost);
        G.QueueBufferExtraction(A,&Arr);G.QueueBufferExtraction(O,&Obs);G.Execute();}
        Cmd.EndRenderQuery(Q1);
        {FRDGBuilder G(Cmd);auto A=G.RegisterExternalBuffer(Arr),O=G.RegisterExternalBuffer(Obs);
        TArray<float> Zero;Zero.Init(0,N);auto C=CreateStructuredBuffer(G,TEXT("Surface.Zero"),Zero);
        for(int32 I=1;I<=Steps;++I)C=AddGrowthStep(G,Atlas.Size,O,A,C,I/60.f,1.f/60,FVector4f(-100,-100,0,0));
        AddEnqueueCopyPass(G,&RA,A,N*4);AddEnqueueCopyPass(G,&RC,C,N*4);G.Execute();}
        Cmd.EndRenderQuery(Q2);Cmd.SubmitAndBlockUntilGPUIdle();R.Ready=RA.IsReady()&&RC.IsReady();
        if(R.Ready){R.Arrival.SetNum(N);R.Coverage.SetNum(N);FMemory::Memcpy(R.Arrival.GetData(),RA.Lock(N*4),N*4);RA.Unlock();FMemory::Memcpy(R.Coverage.GetData(),RC.Lock(N*4),N*4);RC.Unlock();}
        uint64 A=0,B=0,C=0;if(RHIGetRenderQueryResult(Q0,A,true)&&RHIGetRenderQueryResult(Q1,B,true)&&RHIGetRenderQueryResult(Q2,C,true)){R.ArrivalGPUUs=B-A;R.UpdateGPUUs=C-B;}
    });FlushRenderingCommands();return R;
}
}
