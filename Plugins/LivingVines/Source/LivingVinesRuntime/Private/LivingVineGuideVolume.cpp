#include "LivingVineGuideVolume.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "VineGarden.h"
ALivingVineGuideVolume::ALivingVineGuideVolume()
{
    Box = CreateDefaultSubobject<UBoxComponent>(TEXT("GuideBounds"));
    RootComponent = Box;
    Box->SetBoxExtent(HalfExtent);
    Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Box->SetHiddenInGame(true);
    Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DirectionArrow"));
    Arrow->SetupAttachment(Box);
    Arrow->SetHiddenInGame(true);
}
void ALivingVineGuideVolume::OnConstruction(const FTransform &T)
{
    Super::OnConstruction(T);
    Box->SetBoxExtent(HalfExtent.GetAbs());
    Box->ShapeColor = Kind == ELivingVineGuideKind::Exclusion ? FColor(235, 65, 45)
                      : Kind == ELivingVineGuideKind::Density ? FColor(120, 210, 65)
                                                              : FColor(65, 170, 235);
    Arrow->SetArrowColor(Box->ShapeColor);
    Arrow->SetRelativeRotation(Direction.Rotation());
    Arrow->SetVisibility(Kind == ELivingVineGuideKind::Direction);
}
bool ALivingVineGuideVolume::Resolve(const AVineGarden &Field, FLivingVineGuide &G, FString &Error) const
{
    FVector FS = Field.GetActorScale3D(), GS = GetActorScale3D();
    if (FS.X <= 0 || !FMath::IsNearlyEqual(FS.X, FS.Y, .0001) || !FMath::IsNearlyEqual(FS.X, FS.Z, .0001) ||
        GS.GetMin() <= 0)
    {
        Error = TEXT("Guide/field scales must be positive; field must be uniform.");
        return false;
    }
    const FTransform F = Field.GetActorTransform(), T = GetActorTransform();
    G.Kind = Kind;
    G.Center = F.InverseTransformPosition(T.GetLocation());
    G.Rotation = (F.GetRotation().Inverse() * T.GetRotation()).Rotator();
    G.HalfExtent = HalfExtent * GS / FS.X;
    G.Direction = F.InverseTransformVectorNoScale(T.TransformVectorNoScale(Direction));
    G.Weight = Weight;
    G.DensityMultiplier = DensityMultiplier;
    G.BlendDistance = BlendDistance / FS.X;
    return G.Validate(Error);
}
