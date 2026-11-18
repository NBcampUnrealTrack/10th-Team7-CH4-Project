#include "A7AIController.h"
#include "MonsterBase.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Engine/World.h"
#include "TimerManager.h"

const FName AA7AIController::TargetActorKey = TEXT("TargetActor");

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
	UE_LOG(LogTemp, Log, TEXT("%s: 감지 이벤트 - 대상 %s, 감지됨=%d"),
		*GetNameSafe(GetPawn()), *GetNameSafe(Actor), Stimulus.WasSuccessfullySensed());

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
		// 다시 보이면 포기 타이머 취소
		GetWorldTimerManager().ClearTimer(LoseTargetTimerHandle);
		BB->SetValueAsObject(TargetActorKey, Actor);
		Monster->SetRunning();
	}
	else
	{
		// 시야를 놓쳐도 몬스터에 설정된 LoseTargetDelay초 동안은 계속 추적
		const float Delay = Monster->GetLoseTargetDelay();
		if (Delay <= 0.f)
		{
			ClearTarget();
		}
		else
		{
			GetWorldTimerManager().SetTimer(
				LoseTargetTimerHandle, this, &AA7AIController::ClearTarget, Delay, false);
		}
	}
}

void AA7AIController::ClearTarget()
{
	if (UBlackboardComponent* BB = GetBlackboardComponent())
	{
		BB->ClearValue(TargetActorKey);
	}

	// Move To 노드는 대상 액터를 직접 추적하므로, 키를 비우는 것만으로는 멈추지 않음 → 이동을 강제로 끊음
	StopMovement();

	if (AMonsterBase* Monster = Cast<AMonsterBase>(GetPawn()))
	{
		Monster->SetWalking();
	}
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
