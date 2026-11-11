#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/Tasks/BTTask_BlackboardBase.h"
#include "BTTask_PickPatrolLocation.generated.h"

// 몬스터의 생성 위치 기준 PatrolRadius 안에서 이동 가능한 랜덤 지점을 뽑아
// Blackboard(Vector 키)에 저장한다.
UCLASS()
class PROJECT7_API UBTTask_PickPatrolLocation : public UBTTask_BlackboardBase
{
	GENERATED_BODY()

public:

	UBTTask_PickPatrolLocation();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
