#pragma once
#include "GameFramework/Actor.h"
#include "Math/Float16Color.h"
#include "LivingVinesAudit.generated.h"
class ALivingVineField;
class ULivingVineTimeline;
class ULevelSequencePlayer;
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
 void QualityTick();
 void BakeTick();
 void TimelineTick();
 UPROPERTY() TObjectPtr<ULivingVineTimeline> AuditTake;
 UPROPERTY() TObjectPtr<ULevelSequencePlayer> AuditSequence;
 struct FTimelineSample { float Time=0;TArray<FFloat16Color> State;TArray<FVector4f> Nodes;TArray<FVector2f> Keys;TArray<FTransform> Leaves;TArray<int32> LeafNodes;};
 TArray<FTimelineSample> TimelineSamples;
 FString TimelineCSV=TEXT("time,replay_state_max_error,node_count,leaf_count\n");

 UPROPERTY() TObjectPtr<AActor> BakeView;
 int32 BakeEarlyLeaves=0,BakeMatureLeaves=0,BakePartialLeaves=0;
 TArray<FFloat16Color> QualityPauseState;
 FVector2f QualityRetainedKey=FVector2f(-1,-1);float QualityRetainedAge=0;
 void Check(bool Condition,const TCHAR* Message);
 float RootLife(ALivingVineField* Field);
 void BlueprintCall(ALivingVineField* Field,const TCHAR* Name,FVector Point);
};
