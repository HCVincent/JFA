#include "JFASurface.h"
#include <queue>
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
    GenericMesh=false;ActiveNodes=0;MeshPositions.Reset();MeshTriangles.Reset();TriangleCells.Reset();NodeTriangles.Reset();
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
    const int32 Count=GenericMesh?MeshTriangles.Num():Triangles.Num();
    for(int32 Face=0;Face<Count;++Face)
    {
        const FIntVector T=GenericMesh?MeshTriangles[Face]:Triangles[Face];
        const FVector A=GenericMesh?MeshPositions[T.X]:Frames[T.X].Position;
        const FVector E1=(GenericMesh?MeshPositions[T.Y]:Frames[T.Y].Position)-A,E2=(GenericMesh?MeshPositions[T.Z]:Frames[T.Z].Position)-A;
        FVector P=FVector::CrossProduct(Direction,E2);double Det=FVector::DotProduct(E1,P);
        if(FMath::Abs(Det)<1.e-8)continue;
        const FVector S=Origin-A,Q=FVector::CrossProduct(S,E1);
        const double U=FVector::DotProduct(S,P)/Det,V=FVector::DotProduct(Direction,Q)/Det,D=FVector::DotProduct(E2,Q)/Det;
        if(U<0||V<0||U+V>1||D<0||D>=Hit.Distance)continue;
        Hit.Distance=D;Hit.Position=Origin+Direction*D;
        // Nearest triangle vertex gives a valid cell even across the periodic seam.
        if(GenericMesh){Hit.Cell=TriangleCells[Face];continue;}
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
        auto A=AddSurfaceArrival(G,Atlas.Size,O,Seeds,L,Atlas.IterationBound(Obstacles,Seeds,SeedTickCost),SeedTickCost);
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

namespace JFA
{
int32 FSurfaceAtlas::IterationBound(const TArray<uint32>& Obstacles,const TArray<FSeed>& Seeds,float SeedTickCost) const
{
    // A BFS forest supplies feasible paths, never the shortest-path solution.
    // Any optimal path costs no more than a feasible one. Positive edge costs
    // therefore bound its edge count by (max feasible cost - min seed cost)/min edge.
    const int32 N=Frames.Num();
    TArray<double> Cost;Cost.Init(-1,N);TArray<int32> Queue;
    double MinBirth=DBL_MAX,MinEdge=DBL_MAX,MaxCost=0;
    for(const FSeed& S:Seeds)
    {
        int32 I=S.Y*Size.X+S.X;if(!Cost.IsValidIndex(I)||Obstacles[I])continue;
        double Birth=double(S.Pad)*SeedTickCost;MinBirth=FMath::Min(MinBirth,Birth);
        if(Cost[I]<0){Cost[I]=Birth;Queue.Add(I);}else Cost[I]=FMath::Min(Cost[I],Birth);
    }
    for(int32 Head=0;Head<Queue.Num();++Head)
    {
        int32 I=Queue[Head];MaxCost=FMath::Max(MaxCost,Cost[I]);
        for(int K=0;K<MaxLinks;++K)
        {
            const auto& L=Links[I*MaxLinks+K];if(L.Target<0||Obstacles[L.Target])continue;
            MinEdge=FMath::Min(MinEdge,double(L.Cost));
            if(Cost[L.Target]<0){Cost[L.Target]=Cost[I]+L.Cost;Queue.Add(L.Target);}
        }
    }
    if(Queue.IsEmpty()||MinEdge==DBL_MAX)return 0;
    return FMath::Min(N-1,FMath::CeilToInt((MaxCost-MinBirth)/MinEdge)+1);
}
void BuildSurfaceScene(const FSurfaceAtlas& A,int32 Scenario,TArray<FSeed>& Seeds,TArray<uint32>& O)
{
    const int W=A.Size.X/2,H=A.Size.Y;O.Init(0,A.Frames.Num());Seeds.Reset();
    auto Seed=[&](int Chart,float U,float V){Seeds.Add({Chart*W+FMath::Clamp(int(U*W),0,W-1),FMath::Clamp(int(V*H),0,H-1),Seeds.Num(),0});};
    if(Scenario==3)
    {
        Seed(0,.22f,.12f);
        for(int Y=0;Y<H;++Y)for(int X=0;X<W;++X)
        {
            float U=(X+.5f)/W,V=(Y+.5f)/H;
            bool Wall=V>.52&&V<.56&&U>.12&&U<.88&&!(U>.47&&U<.60);
            bool Ring=U>.70&&U<.92&&V>.72&&V<.91&&!(U>.74&&U<.88&&V>.76&&V<.87);
            O[Y*A.Size.X+X]=Wall||Ring;
        }
    }
    else {Seed(0,.22f,.10f);Seed(0,.72f,.17f);Seed(1,.30f,.08f);}
}
TArray<float> SurfaceEditDistances(const FSurfaceAtlas& A,int32 Start,const TArray<uint32>& O,float Limit,const TArray<FVector4f>* Held)
{
    TArray<float> D;D.Init(MAX_flt,A.Frames.Num());
    if(!D.IsValidIndex(Start)||O[Start])return D;
    using Item=std::pair<float,int32>;
    std::priority_queue<Item,std::vector<Item>,std::greater<Item>> Open;D[Start]=0;Open.emplace(0,Start);
    while(!Open.empty())
    {
        auto [Cost,I]=Open.top();Open.pop();if(Cost>D[I]||Cost>Limit)continue;
        for(int K=0;K<A.MaxLinks;++K)
        {
            auto L=A.Links[I*A.MaxLinks+K];if(L.Target<0||O[L.Target]||(Held&&(*Held)[L.Target].X<=0))continue;
            float Next=Cost+L.Cost;
            if(Next<=Limit&&Next<D[L.Target]){D[L.Target]=Next;Open.emplace(Next,L.Target);}
        }
    }
    return D; // Editing permissions only; GPU still computes authoritative growth arrival.
}
}
