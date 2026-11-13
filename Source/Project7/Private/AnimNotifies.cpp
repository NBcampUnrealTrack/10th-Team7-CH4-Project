#include "AnimNotifies.h"
#include "PlayerCharacter.h"
#include "CombatComponent.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
	APlayerCharacter* NotifyGetPlayer(USkeletalMeshComponent* MeshComp)
	{
		return MeshComp ? Cast<APlayerCharacter>(MeshComp->GetOwner()) : nullptr;
	}

	UCombatComponent* NotifyGetCombat(USkeletalMeshComponent* MeshComp)
	{
		APlayerCharacter* Player = NotifyGetPlayer(MeshComp);
		return Player ? Player->GetCombatComponent() : nullptr;
	}
}

/* ─────────── Attack Hit ─────────── */

void UAnimNotifyState_AttackHit::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (UCombatComponent* Combat = NotifyGetCombat(MeshComp))
	{
		Combat->BeginHitWindow();
	}
}

void UAnimNotifyState_AttackHit::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
	if (UCombatComponent* Combat = NotifyGetCombat(MeshComp))
	{
		Combat->TickHitWindow();
	}
}

void UAnimNotifyState_AttackHit::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (UCombatComponent* Combat = NotifyGetCombat(MeshComp))
	{
		Combat->EndHitWindow();
	}
}

/* ─────────── Combo Window ─────────── */

void UAnimNotifyState_ComboWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (UCombatComponent* Combat = NotifyGetCombat(MeshComp))
	{
		Combat->OpenComboWindow();
	}
}

void UAnimNotifyState_ComboWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (UCombatComponent* Combat = NotifyGetCombat(MeshComp))
	{
		Combat->CloseComboWindow();
	}
}

/* ─────────── Invincible ─────────── */

void UAnimNotifyState_Invincible::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	if (APlayerCharacter* Player = NotifyGetPlayer(MeshComp))
	{
		Player->AddInvincibleLock();
	}
}

void UAnimNotifyState_Invincible::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);
	if (APlayerCharacter* Player = NotifyGetPlayer(MeshComp))
	{
		Player->RemoveInvincibleLock();
	}
}

/* ─────────── Player Event ─────────── */

void UAnimNotify_PlayerEvent::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (APlayerCharacter* Player = NotifyGetPlayer(MeshComp))
	{
		Player->HandleAnimEvent(Event);
	}
}

FString UAnimNotify_PlayerEvent::GetNotifyName_Implementation() const
{
	// 타임라인에 "PotionApply" 처럼 이벤트 이름이 보이도록
	const UEnum* EnumPtr = StaticEnum<EAnimEvent>();
	return EnumPtr ? EnumPtr->GetNameStringByValue(static_cast<int64>(Event)) : TEXT("PlayerEvent");
}
