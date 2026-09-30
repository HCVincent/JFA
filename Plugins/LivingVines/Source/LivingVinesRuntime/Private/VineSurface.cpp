#include "VineGarden.h"
#include "ProceduralMeshComponent.h"
#include "PCGComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "LivingVineSupportData.h"
#include "Components/StaticMeshComponent.h"

void AVineGarden::BuildSurfaceSupport()
{
    if(SurfaceAtlas.GenericMesh){Support->ClearAllMeshSections();StaticSupport->SetStaticMesh(DisplayMesh?DisplayMesh.Get():SupportData->SourceMesh.Get());return;}
    StaticSupport->SetStaticMesh(nullptr);
    // The visible support and ray picker share identical vertices and triangles.
    for(int Chart=0;Chart<2;++Chart)
    {
        TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> T;TArray<FProcMeshTangent> Tangents;
        for(int I=0;I<SurfaceAtlas.Frames.Num();++I)
        {
            const auto& F=SurfaceAtlas.Frames[I];P.Add(F.Position);N.Add(F.Normal);
            UV.Add(FVector2D(float(I%SurfaceAtlas.Size.X)/(SurfaceAtlas.Size.X/2)*5,float(I/SurfaceAtlas.Size.X)/SurfaceAtlas.Size.Y*7));
            Tangents.Add(FProcMeshTangent(F.TangentU,false));
        }
        for(auto Tri:SurfaceAtlas.Triangles)if((Tri.X%SurfaceAtlas.Size.X)/(SurfaceAtlas.Size.X/2)==Chart)T.Append({Tri.X,Tri.Z,Tri.Y});
        Support->CreateMeshSection_LinearColor(Chart,P,T,N,UV,{},Tangents,false);
        Support->SetMaterial(Chart,Chart==0?WallMaterial:BarkMaterial);
    }
}

void AVineGarden::RebuildSurface(FIntPoint Grid,const TArray<JFA::FSeed>& Seeds,const TArray<uint32>& Obstacles)
{
    if(SurfaceAtlas.GenericMesh){RebuildMeshSurface(Grid,Seeds,Obstacles);return;}
    double StartTime=FPlatformTime::Seconds();
    if(SurfaceAtlas.Size!=Grid){SurfaceAtlas.Build(Grid);BuildSurfaceSupport();}
    else if(Support->GetNumSections()==0)BuildSurfaceSupport();
    Foliage->CleanupLocalImmediate(true);
    Nodes.Reset();LeafTransforms.Reset();LeafNodes.Reset();
    TArray<FVector> Vertices,Normals,Centers;TArray<FVector2D> UV,StateUV,RadiusUV;
    TArray<int32> Triangles;TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
    const int W=Grid.X/2,H=Grid.Y;

    // Raised weathered inlays occupy exactly the blocked surface cells.
    // Their visible footprint uses the same cell extents as the propagation mask.
    TArray<FVector> OP,ON;TArray<FVector2D> OUV;TArray<int32> OT;TArray<FProcMeshTangent> OTa;
    for(int I=0;I<Obstacles.Num();++I)if(Obstacles[I])
    {
        int X=I%Grid.X,Y=I/Grid.X,C=X/W;
        int Base=OP.Num();
        for(FVector2D Offset:{FVector2D(0,0),FVector2D(1,0),FVector2D(0,1),FVector2D(1,1)})
        {
            auto F=SurfaceAtlas.Evaluate(C,(X%W+Offset.X)/W,(Y+Offset.Y)/H);
            OP.Add(F.Position+F.Normal*2);ON.Add(F.Normal);OUV.Add(FVector2D((X+Offset.X)*.13,(Y+Offset.Y)*.13));OTa.Add(FProcMeshTangent(F.TangentU,false));
        }
        OT.Append({Base,Base+2,Base+1,Base+1,Base+2,Base+3});
    }
    Support->CreateMeshSection_LinearColor(2,OP,OT,ON,OUV,{},OTa,false);
    Support->SetMaterial(2,BarkMaterial);
    auto Cell=[&](int Chart,FVector2D P)
    {
        if(Chart==1)P.X-=FMath::FloorToDouble(P.X);
        if(P.Y<0||P.Y>=1||(Chart==0&&(P.X<0||P.X>=1)))return -1;
        int X=Chart*W+FMath::Clamp(int(P.X*W),0,W-1),Y=FMath::Clamp(int(P.Y*H),0,H-1);
        int I=Y*Grid.X+X;return Obstacles[I]?-1:I;
    };
    auto SegmentClear=[&](int Chart,FVector2D A,FVector2D B)
    {
        int Previous=-1;
        for(int K=0;K<=8;++K){int I=Cell(Chart,FMath::Lerp(A,B,K/8.));if(I<0)return false;
            if(Previous>=0&&I%Grid.X!=Previous%Grid.X&&I/Grid.X!=Previous/Grid.X)
                if(Obstacles[(I/Grid.X)*Grid.X+Previous%Grid.X]||Obstacles[(Previous/Grid.X)*Grid.X+I%Grid.X])return false;
            Previous=I;}
        return true;
    };
    struct FBranch {int Chart;FVector2D UV;double Angle;float Radius;int Parent,Steps,Depth;float Distance,Birth;};
    TArray<FVector> Directions;
    TArray<float> Radii;
    for(const auto& Seed:Seeds)
    {
        const int SeedStart=Nodes.Num(),Limit=SeedStart+2048,Chart=Seed.X/W;
        FRandomStream R(7919+Seed.Id*971+ArtSeed);
        TArray<FBranch> Branches;
        const FVector2D Origin((Seed.X%W+.5)/W,(Seed.Y+.5)/H);
        // One continuous leader owns the attached base. No independent root spokes.
        const double LeaderAngle=UE_DOUBLE_PI*.5+R.FRandRange(-.24f,.24f);
        Branches.Add({Chart,Origin,LeaderAngle,float(R.FRandRange(1.35f,1.7f)),-1,174,0,0,float(Seed.Pad)/60.f});
        auto AppendPath=[&](const TArray<FVector2D>& Path,const TArray<int32>& Charts,const FBranch& Q)
        {
            int Prev=Q.Parent,PreviousRing=-1;float Dist=Q.Distance;
            for(int J=0;J<Path.Num()&&Nodes.Num()<Limit;++J)
            {
                int C=Cell(Charts[J],Path[J]);if(C<0)break;
                auto F=SurfaceAtlas.Evaluate(Charts[J],Path[J].X,Path[J].Y);
                float Progress=float(J)/FMath::Max(1,Path.Num()-1);
                float Radius=Q.Radius*FMath::Pow(FMath::Max(.025f,1-Progress),.72f);
                // A narrow buried tip becomes a short root collar, rather than a blunt cut tube.
                if(Q.Parent<0)Radius*=FMath::Lerp(.10f,1.f,FMath::SmoothStep(0.f,3.f,float(J)));
                else Radius*=FMath::Lerp(.12f,1.f,FMath::SmoothStep(0.f,5.f,float(J)));
                float ContactFade=FMath::SmoothStep(0.f,12.f,float(J));
                float Lift=Radius+.025f+ContactFade*.55f*FMath::Square(FMath::Sin(J*.10f+Q.Angle*3));
                FVector P=F.Position+F.Normal*Lift;
                // The first child rings lie inside the parent; they emerge gradually as a bud.
                if(Q.Parent>=0&&J<6)
                {
                    FVector Attached=Centers[Q.Parent]+Directions[Q.Parent]*(J*2.0);
                    P=FMath::Lerp(Attached,P,double(FMath::SmoothStep(0.f,6.f,float(J))));
                }
                if(J)Dist+=FVector::Distance(P,Centers[Prev]);
                auto Next=SurfaceAtlas.Evaluate(Charts[FMath::Min(J+1,Path.Num()-1)],Path[FMath::Min(J+1,Path.Num()-1)].X,Path[FMath::Min(J+1,Path.Num()-1)].Y).Position;
                FVector Direction=(J<Path.Num()-1?Next-F.Position:(Prev>=0?P-Centers[Prev]:F.TangentV)).GetSafeNormal();
                if(Q.Parent>=0&&J<6)Direction=FMath::Lerp(Directions[Q.Parent],Direction,double(FMath::SmoothStep(0.f,6.f,float(J)))).GetSafeNormal();
                if(Direction.IsNearlyZero())Direction=F.TangentV;
                FVector Side=FVector::CrossProduct(Direction,F.Normal).GetSafeNormal();
                if(Side.IsNearlyZero())Side=F.TangentU;
                FVector Up=FVector::CrossProduct(Side,Direction).GetSafeNormal();
                int Id=Nodes.Num();Nodes.Add(FVector4f(C%Grid.X+.5f,C/Grid.X+.5f,float(Prev),Q.Birth+Dist/100.f));Centers.Add(P);Directions.Add(Direction);Radii.Add(Radius);
                int Ring=Vertices.Num();const int Sides=12;
                for(int K=0;K<=Sides;++K)
                {
                    double A=K*UE_DOUBLE_PI*2/Sides;FVector N=Side*cos(A)+Up*sin(A);
                    Vertices.Add(P+N*Radius);Normals.Add(N);UV.Add(FVector2D(double(K)/Sides,Dist/36));
                    StateUV.Add(FVector2D((Id+.5)/8192.,.5));RadiusUV.Add(FVector2D(Radius,0));Colors.Add(FLinearColor::White);
                    Tangents.Add(FProcMeshTangent(-Side*sin(A)+Up*cos(A),false));
                }
                if(PreviousRing>=0)for(int K=0;K<Sides;++K)Triangles.Append({PreviousRing+K,PreviousRing+K+1,Ring+K,PreviousRing+K+1,Ring+K+1,Ring+K});
                else for(int K=1;K<Sides-1;++K)Triangles.Append({Ring,Ring+K+1,Ring+K});
                if(J>6&&J<Path.Num()-3&&J%3==0)
                {
                    FVector Out=(Side*((J/3)%2?1:-1)*.78+Direction*.38+F.Normal*.40).GetSafeNormal();
                    FQuat Rotation=FRotationMatrix::MakeFromXZ(Out,F.Normal).ToQuat();
                    float Scale=R.FRandRange(.54f,.86f)*(Q.Depth?.78f:1.f);
                    LeafTransforms.Add(FTransform(Rotation,P,FVector(Scale)));LeafNodes.Add(Id);
                }
                const bool Bud=Q.Depth==0&&(J==12||J==29||J==49||J==74||J==103||J==139);
                const bool Twig=Q.Depth==1&&(J==22||J==43);
                if(Bud||Twig)
                {
                    double Angle=FMath::Atan2(FVector::DotProduct(Direction,F.TangentV),FVector::DotProduct(Direction,F.TangentU));
                    double Turn=(Branches.Num()%2?1:-1)*R.FRandRange(.65f,1.12f);
                    Branches.Add({Charts[J],Path[J],Angle+Turn,Radius*(Bud?.53f:.46f),Id,Bud?R.RandRange(62,82):34,Q.Depth+1,Dist,float(Q.Birth+R.FRandRange(.32f,.62f))});
                }
                PreviousRing=Ring;Prev=Id;
            }
        };
        for(int B=0;B<Branches.Num()&&Nodes.Num()<Limit-48;++B)
        {
            FBranch Q=Branches[B];FVector2D P=Q.UV;double Angle=Q.Angle;
            if(Q.Parent>=0)
            {
                auto F=SurfaceAtlas.Evaluate(Q.Chart,P.X,P.Y);
                Angle=FMath::Atan2(FVector::DotProduct(Directions[Q.Parent],F.TangentV),FVector::DotProduct(Directions[Q.Parent],F.TangentU));
            }
            TArray<FVector2D> Path;TArray<int32> Charts;
            for(int J=0;J<Q.Steps;++J)
            {
                if(Cell(Q.Chart,P)<0)break;Path.Add(P);Charts.Add(Q.Chart);
                double Desired=Angle+.035*sin(J*.17+B*1.7)+R.FRandRange(-.065,.065);
                Desired=FMath::Lerp(Desired,Q.Angle,Q.Parent>=0&&J<12?.18:.025);
                bool Found=false;
                for(int K=0;K<13;++K)
                {
                    double A=Desired+(K?(K%2?1:-1)*((K+1)/2)*.20:0);
                    double Circum=Q.Chart==0?600:2*UE_DOUBLE_PI*90*(1-.26*P.Y);
                    FVector2D Next=P+FVector2D(cos(A)*4.2/Circum,sin(A)*4.2/(Q.Chart==0?800:720));
                    if(SegmentClear(Q.Chart,P,Next)){P=Next;Angle=A;Found=true;break;}
                }
                if(!Found)break;
            }
            AppendPath(Path,Charts,Q);
            // Retain explicit physical-contact leaders for the single-root passage study.
            // They emerge at DIFFERENT nodes along the common stem and share its GPU ancestry.
            const int MainCount=Nodes.Num()-SeedStart;
            if(B==0&&Seed.Id==0)for(int GoalChart=0;GoalChart<2;++GoalChart)
            {
                int Attach=SeedStart+FMath::Min(GoalChart?18:8,MainCount-1);
                if(Attach<=SeedStart)continue;
                int Start=int(Nodes[Attach].Y)*Grid.X+int(Nodes[Attach].X);
                TArray<int32> RoutePrev,Open;RoutePrev.Init(-2,Grid.X*H);RoutePrev[Start]=-1;Open.Add(Start);
                for(int Head=0;Head<Open.Num();++Head)for(int K=0;K<JFA::FSurfaceAtlas::MaxLinks;++K)
                {
                    int Next=SurfaceAtlas.Links[Open[Head]*8+K].Target;
                    if(Next>=0&&!Obstacles[Next]&&RoutePrev[Next]==-2){RoutePrev[Next]=Open[Head];Open.Add(Next);}
                }
                int Goal=int(.86*H)*Grid.X+GoalChart*W+int((GoalChart?.48:.63)*W);
                if(RoutePrev[Goal]==-2)continue;
                TArray<int32> Route;for(int I=Goal;I>=0;I=RoutePrev[I])Route.Insert(I,0);
                TArray<FVector2D> Guide;TArray<int32> GuideCharts;
                for(int I:Route){Guide.Add(FVector2D((I%W+.5)/W,(I/Grid.X+.5)/H));GuideCharts.Add((I%Grid.X)/W);}
                float Birth=Nodes[Attach].W+.45f;
                FBranch G{Chart,Origin,1.35,Radii[Attach]*.52f,Attach,Route.Num(),2,0,Birth};AppendPath(Guide,GuideCharts,G);
            }
        }
    }
    Vines->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UV,StateUV,RadiusUV,{},Colors,Tangents,false,false);
    Vines->SetMaterial(0,StemMID?static_cast<UMaterialInterface*>(StemMID.Get()):StemMaterial.Get());
    GenerateFoliage();
    UE_LOG(LogTemp,Display,TEXT("SURFACE_BUILD nodes=%d leaves=%d triangles=%d cpu_ms=%.3f"),Nodes.Num(),LeafTransforms.Num(),Triangles.Num()/3,(FPlatformTime::Seconds()-StartTime)*1000);
}
