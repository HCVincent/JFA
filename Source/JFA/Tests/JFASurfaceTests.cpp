#include "JFASurface.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASurfaceCoordinates,"JFA.Surface.CoordinatesAndPicking",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FJFASurfaceCoordinates::RunTest(const FString&)
{
    using namespace JFA;FSurfaceAtlas A;TestTrue(TEXT("valid surface atlas"),A.Build({32,24},false));
    auto Floor=A.Evaluate(0,.5,.1),Wall=A.Evaluate(0,.5,.8),L=A.Evaluate(1,0,.4),R=A.Evaluate(1,1,.4);
    TestTrue(TEXT("floor normal up"),Floor.Normal.Equals(FVector::UpVector,1.e-5));
    TestTrue(TEXT("wall normal faces outward"),Wall.Normal.Equals(FVector(0,-1,0),1.e-5));
    TestTrue(TEXT("wall height above floor"),Wall.Position.Z>300);
    TestTrue(TEXT("trunk seam positions coincide"),L.Position.Equals(R.Position,1.e-5));
    TestTrue(TEXT("trunk seam normals coincide"),L.Normal.Equals(R.Normal,1.e-5));
    bool Ortho=true,Symmetric=true,Isolated=true;
    for(int I=0;I<A.Frames.Num();++I){auto F=A.Frames[I];Ortho &= FMath::Abs(FVector::DotProduct(F.Normal,F.TangentU))<1.e-5&&FMath::Abs(F.Normal.Size()-1)<1.e-5;
    for(int K=0;K<A.MaxLinks;++K){auto E=A.Links[I*A.MaxLinks+K];if(E.Target<0)continue;bool Back=false;
    for(int J=0;J<A.MaxLinks;++J){auto B=A.Links[E.Target*A.MaxLinks+J];Back|=B.Target==I&&FMath::IsNearlyEqual(B.Cost,E.Cost);}
    Symmetric&=Back;Isolated&=(I%A.Size.X<16)==(E.Target%A.Size.X<16);}}
    TestTrue(TEXT("orthonormal surface frames"),Ortho);TestTrue(TEXT("symmetric positive metric edges"),Symmetric);TestTrue(TEXT("atlas packing cannot connect unrelated surfaces"),Isolated);
    FSurfaceHit H;
    TestTrue(TEXT("wall ray hits"),A.Raycast(FVector(-300,-500,300),FVector(0,1,0),H));
    TestTrue(TEXT("wall ray returns wall point"),FMath::Abs(H.Position.Y-42)<.001&&H.Cell%A.Size.X<16);
    TestTrue(TEXT("trunk ray hits nearest side"),A.Raycast(FVector(500,-100,300),FVector(-1,0,0),H));
    TestTrue(TEXT("trunk hit belongs to trunk"),H.Cell%A.Size.X>=16&&H.Position.X>100);
    TestFalse(TEXT("outward ray does not select behind camera"),A.Raycast(FVector(500,-100,300),FVector(1,0,0),H));
    TArray<uint32> ClearCells;ClearCells.Init(0,A.Frames.Num());
    int SeamCell=8*A.Size.X+16;auto Dist=SurfaceEditDistances(A,SeamCell,ClearCells,3.f);
    TestTrue(TEXT("edit brush crosses only periodic trunk seam"),Dist[8*A.Size.X+31]<2&&Dist[8*A.Size.X+15]==MAX_flt);
    TArray<FVector4f> Held;Held.Init(FVector4f(0,0,0,0),A.Frames.Num());Held[SeamCell].X=Held[8*A.Size.X+31].X=1;Held[2].X=1;
    auto Region=SurfaceEditDistances(A,SeamCell,ClearCells,MAX_flt,&Held);
    TestTrue(TEXT("held flood crosses seam and leaves independent island closed"),Region[8*A.Size.X+31]<2&&Region[2]==MAX_flt);
    TestTrue(TEXT("explicit physical portal"),A.AddPortal(A.FloorPortal,A.TrunkPortal));
    TestFalse(TEXT("invalid atlas rejected"),A.Build({7,4}));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FJFASurfaceGPU,"JFA.Surface.MetricArrivalGPU",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FJFASurfaceGPU::RunTest(const FString&)
{
    using namespace JFA;FString CSV=TEXT("case,nodes,iterations,max_error,rms_error,arrival_gpu_us,updates_gpu_us\n");
    auto Check=[&](const TCHAR* Name,const FSurfaceAtlas& A,const TArray<uint32>& O,const TArray<FSeed>& Seeds,int Steps,float BirthCost=0.f)
    {
        // Independent label-setting Dijkstra: double distances, no ping-pong relaxation.
        int N=A.Frames.Num();TArray<double>D;D.Init(1.e20,N);TArray<bool> Done;Done.Init(false,N);
        for(auto S:Seeds)if(S.X>=0&&S.Y>=0&&S.X<A.Size.X&&S.Y<A.Size.Y&&!O[S.Y*A.Size.X+S.X])D[S.Y*A.Size.X+S.X]=FMath::Min(D[S.Y*A.Size.X+S.X],double(FMath::Max(0,S.Pad)*BirthCost));
        for(int Iter=0;Iter<N;++Iter){int Best=-1;for(int I=0;I<N;++I)if(!Done[I]&&(Best<0||D[I]<D[Best]))Best=I;
            if(Best<0||D[Best]>1.e19)break;Done[Best]=true;
            for(int K=0;K<A.MaxLinks;++K){auto E=A.Links[Best*A.MaxLinks+K];if(E.Target>=0&&!O[E.Target])D[E.Target]=FMath::Min(D[E.Target],D[Best]+E.Cost);}}
        auto R=ReadbackSurfaceGrowth(A,O,Seeds,Steps,BirthCost);TestTrue(TEXT("actual D3D12 surface readback"),R.Ready);
        double Max=0,Sum=0;int Count=0,Bad=0;
        if(R.Ready)for(int I=0;I<N;++I){if((D[I]>1.e19)!=(R.Arrival[I]>1.e19))++Bad;
            if(D[I]<1.e19){double E=FMath::Abs(D[I]-R.Arrival[I]);Max=FMath::Max(Max,E);Sum+=E*E;++Count;}
            if((D[I]>1.e19||O[I])&&R.Coverage[I]!=0)++Bad;
            if(!FMath::IsFinite(R.Coverage[I])||R.Coverage[I]<0||R.Coverage[I]>1)++Bad;}
        TestEqual(TEXT("unreachable obstacle and bounded coverage invariants"),Bad,0);TestTrue(TEXT("metric GPU arrival error <=0.002"),Max<=.002);
        CSV+=FString::Printf(TEXT("%s,%d,%d,%.9f,%.9f,%.3f,%.3f\n"),Name,N,A.IterationBound(O,Seeds,BirthCost),Max,FMath::Sqrt(Sum/FMath::Max(1,Count)),R.ArrivalGPUUs,R.UpdateGPUUs);return R;
    };
    TArray<FSeed> SeedsForRuntime;FSurfaceAtlas A;A.Build({24,16},false);TArray<uint32> O;O.Init(0,A.Frames.Num());
    auto Detached=Check(TEXT("disconnected_charts"),A,O,{{5,2,0,0}},240);
    if(Detached.Ready)TestTrue(TEXT("trunk unreachable without physical portal"),Detached.Arrival[A.TrunkPortal]>1.e19);
    auto Seam=Check(TEXT("periodic_trunk_seam"),A,O,{{12,8,0,0}},240);
    if(Seam.Ready)TestTrue(TEXT("seam neighbor reached by short surface edge"),Seam.Arrival[8*24+23]<2);
    A.AddPortal(A.FloorPortal,A.TrunkPortal);
    auto Connected=Check(TEXT("physical_portal_wall_and_trunk"),A,O,{{11,2,0,0}},360);
    if(Connected.Ready){TestTrue(TEXT("wall reached continuously from ground"),Connected.Coverage[14*24+5]>.9f);TestTrue(TEXT("trunk reached through portal"),Connected.Coverage[10*24+18]>.9f);}
    O[A.TrunkPortal]=1;auto Blocked=Check(TEXT("blocked_portal"),A,O,{{11,2,0,0}},240);
    if(Blocked.Ready)TestTrue(TEXT("blocked portal cannot leak into trunk"),Blocked.Arrival[10*24+18]>1.e19);
    O.Init(0,A.Frames.Num());for(int X=0;X<12;++X)O[7*24+X]=1;
    auto Wall=Check(TEXT("sealed_wall_band"),A,O,{{5,2,0,0}},240);
    if(Wall.Ready)TestTrue(TEXT("sealed band blocks upper wall"),Wall.Arrival[12*24+5]>1.e19);
    O[7*24+9]=0;Check(TEXT("wall_gap"),A,O,{{5,2,0,0}},240);
    Check(TEXT("no_seeds"),A,O,{},120);
    A.Build({18,10},false);O.Init(0,A.Frames.Num());auto Late=Check(TEXT("late_trunk_seed"),A,O,{{9,5,0,180}},60,16.f/60);
    if(Late.Ready)TestEqual(TEXT("unborn seed cannot grow early"),Late.Coverage[5*18+9],0.f);
    A.Build({128,96},true);BuildSurfaceScene(A,3,SeedsForRuntime,O);
    Check(TEXT("runtime_resolution_portal_gap"),A,O,SeedsForRuntime,1,128.f/192.f*.4f);
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("JFA")),true);
    FFileHelper::SaveStringToFile(CSV,*(FPaths::ProjectSavedDir()/TEXT("JFA/surface-gpu.csv")));return true;
}
