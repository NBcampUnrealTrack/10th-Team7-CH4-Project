#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatTypes.h"
#include "CombatComponent.generated.h"

class APlayerCharacter;
class UStatComponent;
class UCameraShakeBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHitEnemy, AActor*, Target, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyKilled, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillUsed, EAttackType, SkillType, float, Cooldown);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillReady, EAttackType, SkillType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillUpgraded, EAttackType, SkillType);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();

	/* ================= 이벤트 ================= */

	// 적을 때림 (데미지 숫자 UI, 타격 이펙트 등)
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnHitEnemy OnHitEnemy;

	// 내 공격으로 적이 죽음 (도감 몬스터 처치 기록 연결 지점)
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnEnemyKilled OnEnemyKilled;

	// 스킬 사용 -> 쿨타임 UI 시작
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnSkillUsed OnSkillUsed;

	// 쿨타임 끝 -> 스킬 아이콘 반짝
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnSkillReady OnSkillReady;

	// 스킬 강화됨 -> 알림 UI / 기뻐하기 모션
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnSkillUpgraded OnSkillUpgraded;

	/* ================= 입력에서 호출 ================= */

	// 평타. 공격 중이면 콤보 입력으로 저장한다.
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryBasicAttack();

	// 스킬 (Skill1 / Skill2)
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TrySkill(EAttackType SkillType);

	/* ================= 노티파이에서 호출 ================= */

	void OpenComboWindow();
	void CloseComboWindow();

	void BeginHitWindow();
	void TickHitWindow();
	void EndHitWindow();

	/* ================= 캐릭터에서 호출 ================= */

	// 피격 / 회피 / 사망 등으로 공격이 끊겼을 때
	void CancelAttack();

	// 공격 몽타주가 끝까지 재생되어 Idle 로 돌아갈 때
	void OnAttackFinished();

	/* ================= 스킬 강화 ================= */

	// GameInstance 의 강화 획득 기록을 읽어서 스킬에 적용 (Stage A -> 스킬1, Stage B -> 스킬2)
	// bNotify = false 면 이벤트 없이 조용히 적용 (레벨 시작 시 복원용)
	UFUNCTION(BlueprintCallable, Category = "Combat|Upgrade")
	void ApplySkillUpgradesFromGameInstance(bool bNotify = true);

	// 강화 가능 상태면 GameInstance 에 "획득" 처리 후 적용
	UFUNCTION(BlueprintCallable, Category = "Combat|Upgrade")
	void TryAcquireSkillUpgrades();

	/* ================= 조회 (UI) ================= */

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetCooldownRemaining(EAttackType SkillType) const;

	// 0 = 사용 가능, 1 = 방금 사용
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetCooldownRatio(EAttackType SkillType) const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsSkillReady(EAttackType SkillType) const { return GetCooldownRemaining(SkillType) <= 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsSkillUpgraded(EAttackType SkillType) const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetComboIndex() const { return ComboIndex; }

	// 강화가 자동으로 적용될지 (false 면 UI 버튼 등에서 TryAcquireSkillUpgrades 호출)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Upgrade")
	bool bAutoAcquireSkillUpgrades = true;

protected:
	virtual void BeginPlay() override;

	/* ================= 기획 데이터 ================= */

	// 평타 콤보 (1타, 2타, 3타 ... 순서대로)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Basic")
	TArray<FAttackData> ComboAttacks;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Skill")
	FSkillData Skill1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Skill")
	FSkillData Skill2;

	/* ================= 타격감 ================= */

	// 히트스톱: 맞는 순간 아주 잠깐 나와 적의 시간을 느리게 만든다 (손맛)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0"))
	float HitStopDuration = 0.06f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Feel", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HitStopTimeDilation = 0.05f;

	// 적을 때렸을 때 카메라 흔들림 (BP 에서 CameraShake 클래스 지정)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Feel")
	TSubclassOf<UCameraShakeBase> HitCameraShake;

	// 이 태그가 붙은 액터는 넉백되지 않는다 (보스 등)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Feel")
	FName NoKnockbackTag = TEXT("NoKnockback");

	// 판정 구체를 화면에 그린다 (판정 범위 맞출 때 켜기)
	UPROPERTY(EditAnywhere, Category = "Combat|Debug")
	bool bDrawHitDebug = false;

private:
	APlayerCharacter* GetOwnerCharacter() const;
	UStatComponent* GetStat() const;

	// 공격 시작 공통 처리
	bool StartAttack(const FAttackData& Data, ECharacterState State, float ExtraDamageScale);

	// 현재 공격 판정 위치 (소켓 또는 캐릭터 정면)
	FVector GetHitLocation() const;

	void ApplyHit(AActor* Target, const FVector& HitLocation);
	void StartHitStop(AActor* Target);
	void EndHitStop();

	const FSkillData* GetSkillData(EAttackType SkillType) const;
	float GetSkillCooldown(EAttackType SkillType) const;
	void HandleSkillReady(EAttackType SkillType);

	// 콤보
	int32 ComboIndex = 0;
	bool bComboWindowOpen = false;
	bool bComboQueued = false;

	// 현재 진행 중인 공격
	FAttackData CurrentAttack;
	float CurrentDamageScale = 1.0f;

	// 히트 판정
	bool bHitWindowActive = false;
	FVector LastHitLocation = FVector::ZeroVector;
	TSet<TWeakObjectPtr<AActor>> HitActorsThisWindow;

	// 히트스톱
	FTimerHandle HitStopTimerHandle;
	TArray<TWeakObjectPtr<AActor>> HitStopActors;

	// 쿨타임: "사용 가능해지는 월드 시간"
	float Skill1ReadyTime = 0.0f;
	float Skill2ReadyTime = 0.0f;
	FTimerHandle Skill1ReadyTimerHandle;
	FTimerHandle Skill2ReadyTimerHandle;

	// 강화 여부
	bool bSkill1Upgraded = false;
	bool bSkill2Upgraded = false;
};
