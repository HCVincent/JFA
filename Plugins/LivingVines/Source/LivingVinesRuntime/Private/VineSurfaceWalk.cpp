#include "VineSurfaceWalk.h"
namespace LivingVinesShape {
static bool CanCross(const JFA::FSurfaceAtlas &A, TConstArrayView<uint32> O, int From, int To) {
  if (!O.IsValidIndex(To) || O[To]) return false;
  if (From == To) return true;
  // Triangle centres are joined only through a shared, unblocked edge node.
  for (int K = 0; K < 8; ++K) {
    int Edge = A.Links[From * 8 + K].Target;
    if (Edge < 0 || O[Edge]) continue;
    auto Faces = A.NodeTriangles[Edge];
    if (Faces.X == To || Faces.Y == To) return true;
  }
  return false;
}
TArray<FSurfaceSample> WalkSurface(const JFA::FSurfaceAtlas &A, TConstArrayView<uint32> O,
    TConstArrayView<FLivingVineGuide> Guides, const ULivingVineArtPreset *Art,
    FVector Start, int32 Cell, FVector Heading, float Length, float Radius,
    int32 RandomSeed, int32 MaxSamples) {
  TArray<FSurfaceSample> Out;
  if (!A.GenericMesh || !Art || !O.IsValidIndex(Cell) || O[Cell] || Length <= 0 ||
      MaxSamples < 2 || !A.MeshTriangles.IsValidIndex(Cell)) return Out;
  JFA::FSurfaceHit Hit;
  if (!A.ClosestPoint(Start, Hit, Cell)) return Out;
  Cell = Hit.Cell; FVector P = Hit.Position, N = A.Frames[Cell].Normal;
  Heading = FVector::VectorPlaneProject(Heading, N).GetSafeNormal();
  if (Heading.IsNearlyZero()) Heading = A.Frames[Cell].TangentU;
  Out.Add({P,N,Heading,Cell});
  FRandomStream Random(RandomSeed);
  // Low-pass seeded perturbation; no sine period, no frame-dependent noise.
  float Bend = 0, Target = 0; int NoiseStep = 0;
  const double Step = FMath::Min(double(Art->InternodeLength) * .5, double(A.WorldUnitsPerCell) * .2);
  if (Step < .01) return Out;
  double Travel = 0, NextSample = Art->InternodeLength;
  for (int I = 0; I < 8192 && Travel < Length && Out.Num() < MaxSamples; ++I) {
    if (NoiseStep++ % 9 == 0) Target = Random.FRandRange(-1.f,1.f);
    Bend = FMath::Lerp(Bend,Target,.15f);
    Heading = FVector::VectorPlaneProject(Heading,N).GetSafeNormal();
    FVector Side = FVector::CrossProduct(Heading,N).GetSafeNormal();
    FVector Aim = LivingVinesArt::GuideDirection(P,N,(Heading + Side * (Bend * Art->Meander * .22)).GetSafeNormal(),Art,Guides);
    bool Moved = false;
    // A few local detours at boundaries; never a global closest-face search.
    for (double Turn : {0., .35, -.35, .8, -.8}) {
      FVector D = (Aim + Side * Turn).GetSafeNormal();
      JFA::FSurfaceHit H;
      if (!A.ClosestPoint(P + D * FMath::Min(Step, double(Length)-Travel), H, Cell) ||
          !CanCross(A,O,Cell,H.Cell) ||
          !LivingVinesArt::SegmentAllowed(P,H.Position,Radius,Guides)) continue;
      double Dist = FVector::Distance(P,H.Position);
      if (Dist < Step * .2 || FVector::DotProduct(H.Position-P,Heading) < -Step*.1) continue;
      FVector NewN = A.Frames[H.Cell].Normal;
      FVector NewHeading = FVector::VectorPlaneProject(H.Position-P,NewN).GetSafeNormal();
      if (NewHeading.IsNearlyZero()) NewHeading = FVector::VectorPlaneProject(Aim,NewN).GetSafeNormal();
      Heading = (FVector::VectorPlaneProject(Heading,NewN)*.72 + NewHeading*.28).GetSafeNormal();
      Travel += Dist; P = H.Position; N = NewN; Cell = H.Cell; Moved = true;
      if (Travel >= NextSample) { Out.Add({P,N,Heading,Cell}); NextSample += Art->InternodeLength; }
      break;
    }
    if (!Moved) break;
  }
  return Out;
}
}
