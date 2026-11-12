#include "BTTask_FindPatrolLocation.h"
#include "MonsterBase.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"

UBTTask_FindPatrolLocation::UBTTask_FindPatrolLocation()
{
	NodeName = TEXT("Find Patrol Location");

	// Vector 타입 키만 선택할 수 있게 제한
	PatrolLocationKey.AddVectorFilter(this, GET_MEMBER_NAME_CHECKED(UBTTask_FindPatrolLocation, PatrolLocationKey));
	PatrolLocationKey.SelectedKeyName = TEXT("PatrolLocation");
}

EBTNodeResult::Type UBTTask_FindPatrolLocation::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	AMonsterBase* Monster = AICon ? Cast<AMonsterBase>(AICon->GetPawn()) : nullptr;
	UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent();
	if (!Monster || !BB)
	{
		return EBTNodeResult::Failed;
	}

	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(Monster->GetWorld());
	if (!NavSys)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: NavigationSystem이 없습니다. NavMeshBoundsVolume을 배치했는지 확인하세요."), *Monster->GetName());
		return EBTNodeResult::Failed;
	}

	FNavLocation Result;
	if (!NavSys->GetRandomReachablePointInRadius(Monster->GetHomeLocation(), Monster->GetPatrolRadius(), Result))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 배회 지점을 찾지 못했습니다. (NavMesh 위에 있는지 확인)"), *Monster->GetName());
		return EBTNodeResult::Failed;
	}

	BB->SetValueAsVector(PatrolLocationKey.SelectedKeyName, Result.Location);
	return EBTNodeResult::Succeeded;
}
