#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatTypes.h"
#include "StatComponent.generated.h"

class UPlayerHealthComponent;

// 공격력/방어력/최대체력 보너스 중 하나라도 바뀜 (스탯창 갱신용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStatsChanged);
// 도감 보너스 단계 달성 (알림 UI / 기뻐하기 모션용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnGuideBonusUnlocked, int32, BonusIndex, const FGuideStatBonus&, Bonus);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UStatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStatComponent();

	/* ================= 이벤트 ================= */

	UPROPERTY(BlueprintAssignable, Category = "Stat|Events")
	FOnStatsChanged OnStatsChanged;

	UPROPERTY(BlueprintAssignable, Category = "Stat|Events")
	FOnGuideBonusUnlocked OnGuideBonusUnlocked;

	/* ================= 조회 ================= */

	UFUNCTION(BlueprintPure, Category = "Stat") float GetAttack() const { return BaseAttack + BonusAttack; }
	UFUNCTION(BlueprintPure, Category = "Stat") float GetDefense() const { return BaseDefense + BonusDefense; }

	// 보너스로 늘어난 최대체력 (실제 최대체력은 Health 컴포넌트의 GetMaxHP)
	UFUNCTION(BlueprintPure, Category = "Stat") float GetBonusMaxHP() const { return BonusMaxHP; }

	// 최종 공격력에 이미 포함된 보너스 합계.
	UFUNCTION(BlueprintPure, Category = "Stat")
	float GetBonusAttack() const
	{
		return BonusAttack;
	}

	// 최종 방어력에 이미 포함된 보너스 합계.
	UFUNCTION(BlueprintPure, Category = "Stat")
	float GetBonusDefense() const
	{
		return BonusDefense;
	}

	/* ================= 데미지 계산 ================= */

	// 방어력을 적용한 실제 피해량 계산 (체력은 안 깎음)
	UFUNCTION(BlueprintPure, Category = "Stat")
	float CalculateDamageTaken(float RawDamage) const;

	/* ================= 보너스 ================= */

	// 도감 진행률(0~100)을 받아서, 새로 달성한 단계의 보너스를 적용한다.
	// bNotify = false 면 알림 이벤트 없이 조용히 적용 (게임 시작 시 저장 데이터 복원용)
	UFUNCTION(BlueprintCallable, Category = "Stat|Bonus")
	void UpdateGuideProgress(float ProgressPercent, bool bNotify = true);

	// 보물상자 등 도감 외 보너스 (영구 누적)
	UFUNCTION(BlueprintCallable, Category = "Stat|Bonus")
	void AddExtraBonus(float AddMaxHP, float AddAttack, float AddDefense);

	// 진행률로 단계를 처음부터 다시 계산한다 (저장 불러오기용, 알림 없음).
	// 진행률이 낮아졌으면 그 위 단계 보너스는 빠진다.
	UFUNCTION(BlueprintCallable, Category = "Stat|Bonus")
	void RebuildGuideProgress(float ProgressPercent);

	UFUNCTION(BlueprintPure, Category = "Stat|Bonus")
	bool IsGuideBonusUnlocked(int32 BonusIndex) const { return UnlockedGuideBonuses.Contains(BonusIndex); }

	// 도감 진행률 단계로 해당 스킬 강화를 받았는지
	UFUNCTION(BlueprintPure, Category = "Stat|Bonus")
	bool IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade Upgrade) const;

	// 진행률 단계로 받은 % 보너스 합계 (UI 표시용, 10 = 10%)
	UFUNCTION(BlueprintPure, Category = "Stat|Bonus")
	void GetGuidePercentBonuses(float& OutMaxHPPercent, float& OutAttackPercent, float& OutDefensePercent) const;

	/* ================= 도감 항목별 보너스 (저장/불러오기용) ================= */

	// 도감 항목 보너스 합계를 "교체"한다. (더하지 않음 -> 같은 값으로 여러 번 불러도 중복 증가 없음)
	//  - 기본 스탯, AddExtraBonus 보너스, 진행률 단계 보너스는 그대로 유지된다.
	//  - 최대체력은 PlayerHealthComponent 에 반영되고, OnStatsChanged 가 호출된다.
	//  - 도감 보너스를 없애려면 (0, 0, 0) 으로 호출
	UFUNCTION(BlueprintCallable, Category = "Stat|FieldGuide")
	void SetFieldGuideBonuses(float NewMaxHP, float NewAttack, float NewDefense);

	UFUNCTION(BlueprintPure, Category = "Stat|FieldGuide") float GetFieldGuideBonusMaxHP() const { return FieldGuideMaxHP; }
	UFUNCTION(BlueprintPure, Category = "Stat|FieldGuide") float GetFieldGuideBonusAttack() const { return FieldGuideAttack; }
	UFUNCTION(BlueprintPure, Category = "Stat|FieldGuide") float GetFieldGuideBonusDefense() const { return FieldGuideDefense; }

	// 세 값을 한 번에 조회
	UFUNCTION(BlueprintPure, Category = "Stat|FieldGuide")
	void GetFieldGuideBonuses(float& OutMaxHP, float& OutAttack, float& OutDefense) const;

protected:
	/* ================= 기본 스탯 (기획 수치) ================= */
	// ※ 기본 최대체력은 Health 컴포넌트의 MaxHP 에서 설정

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat|Base", meta = (ClampMin = "0.0"))
	float BaseAttack = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat|Base", meta = (ClampMin = "0.0"))
	float BaseDefense = 5.0f;

	// 방어력 공식의 기준값.  받는 피해 = 원래 피해 x K / (K + 방어력)
	// K = 100 이면 방어력 100일 때 피해 절반.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat|Base", meta = (ClampMin = "1.0"))
	float DefenseConstant = 100.0f;

	// 아무리 방어력이 높아도 최소 이만큼은 맞는다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat|Base", meta = (ClampMin = "0.0"))
	float MinDamage = 1.0f;

	/* ================= 도감 보너스 단계 ================= */

	// 낮은 단계부터 순서대로 넣어주세요.
	// 기본값: 20 / 40 / 60 / 80 / 100% 마다 스탯 +10%
	// (스킬 강화는 스테이지 도감 80% 방식. 원하면 단계의 Skill Upgrade 로 도감 진행률 강화도 가능)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat|Bonus")
	TArray<FGuideStatBonus> GuideBonuses;

	/* ================= 런타임 값 (보기 전용) ================= */

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stat|Runtime")
	float BonusMaxHP = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stat|Runtime")
	float BonusAttack = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Stat|Runtime")
	float BonusDefense = 0.0f;

private:
	// 보너스 합계를 다시 계산하고, 최대체력 보너스는 Health 컴포넌트에 전달
	void RecalculateBonuses();

	UPlayerHealthComponent* GetHealth() const;

	// 이미 받은 도감 보너스 인덱스
	TSet<int32> UnlockedGuideBonuses;

	// 보물상자 등으로 받은 보너스 누적값
	float ExtraMaxHP = 0.0f;
	float ExtraAttack = 0.0f;
	float ExtraDefense = 0.0f;

	// 도감 항목별 보너스 합계 (SetFieldGuideBonuses 로 교체)
	UPROPERTY(VisibleInstanceOnly, Category = "Stat|Runtime")
	float FieldGuideMaxHP = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Stat|Runtime")
	float FieldGuideAttack = 0.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Stat|Runtime")
	float FieldGuideDefense = 0.0f;
};
