#pragma once
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "LivingVinesExampleInput.generated.h"
class ALivingVineField;
/** Optional example-only mouse/keyboard input. The field itself never takes player input. */
UCLASS()
class LIVINGVINESRUNTIME_API ALivingVinesExampleInput : public AActor
{
 GENERATED_BODY()
public:
 ALivingVinesExampleInput();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
private:
 TWeakObjectPtr<ALivingVineField> StrokeField;
};

/** Camera-only sample mode; does not spawn a visible default pawn. */
UCLASS()
class LIVINGVINESRUNTIME_API ALivingVinesExampleGameMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ALivingVinesExampleGameMode(){DefaultPawnClass=nullptr;}
};
