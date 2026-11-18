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

protected:

	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

private:

	// 시야에 들어오거나 사라질 때 호출
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	// 추적 대상을 지우고 순찰 상태로 복귀
	void ClearTarget();

	UPROPERTY(VisibleAnywhere, Category = "AI|Perception")
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	FTimerHandle LoseTargetTimerHandle;
};
