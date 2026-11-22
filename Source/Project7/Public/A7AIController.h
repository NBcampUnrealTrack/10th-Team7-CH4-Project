#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "A7AIController.generated.h"

class UAISenseConfig_Sight;

UCLASS()
class PROJECT7_API AA7AIController : public AAIController
{
	GENERATED_BODY()

public:

	AA7AIController();

	// 대상에게 접근 (몬스터의 AttackRange 안에 들어오면 멈춤)
	UFUNCTION(BlueprintCallable, Category = "AI|Move")
	void MoveToTarget(AActor* Target);

	// Blackboard에 만들어야 하는 Object 키 이름 (플레이어를 감지하면 여기에 저장됨)
	static const FName TargetActorKey;

	// Blackboard에 만들어야 하는 Vector 키 이름 (플레이어를 놓쳤을 때 마지막으로 본 위치가 저장됨)
	static const FName LastKnownLocationKey;

protected:

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

private:

	// 시야에 들어오거나 사라질 때 호출
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	// 대상을 발견 → 추적 시작
	void AcquireTarget(AActor* NewTarget);

	// 대상을 놓침 → 마지막 위치를 수색하러 이동 (BT 수색 가지)
	void LoseTarget(const FVector& LastSeenLoc);

	UPROPERTY(VisibleAnywhere, Category = "AI|Perception")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;
};
