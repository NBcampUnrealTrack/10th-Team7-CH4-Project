#include "BTTask_PickPatrolLocation.h"
#include "AIController.h"
#include "MonsterBase.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"

UBTTask_PickPatrolLocation::UBTTask_PickPatrolLocation()
{
	NodeName = TEXT("Pick Patrol Location");

	// 키 선택 목록에 Vector 타입만 보이게 함
	BlackboardKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_PickPatrolLocation, BlackboardKey));
}

EBTNodeResult::Type UBTTask_PickPatrolLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	const AAIController* AICon = OwnerComp.GetAIOwner();
	const AMonsterBase* Monster = AICon ? Cast<AMonsterBase>(AICon->GetPawn()) : nullptr;
	if (!Monster)
	{
		return EBTNodeResult::Failed;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(Monster->GetWorld());
	if (!NavSys)
	{
		return EBTNodeResult::Failed;
	}

	FNavLocation RandomPoint;
	if (!NavSys->GetRandomReachablePointInRadius(Monster->GetHomeLocation(), Monster->GetPatrolRadius(), RandomPoint))
	{
		return EBTNodeResult::Failed;
	}

	OwnerComp.GetBlackboardComponent()->SetValueAsVector(BlackboardKey.SelectedKeyName, RandomPoint.Location);
	return EBTNodeResult::Succeeded;
}
