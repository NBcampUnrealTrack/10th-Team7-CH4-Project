#pragma once

#include "CoreMinimal.h"
#include "MonsterBase.h"
#include "MonsterBossMage.generated.h"

class UAnimMontage;

// 원거리 스켈레톤 마법사 보스.
// 패턴: 일반 마법 투사체를 N번 발사 → 1자(직선) 폭발 1회 → 다시 일반 공격 ... 반복
// 일반 공격은 MonsterBase 의 원거리(투사체) 기능을 그대로 사용 (Monster|Ranged 카테고리에서 설정)
// 공격 몽타주의 타격 시점에 AnimAttackHit 알림을 넣으면 그 순간 투사체 발사 / 폭발이 일어남
UCLASS()
class PROJECT7_API AMonsterBossMage : public AMonsterBase
{
	GENERATED_BODY()

public:

	AMonsterBossMage();

	// 이번 공격 패턴을 정하고 그에 맞는 몽타주를 반환 (BT Attack Task 가 호출)
	virtual UAnimMontage* PrepareAttack() override;

	// AnimAttackHit 알림이 울리면 호출: 일반 공격이면 투사체 발사, 스킬이면 1자 폭발 시작
	virtual void PerformAttackHit() override;

protected:

	virtual void Die() override;

	void StartLineExplosion();
	void TriggerExplosionAt(FVector Point);

	// 1자 폭발 경고 연출 (BP에서 바닥 표시/이펙트). 각 지점에 WarningTime 초 뒤부터 순서대로 폭발
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|Skill")
	void OnLineExplosionWarning(const TArray<FVector>& Points, float WarningTime);

	// 폭발 한 번이 일어날 때 (BP에서 폭발 이펙트/사운드)
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|Skill")
	void OnLineExplosion(const FVector& Location, float Radius);

protected:

	/* ---------------- 패턴 ---------------- */

	// 1자 폭발 몽타주 (일반 공격 몽타주는 Monster|Combat 의 Attack Montage)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Pattern")
	TObjectPtr<UAnimMontage> LineExplosionMontage;

	// 일반 공격을 몇 번 한 뒤에 1자 폭발을 쓸지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|Pattern", meta = (ClampMin = "0"))
	int32 NormalAttacksBeforeSkill = 3;

	/* ---------------- 1자 폭발 ---------------- */

	// 폭발 개수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "1"))
	int32 LineExplosionCount = 6;

	// 첫 폭발이 일어나는, 보스로부터의 거리
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionStartOffset = 200.f;

	// 폭발 사이 간격 (거리)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionSpacing = 250.f;

	// 폭발 한 번의 반경
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionRadius = 150.f;

	// 폭발 데미지 (한 번의 스킬에서 플레이어는 한 번만 맞음)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionDamage = 30.f;

	// 경고 후 첫 폭발까지 걸리는 시간 (플레이어가 피할 시간)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionWarningTime = 0.8f;

	// 폭발과 폭발 사이의 시간 (가까운 곳부터 순서대로 터짐)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss|LineExplosion", meta = (ClampMin = "0.0"))
	float LineExplosionInterval = 0.12f;

private:

	int32 NormalAttackCount = 0;
	bool bCurrentAttackIsLine = false;

	// 스킬 시전 시작 시점에 고정한 폭발 방향 (이후 플레이어가 움직여도 바뀌지 않아서 피할 수 있음)
	FVector LockedLineDir = FVector::ForwardVector;

	TArray<FTimerHandle> ExplosionTimers;

	// 이번 스킬에 이미 맞은 플레이어
	TSet<TWeakObjectPtr<APawn>> LineHitPlayers;
};
