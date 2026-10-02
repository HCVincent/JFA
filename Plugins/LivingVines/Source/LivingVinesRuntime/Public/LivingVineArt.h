#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "JFASurface.h"
#include "LivingVineArt.generated.h"

UENUM(BlueprintType)
enum class ELivingVineSkeletonMode : uint8 {
    Legacy,
    ContinuousSurfaceStudy,
    NaturalSurface
};
UENUM(BlueprintType)
enum class ELivingVineGuideKind : uint8
{
    Direction,
    Density,
    Exclusion
};
/** All lengths and positions are in field-local centimetres. */
USTRUCT(BlueprintType)
struct LIVINGVINESRUNTIME_API FLivingVineGuide
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide")
    ELivingVineGuideKind Kind = ELivingVineGuideKind::Direction;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide", meta = (MakeEditWidget))
    FVector Center = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide") FRotator Rotation = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide") FVector HalfExtent = FVector(100);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide") FVector Direction = FVector::UpVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide", meta = (ClampMin = "0", ClampMax = "4"))
    float Weight = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide", meta = (ClampMin = "0", ClampMax = "3"))
    float DensityMultiplier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guide",
              meta = (ClampMin = "0", ClampMax = "1000"))
    float BlendDistance = 40;
    bool Validate(FString &Error) const;
    float Influence(FVector P) const;
    bool Intersects(FVector A, FVector B, float Margin = 0) const;
};
/** Reusable morphology. GPU arrival/retreat remain authoritative. */
UCLASS(BlueprintType)
class LIVINGVINESRUNTIME_API ULivingVineArtPreset : public UDataAsset
{
    GENERATED_BODY()
  public:
    /** Opt-in study. Legacy preserves 0.6.0 maps and recorded recipes. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology")
    ELivingVineSkeletonMode SkeletonMode = ELivingVineSkeletonMode::Legacy;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology") FText Description;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "2", ClampMax = "12", Units = "cm"))
    float InternodeLength = 4;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "20", ClampMax = "2400", Units = "cm"))
    float MainLength = 850;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "8", ClampMax = "960", Units = "cm"))
    float SideLength = 290;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "8", ClampMax = "576", Units = "cm"))
    float TwigLength = 120;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "0.1", ClampMax = "5", Units = "cm"))
    float StemRadius = 1.5;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "0", ClampMax = "2"))
    float BranchDensity = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "3", ClampMax = "100", Units = "cm"))
    float LeafSpacing = 12;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "0", ClampMax = "3"))
    float LeafDensity = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology",
              meta = (ClampMin = "0.05", ClampMax = "3"))
    float LeafScale = 1;
    /** Opt-in volumetric leaf order; false preserves previous maps/recordings. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters")
    bool NaturalFoliage = false;
    /** Connected lateral/short-shoot canopy. Opt-in: historical recipes retain their geometry. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters")
    bool NaturalCanopy = false;
    /** Several exploring tips share the root budget; earlier branches cannot consume it first. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Morphology")
    bool ExploringGrowth = false;
    /** Contact-aware scaffold. Historical presets keep their previous generator. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact canopy") bool ContactCanopy = false;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact canopy", meta=(ClampMin="10", ClampMax="300", Units="cm"))
    float MaxUnsupportedLength = 110;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact canopy", meta=(ClampMin="0", ClampMax="2"))
    float ShootGravity = .85f;
    /** Branch-correlated leaf pose/tint. Last mesh in the leaf pool is reserved for terminal leaves. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters")
    bool OrganizedFoliage = false;
    /** Lateral axes spread first, then turn toward PreferredDirection. Zero preserves old recipes. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters", meta = (ClampMin = "0", ClampMax = "1"))
    float LateralUplift = 0;
    /** Gradually opens the last third of a branch into a sparse exploring tip. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters", meta = (ClampMin = "0", ClampMax = "1"))
    float TipLeafFalloff = 0;
    /** Relative spacing of mature blade centers within one root. Zero preserves legacy placement. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters", meta = (ClampMin = "0", ClampMax = "1"))
    float LeafSeparation = 0;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters", meta = (ClampMin = "0", ClampMax = "1.2"))
    float OutwardPitch = .65f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf clusters", meta = (ClampMin = "0", ClampMax = "1"))
    float ClusterStrength = .75f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth direction")
    FVector PreferredDirection = FVector::UpVector;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth direction",
              meta = (ClampMin = "0", ClampMax = "4"))
    float DirectionWeight = .35f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Growth direction",
              meta = (ClampMin = "0", ClampMax = "0.6"))
    float Meander = .12f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Development",
              meta = (ClampMin = "0.1", ClampMax = "4"))
    float GrowthRate = 1;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Development",
              meta = (ClampMin = "0", ClampMax = "4"))
    float BudDelay = .45f;
    bool Validate(FString &Error) const;
};
namespace LivingVinesArt
{
LIVINGVINESRUNTIME_API FVector GuideDirection(FVector P, FVector Normal, FVector Heading,
                                              const ULivingVineArtPreset *Preset,
                                              TConstArrayView<FLivingVineGuide> Guides);
LIVINGVINESRUNTIME_API float GuideDensity(FVector P, TConstArrayView<FLivingVineGuide> Guides);
LIVINGVINESRUNTIME_API bool SegmentAllowed(FVector A, FVector B, float Radius,
                                           TConstArrayView<FLivingVineGuide> Guides);
LIVINGVINESRUNTIME_API void ConstrainSupport(JFA::FSurfaceAtlas &Atlas, TArray<uint32> &Obstacles,
                                             TConstArrayView<FLivingVineGuide> Guides);
} // namespace LivingVinesArt
