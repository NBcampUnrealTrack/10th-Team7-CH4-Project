#include "A7AIController.h"
#include "MonsterBase.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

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
		return;
	}

	// 시야 값은 몬스터에 설정된 값을 사용
	SightConfig->SightRadius = Monster->GetSightRadius();
	SightConfig->LoseSightRadius = FMath::Max(Monster->GetLoseSightRadius(), Monster->GetSightRadius());
	SightConfig->PeripheralVisionAngleDegrees = Monster->GetSightAngle();
	GetPerceptionComponent()->RequestStimuliListenerUpdate();

	if (UBehaviorTree* BT = Monster->GetBehaviorTree())
	{
		RunBehaviorTree(BT);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: BehaviorTreeAsset이 지정되지 않았습니다."), *Monster->GetName());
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
	if (!Monster || !BB || Monster->IsDead())
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		BB->SetValueAsObject(TargetActorKey, Actor);
		Monster->SetRunning();
	}
	else
	{
		BB->ClearValue(TargetActorKey);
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