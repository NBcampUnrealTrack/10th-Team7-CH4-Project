#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatTypes.h"
#include "CombatComponent.generated.h"

class APlayerCharacter;
class UStatComponent;
class UCameraShakeBase;
class UMaterialInterface;
class UDecalComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHitEnemy, AActor*, Target, float, Damage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemyKilled, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillUsed, EAttackType, SkillType, float, Cooldown);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillReady, EAttackType, SkillType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillUpgraded, EAttackType, SkillType);
// 데미지 버프 시작(true) / 끝(false). 시작일 때 배율과 지속 시간 전달
// 공격 조준 순간 (노리는 적 / 방향 / 사거리) -> BP 에서 범위 이펙트, 조준선 등 연출
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAttackAimed, AActor*, Target, FVector, Direction, float, Range);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDamageBuffChanged, bool, bActive, float, Multiplier, float, Duration);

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

	// 공격 시작 시 조준 정보 (범위 표시 이펙트용). Target 이 없으면 nullptr
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnAttackAimed OnAttackAimed;

	// 스킬 2 데미지 버프 시작 / 종료 -> 버프 아이콘, 이펙트
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnDamageBuffChanged OnDamageBuffChanged;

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

	// Attack Hit 노티파이 시작. 원거리 공격이면 여기서 투사체를 발사한다.
	void BeginHitWindow();
	void TickHitWindow();
	void EndHitWindow();

	/* ================= 투사체에서 호출 ================= */

	// 투사체가 대상에 닿았을 때. 실제로 데미지를 줬으면 true (죽은 적이면 false -> 투사체가 통과)
	bool ApplyProjectileHit(AActor* Target, const FVector& HitLocation, float Damage, float Knockback, const FVector& Direction);

	/* ================= 캐릭터에서 호출 ================= */

	// 피격 / 회피 / 사망 등으로 공격이 끊겼을 때
	void CancelAttack();

	// 공격 몽타주가 끝까지 재생되어 Idle 로 돌아갈 때
	void OnAttackFinished();

	/* ================= 스킬 강화 ================= */

	// 스킬 강화 켜기 / 끄기 (스테이지 강화 / 도감 단계 강화에서 호출)
	// bNotify = true 이고 새로 강화되면 OnSkillUpgraded 이벤트
	UFUNCTION(BlueprintCallable, Category = "Combat|Upgrade")
	void SetSkillUpgraded(EAttackType SkillType, bool bUpgraded, bool bNotify = true);

	// GameInstance 의 스테이지 강화 기록을 읽어서 적용. bUseStageSkillUpgrades 가 true 일 때만 동작
	UFUNCTION(BlueprintCallable, Category = "Combat|Upgrade")
	void ApplySkillUpgradesFromGameInstance(bool bNotify = true);

	// 강화 가능 상태면 GameInstance 에 "획득" 처리 후 적용. bUseStageSkillUpgrades 가 true 일 때만 동작
	UFUNCTION(BlueprintCallable, Category = "Combat|Upgrade")
	void TryAcquireSkillUpgrades();

	/* ================= 데미지 버프 ================= */

	UFUNCTION(BlueprintPure, Category = "Combat|Buff")
	bool IsDamageBuffActive() const;

	// 현재 데미지 버프 배율 (버프 없으면 1)
	UFUNCTION(BlueprintPure, Category = "Combat|Buff")
	float GetDamageBuffMultiplier() const { return IsDamageBuffActive() ? DamageBuffMultiplier : 1.0f; }

	UFUNCTION(BlueprintPure, Category = "Combat|Buff")
	float GetDamageBuffRemaining() const;

	// 이번 공격이 노린 적 (자동 조준으로 찾은 대상, 없으면 None)
	UFUNCTION(BlueprintPure, Category = "Combat")
	AActor* GetAimTarget() const { return AimTarget.Get(); }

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

	// 스테이지 도감 80% 강화 사용 (GameMode/GameInstance): Stage A 80% -> 스킬 1, Stage B 80% -> 스킬 2
	// false 면 StatComponent 의 Guide Bonuses 단계(SkillUpgrade)로만 강화된다.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Upgrade")
	bool bUseStageSkillUpgrades = true;

	// 스테이지 강화가 자동으로 적용될지 (false 면 UI 버튼 등에서 TryAcquireSkillUpgrades 호출)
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

	/* ================= 원거리 조준 ================= */

	// true: 카메라가 보는 방향으로 쏜다 / false: 이동 입력 방향(없으면 캐릭터 정면)으로 쏜다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged")
	bool bAimWithCamera = true;

	// true: 평타/스킬을 원거리(투사체)로 쏜다. 공격 데이터에 Projectile Class 가 비어 있으면 Default Projectile Class 사용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged")
	bool bUseRangedAttack = true;

	// 공격 데이터에 투사체가 지정되지 않았을 때 쓸 투사체 (BP_PlayerProjectile 을 만들면 여기에 지정)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged")
	TSubclassOf<APlayerProjectile> DefaultProjectileClass;

	// 자동 조준: 조준 방향 기준 좌우 이 각도 안에 있는 몬스터를 노린다 (0 = 끄기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float AutoAimAngle = 35.0f;

	// true: 각도와 상관없이 "화면에 보이는" 몬스터 중 화면 중앙에 가깝고 가까운 적을 노린다 (사거리 + 벽 뒤 제외는 동일)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged")
	bool bAutoAimOnScreen = true;

	// 화면 가장자리 여백 비율 (0.05 = 가장자리 5% 안쪽에 있어야 노림)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Ranged", meta = (ClampMin = "0.0", ClampMax = "0.4"))
	float AutoAimScreenMargin = 0.05f;

	/* ================= 공격 범위 표시 ================= */

	// 공격할 때 발밑에 사거리 원을 잠깐 표시 (Decal 머티리얼 지정 필요)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Indicator")
	TObjectPtr<UMaterialInterface> RangeIndicatorMaterial;

	// 노리는 적 발밑에 표시할 마커 (Decal 머티리얼, 비워두면 표시 안 함)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Indicator")
	TObjectPtr<UMaterialInterface> TargetMarkerMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Indicator", meta = (ClampMin = "10.0"))
	float TargetMarkerSize = 80.0f;

	// 표시 유지 시간 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Indicator", meta = (ClampMin = "0.05"))
	float IndicatorDuration = 0.5f;

	// 판정 구체 / 조준선을 화면에 그린다 (판정 범위 맞출 때 켜기)
	UPROPERTY(EditAnywhere, Category = "Combat|Debug")
	bool bDrawHitDebug = false;

private:
	APlayerCharacter* GetOwnerCharacter() const;
	UStatComponent* GetStat() const;

	// 공격 시작 공통 처리. ExtraHits = 추가 타수 (스킬 1)
	bool StartAttack(const FAttackData& Data, ECharacterState State, float ExtraDamageScale,
		int32 ExtraHits = 0, float HitInterval = 0.12f);

	// 이번 공격의 최종 데미지 (공격력 x 공격 배율 x 스킬 배율 x 버프)
	float GetCurrentDamage() const;

	// 추가 타격 (스킬 1)
	void StartExtraHits();
	void DoExtraHit();
	void StopExtraHits();

	// 데미지 버프 (스킬 2)
	void StartDamageBuff(float Multiplier, float Duration);
	void EndDamageBuff();

	// 현재 공격 판정 위치 (소켓 또는 캐릭터 정면)
	FVector GetHitLocation() const;

	void ApplyHit(AActor* Target, const FVector& HitLocation);

	// 근접 / 원거리 공통 타격 처리. 데미지를 줬으면 true
	bool ApplyHitCommon(AActor* Target, const FVector& HitLocation, float Damage, float Knockback,
		const FVector& KnockbackDir, bool bHitStopSelf);

	// 원거리
	bool IsRangedAttack() const;
	FVector GetAimIntentDirection() const;
	AActor* FindAutoAimTarget(const FVector& Origin, const FVector& AimDir, float Range) const;
	FVector GetMuzzleLocation() const;
	void FaceTowards(const FVector& Direction) const;
	void FireProjectiles();

	void StartHitStop(AActor* Target, bool bIncludeSelf = true);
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

	// 원거리: 공격 시작 때 정한 조준 대상 / 방향
	TWeakObjectPtr<AActor> AimTarget;
	FVector AimDirection = FVector::ForwardVector;

	// 공격 범위 / 타겟 표시
	void ShowIndicators(AActor* Target, float Range);
	void HideIndicators();
	UDecalComponent* EnsureDecal(TObjectPtr<UDecalComponent>& Decal, UMaterialInterface* Material, USceneComponent* Parent);

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> RangeDecal;

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> TargetDecal;

	FTimerHandle IndicatorTimerHandle;

	// 추가 타격
	int32 CurrentExtraHits = 0;
	float CurrentHitInterval = 0.12f;
	int32 RemainingExtraHits = 0;
	bool bExtraHitsStarted = false;
	FTimerHandle ExtraHitTimerHandle;

	// 데미지 버프
	float DamageBuffMultiplier = 1.0f;
	float DamageBuffEndTime = 0.0f;
	FTimerHandle DamageBuffTimerHandle;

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
