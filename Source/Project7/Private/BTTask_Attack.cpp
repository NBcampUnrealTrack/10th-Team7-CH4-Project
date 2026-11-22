#include "BTTask_Attack.h"
#include "MonsterBase.h"
#include "A7AIController.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

UBTTask_Attack::UBTTask_Attack()
{
	NodeName = TEXT("Attack");

	// 멤버 변수(몽타주 종료 대기 상태)를 쓰기 위해 노드를 몬스터마다 따로 생성
	bCreateNodeInstance = true;
}

EBTNodeResult::Type UBTTask_Attack::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AICon = OwnerComp.GetAIOwner();
	AMonsterBase* Monster = AICon ? Cast<AMonsterBase>(AICon->GetPawn()) : nullptr;
	if (!Monster || Monster->IsDead())
	{
		return EBTNodeResult::Failed;
	}

	UAnimMontage* Montage = Monster->PrepareAttack(); // 보스는 패턴에 따라 몽타주가 달라짐
	UAnimInstance* AnimInst = Monster->GetMesh() ? Monster->GetMesh()->GetAnimInstance() : nullptr;
	if (!Montage || !AnimInst)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: AttackMontage 또는 AnimInstance가 없습니다. (Monster|Combat > Attack Montage 확인)"), *Monster->GetName());
		return EBTNodeResult::Succeeded; // 실패로 처리하면 순찰로 빠지므로 성공 처리
	}

	// 공격 시작 전 이동 정지 + 대상 방향 바라보기
	AICon->StopMovement();
	if (const UBlackboardComponent* BB = OwnerComp.GetBlackboardComponent())
	{
		if (const AActor* Target = Cast<AActor>(BB->GetValueAsObject(AA7AIController::TargetActorKey)))
		{
			FVector Dir = Target->GetActorLocation() - Monster->GetActorLocation();
			Dir.Z = 0.f;
			if (!Dir.IsNearlyZero())
			{
				Monster->SetActorRotation(Dir.Rotation());
			}
		}
	}

	if (AnimInst->Montage_Play(Montage, 1.f) <= 0.f)
	{
		return EBTNodeResult::Succeeded;
	}

	CachedOwnerComp = &OwnerComp;
	CachedMonster = Monster;
	bAbortRequested = false;
	Monster->SetAttacking(true);

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUObject(this, &UBTTask_Attack::OnMontageEnded);
	AnimInst->Montage_SetEndDelegate(EndDelegate, Montage);

	// InProgress: 몽타주가 끝나서 FinishLatentTask가 호출될 때까지 BT가 여기서 대기
	return EBTNodeResult::InProgress;
}

EBTNodeResult::Type UBTTask_Attack::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	// 공격 모션 중이면 중단을 미루고 모션이 끝난 뒤에 중단 처리
	AMonsterBase* Monster = CachedMonster.Get();
	if (Monster && Monster->IsAttacking() && !Monster->IsDead())
	{
		bAbortRequested = true;
		return EBTNodeResult::InProgress;
	}

	return EBTNodeResult::Aborted;
}

void UBTTask_Attack::OnMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (AMonsterBase* Monster = CachedMonster.Get())
	{
		Monster->SetAttacking(false);
	}

	UBehaviorTreeComponent* Comp = CachedOwnerComp.Get();
	if (!Comp)
	{
		return;
	}

	if (bAbortRequested)
	{
		bAbortRequested = false;
		FinishLatentAbort(*Comp);
	}
	else
	{
		FinishLatentTask(*Comp, bInterrupted ? EBTNodeResult::Failed : EBTNodeResult::Succeeded);
	}
}
