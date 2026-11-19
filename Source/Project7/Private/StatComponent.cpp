#include "StatComponent.h"
#include "PlayerHealthComponent.h"

UStatComponent::UStatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 도감 20% 마다: 스탯 +10%
	// (스킬 강화는 스테이지 도감 80% 에서 CombatComponent 가 처리. 여기서 SkillUpgrade 를 지정해도 된다)
	auto MakeStatStep = [](float Required)
	{
		FGuideStatBonus Step;
		Step.RequiredProgress = Required;
		Step.MaxHPPercent = 10.0f;
		Step.AttackPercent = 10.0f;
		Step.DefensePercent = 10.0f;
		return Step;
	};
	auto MakeSkillStep = [](float Required, EGuideSkillUpgrade Upgrade)
	{
		FGuideStatBonus Step;
		Step.RequiredProgress = Required;
		Step.SkillUpgrade = Upgrade;
		return Step;
	};

	GuideBonuses.Add(MakeStatStep(20.0f));
	GuideBonuses.Add(MakeStatStep(40.0f));
	GuideBonuses.Add(MakeStatStep(60.0f));
	GuideBonuses.Add(MakeStatStep(80.0f));
	GuideBonuses.Add(MakeStatStep(100.0f));
}

namespace
{
	// 1/5 * 100 = 19.9999.. 같은 소수 오차로 단계를 놓치지 않도록
	constexpr float GuideProgressTolerance = 0.01f;
}

UPlayerHealthComponent* UStatComponent::GetHealth() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UPlayerHealthComponent>() : nullptr;
}

/* ============================== 데미지 계산 ============================== */

float UStatComponent::CalculateDamageTaken(float RawDamage) const
{
	if (RawDamage <= 0.0f)
	{
		return 0.0f;
	}

	// 받는 피해 = 원래 피해 x K / (K + 방어력)
	//  - 방어력이 0 이면 그대로 받고, 방어력이 높을수록 점점 덜 받는다.
	//  - "피해 - 방어력" 방식과 달리 피해가 0 이 되어버리는 일이 없다.
	const float Reduced = RawDamage * (DefenseConstant / (DefenseConstant + FMath::Max(GetDefense(), 0.0f)));
	return FMath::Max(Reduced, MinDamage);
}

/* ============================== 보너스 ============================== */

void UStatComponent::UpdateGuideProgress(float ProgressPercent, bool bNotify)
{
	bool bAnyNew = false;

	for (int32 Index = 0; Index < GuideBonuses.Num(); ++Index)
	{
		if (UnlockedGuideBonuses.Contains(Index))
		{
			continue;   // 이미 받은 단계
		}

		if (ProgressPercent + GuideProgressTolerance >= GuideBonuses[Index].RequiredProgress)
		{
			UnlockedGuideBonuses.Add(Index);
			bAnyNew = true;

			UE_LOG(LogTemp, Log, TEXT("[Stat] Guide bonus %d unlocked (%.1f%%)"), Index, ProgressPercent);

			if (bNotify)
			{
				OnGuideBonusUnlocked.Broadcast(Index, GuideBonuses[Index]);
			}
		}
	}

	if (bAnyNew)
	{
		RecalculateBonuses();
	}
}

void UStatComponent::RebuildGuideProgress(float ProgressPercent)
{
	UnlockedGuideBonuses.Reset();
	for (int32 Index = 0; Index < GuideBonuses.Num(); ++Index)
	{
		if (ProgressPercent + GuideProgressTolerance >= GuideBonuses[Index].RequiredProgress)
		{
			UnlockedGuideBonuses.Add(Index);
		}
	}
	RecalculateBonuses();
}

bool UStatComponent::IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade Upgrade) const
{
	if (Upgrade == EGuideSkillUpgrade::None)
	{
		return false;
	}
	for (const int32 Index : UnlockedGuideBonuses)
	{
		if (!GuideBonuses.IsValidIndex(Index))
		{
			continue;
		}
		const EGuideSkillUpgrade StepUpgrade = GuideBonuses[Index].SkillUpgrade;
		// All 단계는 스킬 1, 2 모두 강화로 취급
		if (StepUpgrade == Upgrade || (StepUpgrade == EGuideSkillUpgrade::All && Upgrade != EGuideSkillUpgrade::None))
		{
			return true;
		}
	}
	return false;
}

void UStatComponent::GetGuidePercentBonuses(float& OutMaxHPPercent, float& OutAttackPercent, float& OutDefensePercent) const
{
	OutMaxHPPercent = OutAttackPercent = OutDefensePercent = 0.0f;
	for (const int32 Index : UnlockedGuideBonuses)
	{
		if (GuideBonuses.IsValidIndex(Index))
		{
			OutMaxHPPercent += GuideBonuses[Index].MaxHPPercent;
			OutAttackPercent += GuideBonuses[Index].AttackPercent;
			OutDefensePercent += GuideBonuses[Index].DefensePercent;
		}
	}
}

void UStatComponent::AddExtraBonus(float AddMaxHP, float AddAttack, float AddDefense)
{
	ExtraMaxHP += AddMaxHP;
	ExtraAttack += AddAttack;
	ExtraDefense += AddDefense;

	RecalculateBonuses();
}

void UStatComponent::SetFieldGuideBonuses(float NewMaxHP, float NewAttack, float NewDefense)
{
	FieldGuideMaxHP = NewMaxHP;
	FieldGuideAttack = NewAttack;
	FieldGuideDefense = NewDefense;

	// 합계를 처음부터 다시 계산하므로 같은 값으로 여러 번 불러도 결과가 같다
	RecalculateBonuses();
}

void UStatComponent::GetFieldGuideBonuses(float& OutMaxHP, float& OutAttack, float& OutDefense) const
{
	OutMaxHP = FieldGuideMaxHP;
	OutAttack = FieldGuideAttack;
	OutDefense = FieldGuideDefense;
}

void UStatComponent::RecalculateBonuses()
{
	BonusMaxHP = ExtraMaxHP + FieldGuideMaxHP;
	BonusAttack = ExtraAttack + FieldGuideAttack;
	BonusDefense = ExtraDefense + FieldGuideDefense;

	for (const int32 Index : UnlockedGuideBonuses)
	{
		if (GuideBonuses.IsValidIndex(Index))
		{
			BonusMaxHP += GuideBonuses[Index].BonusMaxHP;
			BonusAttack += GuideBonuses[Index].BonusAttack;
			BonusDefense += GuideBonuses[Index].BonusDefense;
		}
	}

	// % 보너스는 "기본값" 기준 (다른 보너스에 복리로 붙지 않음)
	float HPPercent = 0.0f, AttackPercent = 0.0f, DefensePercent = 0.0f;
	GetGuidePercentBonuses(HPPercent, AttackPercent, DefensePercent);

	UPlayerHealthComponent* Health = GetHealth();
	const float BaseMaxHP = Health ? (Health->GetBaseMaxHP() > 0.0f ? Health->GetBaseMaxHP() : Health->GetMaxHP()) : 0.0f;

	BonusMaxHP += BaseMaxHP * HPPercent * 0.01f;
	BonusAttack += BaseAttack * AttackPercent * 0.01f;
	BonusDefense += BaseDefense * DefensePercent * 0.01f;

	// 최대체력은 Health 컴포넌트가 관리 -> 보너스만 전달
	if (Health)
	{
		Health->SetBonusMaxHP(BonusMaxHP);
	}

	OnStatsChanged.Broadcast();
}
