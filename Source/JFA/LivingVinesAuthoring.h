#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LivingVinesAuthoring.generated.h"
UCLASS()
class JFA_API ULivingVinesAuthoring : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Development") static bool CreateExampleBlueprint();
};
