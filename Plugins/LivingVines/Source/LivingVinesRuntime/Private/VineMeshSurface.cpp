#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "PCGComponent.h"
#include "ProceduralMeshComponent.h"
#include "VineDevelopment.h"
#include "VineGarden.h"
#include "VineSurfaceWalk.h"
#include "VineSpaceCompetition.h"
#include "VineIvyFoliage.h"
#include "VineExploringGrowth.h"
void AVineGarden::RebuildMeshSurface(FIntPoint Grid,
                                     const TArray<JFA::FSeed> &Seeds,
                                     const TArray<uint32> &Obstacles) {
  const auto *Art = ResolvedArt.Get();
  const bool Natural = Art && Art->SkeletonMode == ELivingVineSkeletonMode::NaturalSurface;
  const bool NaturalLeaves = Natural && Art->NaturalFoliage;
  const bool Canopy = NaturalLeaves && Art->NaturalCanopy;
  const bool Exploring = Canopy && Art->ExploringGrowth;
  const bool Contact = Exploring && Art->ContactCanopy;
  const double Started = FPlatformTime::Seconds();
  Foliage->CleanupLocalImmediate(true);
  Nodes.Reset();
  NodeSpheres.Reset();
  ContactDiagnostics.Reset();
  DevelopmentKeys.Reset();
  LeafTransforms.Reset();
  LeafNodes.Reset();
  LeafMeshIndices.Reset();
  LeafTints.Reset();
  TArray<FVector> P, N, Centers, Directions;
  TArray<float> Radii;
  TArray<FVector2D> UV, StateUV, RadiusUV;
  TArray<int> Tri;
  TArray<FIntPoint> RenderSegments;
  TArray<FProcMeshTangent> Tangents;
  TArray<FLinearColor> Colors;
  struct FBranch {
    int Cell, Parent, Steps, Depth;
    FVector Direction;
    float Radius, Birth, Length;
  };
  for (const auto &Seed : Seeds) {
    const int Start = Seed.Y * Grid.X + Seed.X;
    if (Start < 0 || Start >= SurfaceAtlas.ActiveNodes || Obstacles[Start])
      continue;
    const int RootBase = Nodes.Num();
    // Per-root competition preserves every other root's leaf identities when planting or clearing.
    TArray<FVector4f> BladeCenters;
    const int Limit = Nodes.Num() + 2048;
    FRandomStream Random(7919 + Seed.Id * 971 + ArtSeed);
    LivingVinesShape::FSpaceCompetition Space;
    if (Natural && !Exploring) Space.Initialize(SurfaceAtlas,Obstacles,ActiveGuides,Start,Art->MainLength,
      7919+Seed.Id*971+ArtSeed);
    TArray<FBranch> Branches;
    const auto SF = SurfaceAtlas.Frames[Start];
    FVector Up = FVector::VectorPlaneProject(FVector::UpVector, SF.Normal)
                     .GetSafeNormal();
    if (Up.IsNearlyZero())
      Up = SF.TangentU;
    if (Art) {
      FVector Preferred =
          FVector::VectorPlaneProject(Art->PreferredDirection, SF.Normal)
              .GetSafeNormal();
      if (!Preferred.IsNearlyZero())
        Up = Preferred;
      Up = LivingVinesArt::GuideDirection(SF.Position, SF.Normal, Up, Art,
                                          ActiveGuides);
    }
    Branches.Add({Start, -1, Art ? 2048 : 180, 0, Up,
                  Art ? float(Art->StemRadius * Random.FRandRange(.9f, 1.13f))
                      : float(Random.FRandRange(1.35f, 1.7f)),
                  float(Seed.Pad) / 60, Art ? Art->MainLength : 0});
    TArray<LivingVinesShape::FExploringBranch> Planned;
    TArray<TArray<int>> PlannedNodes;
    if(Exploring){
      const FVector* Root=RootPositions.Find(Seed.Id);
      auto Build=Contact?LivingVinesShape::BuildContactScaffold:LivingVinesShape::BuildExploringScaffold;
      Planned=Build(SurfaceAtlas,Obstacles,ActiveGuides,Art,
        Root?*Root:SF.Position,Start,Up,7919+Seed.Id*971+ArtSeed,2048);
      Branches.Reset();PlannedNodes.SetNum(Planned.Num());
      for(const auto& Plan:Planned){const auto& First=Plan.Samples[0];
        Branches.Add({First.Cell,-1,2048,Plan.Depth,First.Direction,Plan.Radius,float(Seed.Pad)/60,0});}
    }
    for (int B = 0; B < Branches.Num() && Nodes.Num() < Limit - 16; ++B) {
      auto Q = Branches[B];
      if(Exploring && Planned[B].ParentBranch>=0){const auto& Plan=Planned[B];
        if(!PlannedNodes[Plan.ParentBranch].IsValidIndex(Plan.ParentSample))continue;
        Q.Parent=PlannedNodes[Plan.ParentBranch][Plan.ParentSample];Q.Birth=Nodes[Q.Parent].W+Art->BudDelay;
      }
      const bool Spatial=Canopy&&!Contact&&Q.Depth>=2;
      TArray<int> Route;
      TSet<int> Used;
      int Cell = Q.Cell, Previous = INDEX_NONE;
      FVector Desired = Q.Direction;
      float Travel = 0;
      for (int J = 0; J < (Natural ? 0 : Q.Steps); ++J) {
        Route.Add(Cell);
        Used.Add(Cell);
        if (Art && Travel >= Q.Length)
          break;
        int Best = INDEX_NONE;
        double Score = -DBL_MAX;
        const auto &F = SurfaceAtlas.Frames[Cell];
        FVector LocalUp =
            FVector::VectorPlaneProject(FVector::UpVector, F.Normal)
                .GetSafeNormal();
        FVector Side = FVector::CrossProduct(Desired, F.Normal).GetSafeNormal();
        FVector Aim = (Desired +
                       Side * (.08 * sin(J * .14 + B * 1.8) +
                               Random.FRandRange(-.06f, .06f)) +
                       LocalUp * .025)
                          .GetSafeNormal();
        if (Art) {
          FVector Noise = Side * (Art->Meander * sin(J * .14 + B * 1.8));
          Aim = LivingVinesArt::GuideDirection(
              F.Position, F.Normal, (Desired + Noise).GetSafeNormal(), Art,
              ActiveGuides);
        }
        if (PlantDevelopment && Q.Parent >= 0 && J < 8)
          Aim = FMath::Lerp(Directions[Q.Parent], Aim,
                            FMath::SmoothStep(0.f, 8.f, float(J)))
                    .GetSafeNormal();
        for (int K = 0; K < 8; ++K) {
          int Next = SurfaceAtlas.Links[Cell * 8 + K].Target;
          if (Next < 0 || Next == Previous || Used.Contains(Next) ||
              Obstacles[Next] ||
              (Next >= SurfaceAtlas.MeshTriangles.Num() &&
               SurfaceAtlas.NodeTriangles[Next].Y < 0))
            continue;
          if (Art && !LivingVinesArt::SegmentAllowed(
                         F.Position, SurfaceAtlas.Frames[Next].Position,
                         Q.Radius + .025f, ActiveGuides))
            continue;
          FVector D =
              (SurfaceAtlas.Frames[Next].Position - F.Position).GetSafeNormal();
          double Value = FVector::DotProduct(D, Aim);
          if (Value > Score) {
            Score = Value;
            Best = Next;
          }
        }
        if (Best < 0 || (PlantDevelopment && Route.Num() > 12 && Score < .02))
          break;
        Desired =
            (Desired * .8 +
             (SurfaceAtlas.Frames[Best].Position - F.Position).GetSafeNormal() *
                 .2)
                .GetSafeNormal();
        Travel +=
            FVector::Distance(F.Position, SurfaceAtlas.Frames[Best].Position);
        Previous = Cell;
        Cell = Best;
      }
      if (!Natural && Route.Num() < 2)
        continue;
      TArray<FVector> Path;
      for (int I : Route)
        Path.Add(SurfaceAtlas.Frames[I].Position);
      if (!Natural && Q.Parent < 0)
        if (const FVector *Root = RootPositions.Find(Seed.Id))
          Path[0] = *Root;
      // Each smoothed point is reprojected only onto faces incident to its
      // graph sample. This prevents smoothing from jumping onto an unrelated
      // nearby shell.
      for (int Pass = 0; Pass < 5; ++Pass) {
        auto Old = Path;
        for (int J = 1; J < Path.Num() - 1; ++J) {
          JFA::FSurfaceHit Hit;
          if (SurfaceAtlas.ClosestPoint(
                  (Old[J - 1] + Old[J] * 2 + Old[J + 1]) * .25, Hit, Route[J]))
            if (!Art ||
                (LivingVinesArt::SegmentAllowed(Old[J - 1], Hit.Position,
                                                Q.Radius + .025f,
                                                ActiveGuides) &&
                 LivingVinesArt::SegmentAllowed(
                     Hit.Position, Old[J + 1], Q.Radius + .025f, ActiveGuides)))
              Path[J] = Hit.Position;
        }
      }
      if (Art && !Natural) {
        TArray<FVector> Sample;
        TArray<int> Cells;
        Sample.Add(Path[0]);
        Cells.Add(Route[0]);
        double Arc = 0, NextSample = Art->InternodeLength;
        for (int J = 1; J < Path.Num(); ++J) {
          double Len = FVector::Distance(Path[J - 1], Path[J]);
          while (Len > 1.e-6 && NextSample <= Arc + Len &&
                 NextSample <= Q.Length && Sample.Num() < 320) {
            FVector Point =
                FMath::Lerp(Path[J - 1], Path[J], (NextSample - Arc) / Len);
            JFA::FSurfaceHit H;
            if (SurfaceAtlas.ClosestPoint(Point, H, Route[J])) {
              Sample.Add(H.Position);
              Cells.Add(H.Cell);
            }
            NextSample += Art->InternodeLength;
          }
          Arc += Len;
        }
        Path = MoveTemp(Sample);
        Route = MoveTemp(Cells);
      }
      int Prev = Q.Parent, RingBefore = INDEX_NONE;
      if (Art && Art->SkeletonMode != ELivingVineSkeletonMode::Legacy) {
        if(Exploring){Path.Reset();Route.Reset();for(const auto& W:Planned[B].Samples){Path.Add(W.Position);Route.Add(W.Cell);}}
        else {
        FVector StartPoint = Q.Parent >= 0 ? Centers[Q.Parent] : SurfaceAtlas.Frames[Q.Cell].Position;
        if (Q.Parent < 0) if (const FVector *Root = RootPositions.Find(Seed.Id)) StartPoint = *Root;
        auto Walk = Natural
          ? LivingVinesShape::WalkNaturalSurface(SurfaceAtlas,Obstacles,ActiveGuides,Art,Space,
              StartPoint,Q.Cell,Q.Direction,Q.Length,Q.Radius,7919+Seed.Id*971+ArtSeed+B*104729,Q.Depth)
          : LivingVinesShape::WalkSurface(SurfaceAtlas,Obstacles,ActiveGuides,Art,
              StartPoint,Q.Cell,Q.Direction,Q.Length,Q.Radius,7919 + Seed.Id*971 + ArtSeed + B*104729);
        Path.Reset(); Route.Reset();
        for (const auto &W : Walk) { Path.Add(W.Position); Route.Add(W.Cell); }
        }
      }
      if(Spatial && Path.Num()>1){
        const FVector N0=SurfaceAtlas.Frames[Route[0]].Normal;
        const float BaseLift=FMath::Max(0.,FVector::DotProduct(Centers[Q.Parent]-Path[0],N0));
        FRandomStream ShootRandom(Seed.Id*917+ArtSeed+B*149);
        const float Lift=ShootRandom.FRandRange(Q.Depth==2?10.f:4.f,Q.Depth==2?22.f:10.f);
        for(int J=0;J<Path.Num();++J){
          float U=float(J)/FMath::Max(1,Path.Num()-1);
          Path[J]+=SurfaceAtlas.Frames[Route[J]].Normal*FMath::Min(34.f,BaseLift+Lift*FMath::Sin(U*PI*.5f));
        }
        Path[0]=Centers[Q.Parent];
      }
      float Distance = 0, LastLeaf = 0, LastBud = 0;
      float NextBud = Natural ? Random.FRandRange(Q.Depth ? 28.f : 45.f,Q.Depth ? 66.f : 100.f) : 0.f;
      if(Canopy)NextBud=Random.FRandRange(Q.Depth?15.f:30.f,Q.Depth?26.f:52.f);
      const int LeafSeed=int32(HashCombine(HashCombine(GetTypeHash(Seed.Id),GetTypeHash(ArtSeed)),GetTypeHash(B)));
      FRandomStream CanopyRandom(LeafSeed ^ 0x51A39);
      float BranchArc=0;for(int K=1;K<Path.Num();++K)BranchArc+=FVector::Distance(Path[K-1],Path[K]);
      FRandomStream LeafRandom(LeafSeed);
      float NextLeaf=NaturalLeaves?LeafRandom.FRandRange(.8f,1.35f)*Art->LeafSpacing:0.f;
      int LeafOrder=0;
      FVector FrameSide = Q.Parent>=0 ? FVector::CrossProduct(Directions[Q.Parent],SurfaceAtlas.Frames[Q.Cell].Normal).GetSafeNormal() : FVector::ZeroVector;
      FVector LastDirection = Q.Direction;
      for (int J = 0; J < Path.Num() && Nodes.Num() < Limit; ++J) {
        JFA::FSurfaceHit Hit;
        if (!SurfaceAtlas.ClosestPoint(Path[J], Hit, Route[J]))
          break;
        const auto F = SurfaceAtlas.Frames[Hit.Cell];
        float Progress = float(J) / FMath::Max(1, Path.Num() - 1);
        float Radius =
            Q.Radius * (Canopy ? (.20f+.80f*FMath::Pow(1-Progress,.85f)) : FMath::Pow(FMath::Max(.025f, 1 - Progress), .72f));
        Radius *= Natural && Q.Parent>=0 ? 1.f : FMath::Lerp(
            Q.Parent < 0 ? (Natural ? .32f : .10f) : .12f, 1.f,
            FMath::SmoothStep(0.f, Q.Parent < 0 ? 3.f : 5.f, float(J)));
        if(Contact)Radius=Planned[B].Samples[J].Radius;
        FVector Center = (Spatial||Contact)?Path[J]:Hit.Position + F.Normal * (Radius + .025f);
        if (Natural && !Contact && Q.Parent<0 && J==0) Center=Hit.Position-F.Normal*(Radius*.85f);
        if(Canopy && !Contact && Q.Parent<0 && J<4){
          // A planted leader emerges from the support; its first ring is fully
          // buried, so close views do not expose a cut cylinder end.
          const float Emerge=FMath::SmoothStep(0.f,3.f,float(J));
          Center=Hit.Position+F.Normal*FMath::Lerp(-Radius*1.3f,Radius+.025f,Emerge);
        }
        if (Q.Parent >= 0 && J == 0)
          Center = Centers[Q.Parent];
        if (Natural && !Contact && Q.Parent>=0 && J>0 && J<5) {
          const float Blend=FMath::SmoothStep(0.f,5.f,float(J));
          Center=FMath::Lerp(Centers[Q.Parent]+Directions[Q.Parent]*(J*Art->InternodeLength),Center,Blend);
        }
        FVector Direction =
            (J + 1 < Path.Num() ? Path[J + 1] - Path[J]
                                : (J ? Path[J] - Path[J - 1] : Q.Direction))
                .GetSafeNormal();
        if (Direction.IsNearlyZero())
          Direction = Q.Direction;
        if (PlantDevelopment && Q.Parent >= 0 && J < 6)
          Direction = FMath::Lerp(Directions[Q.Parent], Direction,
                                  FMath::SmoothStep(0.f, 6.f, float(J)))
                          .GetSafeNormal();
        FVector Side =
            FVector::CrossProduct(Direction, F.Normal).GetSafeNormal();
        if (Side.IsNearlyZero())
          Side = F.TangentU;
        if (Natural) {
          if (!FrameSide.IsNearlyZero()) Side=LivingVinesShape::TransportSide(LastDirection,Direction,FrameSide,F.Normal);
          FrameSide=Side;LastDirection=Direction;
        }
        FVector UpAxis = FVector::CrossProduct(Side, Direction).GetSafeNormal();
        if (Art &&
            !LivingVinesArt::SegmentAllowed(Prev >= 0 ? Centers[Prev] : Center,
                                            Center, Radius, ActiveGuides))
          break;
        if (J && Prev >= 0)
          Distance += FVector::Distance(Center, Centers[Prev]);
        if(Spatial && Prev>=0 && J>0){
          JFA::FSurfaceHit Block;
          const FVector Delta=Center-Centers[Prev];
          if(SurfaceAtlas.Raycast(Centers[Prev],Delta.GetSafeNormal(),Block)&&
             Block.Distance<Delta.Size()+Radius)break;
        }
        int Id = Nodes.Num();
        if(Exploring)PlannedNodes[B].Add(Id);
        const bool FreeNode=Contact?!Planned[B].Samples[J].Attached:Spatial&&(J>0||Nodes[Q.Parent].X<0);
        Nodes.Add(FVector4f(FreeNode?-1.f:Hit.Cell % Grid.X + .5f, Hit.Cell / Grid.X + .5f,
                            float(Prev), Q.Birth + Distance / 100));
        NodeSpheres.Add(FVector4f(FVector3f(Center),Radius));
        if(Contact)ContactDiagnostics.Add(FVector4f(float(Planned[B].Role),Planned[B].Samples[J].Attached?1.f:0.f,Planned[B].Samples[J].UnsupportedLength,Hit.Distance-Radius));
        DevelopmentKeys.Add(FVector2f(float(Seed.Id), float(Natural ? B*512+J : Id - RootBase)));
        Centers.Add(Center);
        Directions.Add(Direction);
        Radii.Add(Radius);
        const int Ring = P.Num(), Sides = 12;
        for (int K = 0; K <= Sides; ++K) {
          double A = K * UE_DOUBLE_PI * 2 / Sides;
          FVector Normal = Side * cos(A) + UpAxis * sin(A);
          FVector Vertex=Center+Normal*Radius;
          P.Add(Vertex);
          if (Natural && Q.Parent>=0 && J<5) {
            FVector ParentAxis=Centers[Q.Parent]+Directions[Q.Parent]*FVector::DotProduct(Vertex-Centers[Q.Parent],Directions[Q.Parent]);
            FVector ParentNormal=(Vertex-ParentAxis).GetSafeNormal();
            N.Add(FMath::Lerp(ParentNormal,Normal,FMath::SmoothStep(0.f,5.f,float(J))).GetSafeNormal());
          } else N.Add(Normal);
          UV.Add(FVector2D(double(K) / Sides, Distance / 36));
          StateUV.Add(PlantDevelopment
                          ? LivingVinesDevelopment::EncodeStemStateIndex(Id)
                          : FVector2D((Id + .5) / 8192., .5));
          RadiusUV.Add(FVector2D(Radius, 0));
          Tangents.Add(
              FProcMeshTangent(-Side * sin(A) + UpAxis * cos(A), false));
          Colors.Add(FLinearColor::White);
        }
        if (RingBefore >= 0) {
          if(Art&&Art->OrganizedFoliage)RenderSegments.Add(FIntPoint(RingBefore/13,Id));
          else for (int K = 0; K < Sides; ++K)
            Tri.Append({RingBefore + K, RingBefore + K + 1, Ring + K,
                        RingBefore + K + 1, Ring + K + 1, Ring + K});
        } else if (!Natural || Q.Parent<0)
          for (int K = 1; K < Sides - 1; ++K)
            Tri.Append({Ring, Ring + K + 1, Ring + K});
        const float Density =
            Art ? LivingVinesArt::GuideDensity(Hit.Position, ActiveGuides) : 1;
        const float TipDensity=NaturalLeaves?FMath::Lerp(1.f,.18f,Art->TipLeafFalloff*FMath::SmoothStep(.58f,1.f,Progress)):1.f;
        const bool FreeExplorer=Contact&&Planned[B].Role==LivingVinesShape::EShootRole::Explorer&&!Planned[B].Samples[J].Attached;
        const bool Leaf =
            NaturalLeaves ? (J>(Q.Depth?1:4) && J<Path.Num()-1 && Art->LeafDensity*Density>0 &&
              Distance-LastLeaf>=NextLeaf/FMath::Max(.01f,Art->LeafDensity*Density*TipDensity*(Q.Depth?1.12f:.48f)*(FreeExplorer?.35f:1.f)*
                 (Contact?LivingVinesFoliage::CanopyDensity(Center,Seed.Id+ArtSeed):(Canopy?1.f:LivingVinesFoliage::ClusterEnvelope(Distance,BranchArc,LeafSeed,Art->ClusterStrength))))) :
            Art ? (J > 6 && J < Path.Num() - 3 &&
                   Art->LeafDensity * Density > 0 &&
                   Distance - LastLeaf >=
                       Art->LeafSpacing /
                           FMath::Max(.01f, Art->LeafDensity * Density))
                : (J > 6 && J < Path.Num() - 3 && J % 3 == 0);
        if (Leaf) {
          if(NaturalLeaves){
            const int32 Identity=int32(HashCombine(GetTypeHash(LeafSeed),GetTypeHash(J)));
            auto Placement=LivingVinesFoliage::OrganizedLeaf(Center,Direction,Side,F.Normal,LeafOrder,Q.Depth,Progress,LeafSeed,Identity,Art->LeafScale,Art->OutwardPitch);
            if(Contact)Placement=LivingVinesFoliage::ContactLeaf(Center,Direction,Side,F.Normal,LeafOrder,Progress,LeafSeed,Identity,Art->LeafScale*(FreeExplorer?.62f:1.f));
            auto LT=Art->OrganizedFoliage?Placement.Transform:LivingVinesFoliage::AttachedLeaf(Center,Direction,Side,F.Normal,LeafOrder,Q.Depth,Progress,
              Identity,Art->LeafScale,Art->OutwardPitch,Canopy);
            ++LeafOrder;
            float Extent=LeafMesh?float(LeafMesh->GetBounds().Origin.Size()+LeafMesh->GetBounds().BoxExtent.Size()):18.f;
            for(const auto* Mesh:GetLeafMeshes())
              Extent=FMath::Max(Extent,float(Mesh->GetBounds().Origin.Size()+Mesh->GetBounds().BoxExtent.Size()));
            const auto Pool=GetLeafMeshes();
            const int32 MeshIndex=Placement.Terminal?FMath::Max(0,Pool.Num()-1):Placement.MatureVariant%FMath::Max(1,Pool.Num()-1);
            if(Contact&&Pool.IsValidIndex(MeshIndex)){
              // The bundled leaf kit has its petiole base at local zero. Match
              // physical length across silhouettes, rather than mesh-box scale.
              const auto Bounds=Pool[MeshIndex]->GetBounds();
              const float Length=FMath::Max(1.f,float(Bounds.Origin.X+Bounds.BoxExtent.X));
              LT.SetScale3D(LT.GetScale3D()*(12.f/Length));
            }
            FVector BladeCenter=Center;float BladeRadius=0;bool Spaced=true;
            if(Art->OrganizedFoliage&&!Contact&&Art->LeafSeparation>0&&Pool.IsValidIndex(MeshIndex)){
              const auto Bounds=Pool[MeshIndex]->GetBounds();
              BladeCenter=LT.TransformPosition(Bounds.Origin*LeafScaleMultiplier);
              BladeRadius=FMath::Min(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)*LT.GetScale3D().GetMax()*LeafScaleMultiplier;
              for(const auto& Existing:BladeCenters)if(FVector::DistSquared(BladeCenter,FVector(Existing))<FMath::Square((BladeRadius+Existing.W)*Art->LeafSeparation)){Spaced=false;break;}
            }
            if(Spaced&&LivingVinesArt::SegmentAllowed(Center,Center,(Extent+2.2f+LeafWindAmplitude)*LT.GetScale3D().GetMax()*LeafScaleMultiplier,ActiveGuides)){
              LeafTransforms.Add(LT);LeafNodes.Add(Id);
              if(Art->OrganizedFoliage){
                BladeCenters.Add(FVector4f(FVector3f(BladeCenter),BladeRadius));
                LeafMeshIndices.Add(MeshIndex);
                LeafTints.Add(Placement.Tint);
              }
            }
            LastLeaf=Distance;NextLeaf=LeafRandom.FRandRange(.7f,1.4f)*Art->LeafSpacing;
          }else{
          FVector Out = (Side * ((J / 3) % 2 ? 1 : -1) * .78 + Direction * .38 +
                         F.Normal * .4)
                            .GetSafeNormal();
          float Scale = Random.FRandRange(.54f, .86f) * (Q.Depth ? .78f : 1.f);
          if (Art)
            Scale *= Art->LeafScale;
          if (PlantDevelopment)
            Out = (Out + Direction * Random.FRandRange(-.18f, .18f) +
                   F.Normal * Random.FRandRange(-.08f, .16f))
                      .GetSafeNormal();
          FTransform LeafTransform(
              FRotationMatrix::MakeFromXZ(Out, F.Normal).ToQuat(), Center,
              FVector(Scale));
          float MeshBound = LeafMesh
                                ? LeafMesh->GetBounds().Origin.Size() +
                                      LeafMesh->GetBounds().BoxExtent.Size()
                                : 72;
          if (LeafMeshB)
            MeshBound = FMath::Max(
                MeshBound, float(LeafMeshB->GetBounds().Origin.Size() +
                                 LeafMeshB->GetBounds().BoxExtent.Size()));
          float Bound = (MeshBound +
                         (PlantDevelopment ? 2.2f + LeafWindAmplitude : 0.f)) *
                        Scale * LeafScaleMultiplier;
          if (!Art || LivingVinesArt::SegmentAllowed(Center, Center, Bound,
                                                     ActiveGuides)) {
            LeafTransforms.Add(LeafTransform);
            LeafNodes.Add(Id);
          }
          LastLeaf = Distance;
          }
        }
        const bool Bud = Natural
            ? (Q.Depth==0 && J>(Canopy?5:10) && Art->BranchDensity*Density>0 && Distance-LastBud>=NextBud/FMath::Max(.05f,Art->BranchDensity*Density)) :
            Art ? (Q.Depth == 0 && J > 8 && Art->BranchDensity * Density > 0 &&
                   Distance - LastBud >=
                       110 / FMath::Max(.05f, Art->BranchDensity * Density))
                : (Q.Depth == 0 && (J == 14 || J == 33 || J == 57 || J == 88 ||
                                    J == 124 || J == 157));
        const bool Twig = Natural
            ? ((Q.Depth==1 || (Canopy && Q.Depth==2)) && J>(Canopy?3:8) && Art->BranchDensity*Density>0 && Distance-LastBud>=NextBud/FMath::Max(.05f,Art->BranchDensity*Density)) :
            Art ? (Q.Depth == 1 && J > 8 && Art->BranchDensity * Density > 0 &&
                   Distance - LastBud >=
                       90 / FMath::Max(.05f, Art->BranchDensity * Density))
                : (Q.Depth == 1 && (J == 22 || J == 43));
        if (!Exploring && (Bud || Twig)) {
          // Interleave spreading scaffold branches with shorter bearing axes.
          // A small branch leaves room for the next crown instead of making
          // every primary bud another equally long horizontal shelf.
          const bool ShortAxis=Canopy && Bud && CanopyRandom.FRand()<.45f;
          FVector Heading = (Direction + Side * ((Natural ? (Random.FRand()>.46f?1:-1) : (Branches.Num()%2?1:-1)) *
                                                 Random.FRandRange(Natural?.6f:.9f, 1.6f)))
                                .GetSafeNormal();
          if(Canopy){
            const float Sign=Random.FRand()>.5f?1.f:-1.f;
            Heading=(Direction*Random.FRandRange(ShortAxis?.8f:.25f,ShortAxis?1.3f:.65f)+Side*Sign*Random.FRandRange(.75f,1.2f)).GetSafeNormal();
          }
          Branches.Add(
              {Hit.Cell, Id, Art ? 2048 : (Bud ? Random.RandRange(62, 82) : 34),
               Q.Depth + 1, Heading, Radius * (Canopy ? (Bud?(ShortAxis?.48f:.66f):.57f) : (Bud ? .53f : .46f)),
               float(Nodes[Id].W +
                     (Art ? Art->BudDelay : Random.FRandRange(.32f, .62f))),
               float(Art ? (Bud ? Art->SideLength : Art->TwigLength) * (Natural ? Random.FRandRange(.55f,1.f) : 1.f)*(Canopy&&Q.Depth==2?.4f:1.f)*(ShortAxis?.42f:1.f) : 0)});
          LastBud = Distance;
          if (Natural) NextBud=Canopy?Random.FRandRange(Q.Depth?15.f:30.f,Q.Depth?26.f:52.f):Random.FRandRange(Q.Depth?28.f:40.f,Q.Depth?66.f:95.f);
          if(Canopy && Bud)NextBud*=ShortAxis?.7f:1.25f;
        }
        Prev = Id;
        RingBefore = Ring;
      }
    }
  }
  // Keep the original node rings first: picking, leaf attachment and GPU identity
  // address those exact endpoints. Rendering alone receives cubic subdivisions.
  for(auto Edge:RenderSegments){
    const int A=Edge.X,B=Edge.Y;int Before=A*13;
    const float Len=FVector::Distance(Centers[A],Centers[B]);
    for(int Step=1;Step<=4;++Step){
      const float T=Step*.25f;int Ring=B*13;
      if(Step<4){
        Ring=P.Num();const FVector Linear=FMath::Lerp(Centers[A],Centers[B],T);
        FVector Offset=FMath::CubicInterp(Centers[A],Directions[A]*Len,Centers[B],Directions[B]*Len,T)-Linear;
        Offset=Offset.GetClampedToMaxSize(FMath::Min(.6f,Len*.12f));
        // A checked contact skeleton is not subsequently bent through its support.
        if(Contact)Offset=FVector::ZeroVector;
        if(!LivingVinesArt::SegmentAllowed(Linear,Linear+Offset,FMath::Lerp(Radii[A],Radii[B],T),ActiveGuides))Offset=FVector::ZeroVector;
        for(int K=0;K<=12;++K){const int IA=A*13+K,IB=B*13+K;
          P.Add(FMath::Lerp(P[IA],P[IB],T)+Offset);
          N.Add(FMath::Lerp(N[IA],N[IB],T).GetSafeNormal());
          UV.Add(FMath::Lerp(UV[IA],UV[IB],T));
          const FVector2D StateCoordinate=T<.5f?StateUV[IA]:StateUV[IB];
          StateUV.Add(StateCoordinate);
          RadiusUV.Add(FMath::Lerp(RadiusUV[IA],RadiusUV[IB],T));
          Tangents.Add(FProcMeshTangent(FMath::Lerp(Tangents[IA].TangentX,Tangents[IB].TangentX,T).GetSafeNormal(),false));
          Colors.Add(FLinearColor::White);
        }
      }
      for(int K=0;K<12;++K)Tri.Append({Before+K,Before+K+1,Ring+K,Before+K+1,Ring+K+1,Ring+K});
      Before=Ring;
    }
  }
  Vines->CreateMeshSection_LinearColor(0, P, Tri, N, UV, StateUV, RadiusUV, {},
                                       Colors, Tangents, false, false);
  Vines->SetMaterial(0, StemMID
                            ? static_cast<UMaterialInterface *>(StemMID.Get())
                            : StemMaterial.Get());
  GenerateFoliage();
  UE_LOG(LogTemp, Display,
         TEXT("MESH_SURFACE_BUILD nodes=%d leaves=%d triangles=%d cpu_ms=%.3f"),
         Nodes.Num(), LeafTransforms.Num(), Tri.Num() / 3,
         (FPlatformTime::Seconds() - Started) * 1000);
}
