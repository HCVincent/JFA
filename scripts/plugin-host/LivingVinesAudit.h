#pragma once
#include "GameFramework/Actor.h"
#include "LivingVinesAudit.generated.h"
class ALivingVineField;
UCLASS()
class ALivingVinesAudit : public AActor {
 GENERATED_BODY()
public:
 ALivingVinesAudit();
 virtual void Tick(float DeltaSeconds) override;
private:
 UPROPERTY() TObjectPtr<ALivingVineField> A;
 UPROPERTY() TObjectPtr<ALivingVineField> B;
 FVector PointA,PointB;
 int Frame=0,Checks=0;bool Passed=true;float PausedTime=0;
 FString Report;
 FString FrameTimings=TEXT("frame,gpu_ms\n");
 void SupportTick();
 void ArtDirectionTick();
 void Check(bool Condition,const TCHAR* Message);
 float RootLife(ALivingVineField* Field);
 void BlueprintCall(ALivingVineField* Field,const TCHAR* Name,FVector Point);
};
