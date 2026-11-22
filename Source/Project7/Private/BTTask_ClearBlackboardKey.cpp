#include "BTTask_ClearBlackboardKey.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

UBTTask_ClearBlackboardKey::UBTTask_ClearBlackboardKey()
{
	NodeName = TEXT("Clear Blackboard Key");
}

EBTNodeResult::Type UBTTask_ClearBlackboardKey::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!BB)
	{
		return EBTNodeResult::Failed;
	}

	BB->ClearValue(GetSelectedBlackboardKey());
	return EBTNodeResult::Succeeded;
}

FString UBTTask_ClearBlackboardKey::GetStaticDescription() const
{
	return FString::Printf(TEXT("Clear: %s"), *GetSelectedBlackboardKey().ToString());
}
