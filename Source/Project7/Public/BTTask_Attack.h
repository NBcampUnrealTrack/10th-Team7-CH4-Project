#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_Attack.generated.h"

class AMonsterBase;
class UAnimMontage;
class UBehaviorTreeComponent;

// 공격 몽타주를 재생하고, 애니메이션이 끝날 때까지 BT가 다음 노드로 넘어가지 못하게 막는 Task
// (실행 중 Decorator가 중단을 요청해도 몽타주가 끝난 뒤에 중단됨)
UCLASS()
class PROJECT7_API UBTTask_Attack : public UBTTaskNode
{
	GENERATED_BODY()

public:

	UBTTask_Attack();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

private:

	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	TWeakObjectPtr<UBehaviorTreeComponent> CachedOwnerComp;
	TWeakObjectPtr<AMonsterBase> CachedMonster;
	bool bAbortRequested = false;
};
