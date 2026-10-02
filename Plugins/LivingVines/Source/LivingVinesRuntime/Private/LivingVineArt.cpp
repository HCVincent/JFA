#include "LivingVineArt.h"
bool FLivingVineGuide::Validate(FString &Error) const
{
    if (Center.ContainsNaN() || Center.GetAbsMax() > 100000 || Rotation.ContainsNaN() ||
        HalfExtent.ContainsNaN() || HalfExtent.GetMin() <= 0 || HalfExtent.GetMax() > 100000 ||
        Direction.ContainsNaN() || !FMath::IsFinite(Weight) || Weight < 0 || Weight > 4 ||
        !FMath::IsFinite(DensityMultiplier) || DensityMultiplier < 0 || DensityMultiplier > 3 ||
        !FMath::IsFinite(BlendDistance) || BlendDistance < 0 || BlendDistance > 1000 ||
        static_cast<uint8>(Kind) > 2 || (Kind == ELivingVineGuideKind::Direction && Direction.IsNearlyZero()))
    {
        Error = TEXT("Guide requires finite local coordinates, positive box extents, direction, weight0..4, "
                     "density0..3 and blend0..1000cm.");
        return false;
    }
    return true;
}
float FLivingVineGuide::Influence(FVector P) const
{
    FVector Q = Rotation.Quaternion().UnrotateVector(P - Center).GetAbs() - HalfExtent;
    double D = FVector(FMath::Max(0., Q.X), FMath::Max(0., Q.Y), FMath::Max(0., Q.Z)).Size();
    return D <= 0 ? 1 : BlendDistance > 0 ? 1 - FMath::SmoothStep(0.f, BlendDistance, float(D)) : 0;
}
bool FLivingVineGuide::Intersects(FVector A, FVector B, float Margin) const
{
    const FQuat R = Rotation.Quaternion();
    A = R.UnrotateVector(A - Center);
    B = R.UnrotateVector(B - Center);
    FVector D = B - A, E = HalfExtent + FVector(FMath::Max(0.f, Margin));
    double Lo = 0, Hi = 1;
    for (int K = 0; K < 3; ++K)
    {
        if (FMath::Abs(D[K]) < 1.e-10)
        {
            if (A[K] < -E[K] || A[K] > E[K])
                return false;
        }
        else
        {
            double X = (-E[K] - A[K]) / D[K], Y = (E[K] - A[K]) / D[K];
            if (X > Y)
                Swap(X, Y);
            Lo = FMath::Max(Lo, X);
            Hi = FMath::Min(Hi, Y);
            if (Lo > Hi)
                return false;
        }
    }
    return true;
}
bool ULivingVineArtPreset::Validate(FString &Error) const
{
    const float Values[] = {InternodeLength, MainLength,  SideLength,  TwigLength, StemRadius,
                            BranchDensity,   LeafSpacing, LeafDensity, LeafScale,  DirectionWeight,
                            Meander,         GrowthRate,  BudDelay, OutwardPitch, ClusterStrength, LateralUplift, TipLeafFalloff, LeafSeparation, MaxUnsupportedLength, ShootGravity};
    for (float V : Values)
        if (!FMath::IsFinite(V))
        {
            Error = TEXT("Preset has non-finite parameter.");
            return false;
        }
    if (static_cast<uint8>(SkeletonMode)>2 || InternodeLength < 2 || InternodeLength > 12 || MainLength < 20 ||
        MainLength > InternodeLength * 300 || SideLength < 8 || SideLength > InternodeLength * 80 ||
        TwigLength < 8 || TwigLength > InternodeLength * 48 || StemRadius < .1 || StemRadius > 5 ||
        BranchDensity < 0 || BranchDensity > 2 || LeafSpacing < 3 || LeafSpacing > 100 || LeafDensity < 0 ||
        LeafDensity > 3 || LeafScale < .05 || LeafScale > 3 || PreferredDirection.ContainsNaN() ||
        PreferredDirection.IsNearlyZero() || DirectionWeight < 0 || DirectionWeight > 4 || Meander < 0 ||
        Meander > .6 || GrowthRate < .1 || GrowthRate > 4 || BudDelay < 0 || BudDelay > 4 ||
        OutwardPitch < 0 || OutwardPitch > 1.2 || ClusterStrength < 0 || ClusterStrength > 1 ||
        (NaturalFoliage && SkeletonMode != ELivingVineSkeletonMode::NaturalSurface) ||
        (NaturalCanopy && !NaturalFoliage) || (OrganizedFoliage && !NaturalFoliage) ||
        (ExploringGrowth && !NaturalCanopy) ||
        (ContactCanopy && (!ExploringGrowth || !OrganizedFoliage)) ||
        MaxUnsupportedLength<10 || MaxUnsupportedLength>300 || ShootGravity<0 || ShootGravity>2 ||
        LateralUplift<0 || LateralUplift>1 || TipLeafFalloff<0 || TipLeafFalloff>1 || LeafSeparation<0 || LeafSeparation>1)
    {
        Error = TEXT("Invalid preset range or ancestor budget: main<=300, side<=80, twig<=48 internodes.");
        return false;
    }
    return true;
}
namespace LivingVinesArt
{
FVector GuideDirection(FVector P, FVector N, FVector Heading, const ULivingVineArtPreset *Preset,
                       TConstArrayView<FLivingVineGuide> Guides)
{
    FVector Sum = Heading.GetSafeNormal();
    if (Preset)
        Sum += FVector::VectorPlaneProject(Preset->PreferredDirection, N).GetSafeNormal() *
               Preset->DirectionWeight;
    for (const auto &G : Guides)
        if (G.Kind == ELivingVineGuideKind::Direction)
            Sum += FVector::VectorPlaneProject(G.Direction, N).GetSafeNormal() * G.Weight * G.Influence(P);
    FVector R = FVector::VectorPlaneProject(Sum, N).GetSafeNormal();
    return R.IsNearlyZero() ? Heading.GetSafeNormal() : R;
}
float GuideDensity(FVector P, TConstArrayView<FLivingVineGuide> Guides)
{
    float D = 1;
    for (const auto &G : Guides)
        if (G.Kind == ELivingVineGuideKind::Density)
            D *= FMath::Lerp(1.f, G.DensityMultiplier, G.Influence(P));
    return FMath::Clamp(D, 0.f, 3.f);
}
bool SegmentAllowed(FVector A, FVector B, float Radius, TConstArrayView<FLivingVineGuide> Guides)
{
    for (const auto &G : Guides)
        if (G.Kind == ELivingVineGuideKind::Exclusion && G.Intersects(A, B, Radius))
            return false;
    return true;
}
void ConstrainSupport(JFA::FSurfaceAtlas &A, TArray<uint32> &O, TConstArrayView<FLivingVineGuide> Guides)
{
    for (int I = 0; I < A.Frames.Num(); ++I)
    {
        if (!SegmentAllowed(A.Frames[I].Position, A.Frames[I].Position, 0, Guides))
            O[I] = 1;
        for (int K = 0; K < A.MaxLinks; ++K)
        {
            auto &L = A.Links[I * A.MaxLinks + K];
            if (L.Target >= 0 &&
                (O[I] || !SegmentAllowed(A.Frames[I].Position, A.Frames[L.Target].Position, 0, Guides)))
                L = JFA::FSurfaceLink();
        }
    }
    // Both directions are checked independently against the same closed volume; no edge survives a thin
    // boundary.
    for (int I = 0; I < A.Frames.Num(); ++I)
        for (int K = 0; K < A.MaxLinks; ++K)
        {
            auto &L = A.Links[I * A.MaxLinks + K];
            if (L.Target >= 0 && O[L.Target])
                L = JFA::FSurfaceLink();
        }
}
} // namespace LivingVinesArt
