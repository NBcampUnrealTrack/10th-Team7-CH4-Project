#include "A7AIController.h"
#include "MonsterBase.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "NavigationSystem.h"

const FName AA7AIController::TargetActorKey = TEXT("TargetActor");
const FName AA7AIController::LastKnownLocationKey = TEXT("LastKnownLocation");

AA7AIController::AA7AIController()
{
	SetPerceptionComponent(*CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerception")));

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	// 플레이어는 팀이 없어서 Neutral로 분류되므로 반드시 켜야 감지됨
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = true;

	GetPerceptionComponent()->ConfigureSense(*SightConfig);
	GetPerceptionComponent()->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AA7AIController::BeginPlay()
{
	Super::BeginPlay();

	GetPerceptionComponent()->OnTargetPerceptionUpdated.AddDynamic(this, &AA7AIController::OnTargetPerceptionUpdated);
}

void AA7AIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	const AMonsterBase* Monster = Cast<AMonsterBase>(InPawn);
	if (!Monster)
	{
		UE_LOG(LogTemp, Warning, TEXT("A7AIController: %s 는 AMonsterBase 가 아닙니다."), *GetNameSafe(InPawn));
		return;
	}

	// 시야 값은 몬스터에 설정된 값을 사용
	SightConfig->SightRadius = Monster->GetSightRadius();
	SightConfig->LoseSightRadius = FMath::Max(Monster->GetLoseSightRadius(), Monster->GetSightRadius());
	SightConfig->PeripheralVisionAngleDegrees = Monster->GetSightAngle();
	GetPerceptionComponent()->RequestStimuliListenerUpdate();

	UBehaviorTree* BT = Monster->GetBehaviorTree();
	if (!BT)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: BehaviorTreeAsset이 지정되지 않았습니다."), *Monster->GetName());
		return;
	}

	if (!RunBehaviorTree(BT))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: RunBehaviorTree 실패 (BT: %s)"), *Monster->GetName(), *BT->GetName());
		return;
	}

	// RunBehaviorTree 는 BT에 Blackboard Asset이 없어도 성공하므로 따로 확인
	if (!GetBlackboardComponent())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: BT '%s' 에 Blackboard Asset이 지정되지 않았습니다. (Root 노드 Details 확인)"),
			*Monster->GetName(), *BT->GetName());
	}
}

void AA7AIController::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	// 플레이어만 대상으로 삼음 (다른 몬스터는 무시)
	const APawn* TargetPawn = Cast<APawn>(Actor);
	if (!TargetPawn || !TargetPawn->IsPlayerControlled())
	{
		return;
	}

	AMonsterBase* Monster = Cast<AMonsterBase>(GetPawn());
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!Monster || Monster->IsDead())
	{
		return;
	}

	if (!BB)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: Blackboard가 없어서 TargetActor를 저장할 수 없습니다."), *Monster->GetName());
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		AcquireTarget(Actor);
	}
	else if (BB->GetValueAsObject(TargetActorKey) == Actor)
	{
		// 추적하던 대상을 놓침 → 마지막으로 본 위치를 수색
		const FVector LastLoc = Stimulus.StimulusLocation.IsNearlyZero() ? Actor->GetActorLocation() : Stimulus.StimulusLocation;
		LoseTarget(LastLoc);
	}
}

void AA7AIController::AcquireTarget(AActor* NewTarget)
{
	AMonsterBase* Monster = Cast<AMonsterBase>(GetPawn());
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!NewTarget || !Monster || !BB || Monster->IsDead())
	{
		return;
	}

	BB->ClearValue(LastKnownLocationKey); // 진행 중이던 수색 취소
	BB->SetValueAsObject(TargetActorKey, NewTarget);
	Monster->SetRunning();
}

void AA7AIController::LoseTarget(const FVector& LastSeenLoc)
{
	AMonsterBase* Monster = Cast<AMonsterBase>(GetPawn());
	UBlackboardComponent* BB = GetBlackboardComponent();
	if (!Monster || !BB || Monster->IsDead())
	{
		return;
	}

	// 수색 위치는 NavMesh 위로 보정 (이동 가능한 곳이 아니면 수색 없이 순찰로 복귀)
	FNavLocation NavLoc;
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	if (NavSys && NavSys->ProjectPointToNavigation(LastSeenLoc, NavLoc, FVector(200.f, 200.f, 300.f)))
	{
		BB->SetValueAsVector(LastKnownLocationKey, NavLoc.Location);
	}

	BB->ClearValue(TargetActorKey);
	StopMovement();
	Monster->SetWalking(); // 조심스럽게 수색
}

void AA7AIController::MoveToTarget(AActor* Target)
{
	const AMonsterBase* Monster = Cast<AMonsterBase>(GetPawn());
	if (!Target || !Monster || Monster->IsDead())
	{
		return;
	}

	// 사거리 안쪽까지 들어가서 멈추도록 약간 여유를 둠
	MoveToActor(Target, Monster->GetAttackRange() * 0.9f);
}
