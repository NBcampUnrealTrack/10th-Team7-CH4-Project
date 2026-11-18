#include "AnimAttackHit.h"
#include "MonsterBase.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimAttackHit::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	// 몽타주 에디터 미리보기에서는 소유자가 AMonsterBase 가 아니므로 아무 일도 일어나지 않음
	if (AMonsterBase* Monster = Cast<AMonsterBase>(MeshComp->GetOwner()))
	{
		Monster->PerformAttackHit();
	}
}

FString UAnimAttackHit::GetNotifyName_Implementation() const
{
	return TEXT("AnimAttackHit");
}
