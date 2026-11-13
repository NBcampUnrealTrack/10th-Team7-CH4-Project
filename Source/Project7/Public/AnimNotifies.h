#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "CombatTypes.h"
#include "AnimNotifies.generated.h"

// ─────────── 공격 판정 구간 ───────────
UCLASS(meta = (DisplayName = "Attack Hit"))
class PROJECT7_API UAnimNotifyState_AttackHit : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override { return TEXT("AttackHit"); }
};

// ─────────── 콤보 입력 구간 ───────────
UCLASS(meta = (DisplayName = "Combo Window"))
class PROJECT7_API UAnimNotifyState_ComboWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override { return TEXT("ComboWindow"); }
};

// ─────────── 무적 구간 ───────────
UCLASS(meta = (DisplayName = "Invincible"))
class PROJECT7_API UAnimNotifyState_Invincible : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override { return TEXT("Invincible"); }
};

// ─────────── 한 순간 이벤트 ───────────
UCLASS(meta = (DisplayName = "Player Event"))
class PROJECT7_API UAnimNotify_PlayerEvent : public UAnimNotify
{
	GENERATED_BODY()

public:
	// 디테일 패널에서 어떤 이벤트인지 선택
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notify")
	EAnimEvent Event = EAnimEvent::PotionApply;

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
