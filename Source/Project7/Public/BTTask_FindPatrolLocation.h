#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/BehaviorTreeTypes.h"
#include "BTTask_FindPatrolLocation.generated.h"

// 몬스터의 HomeLocation 주변 PatrolRadius 안에서 이동 가능한 랜덤 지점을 찾아
// Blackboard 벡터 키에 저장하는 Task
UCLASS()
class PROJECT7_API UBTTask_FindPatrolLocation : public UBTTaskNode
{
	GENERATED_BODY()

public:

	UBTTask_FindPatrolLocation();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:

	// 결과를 저장할 Blackboard 키 (Vector 타입)
	UPROPERTY(EditAnywhere, Category = "Blackboard")
	FBlackboardKeySelector PatrolLocationKey;
};
