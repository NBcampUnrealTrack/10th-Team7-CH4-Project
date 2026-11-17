#include "StatComponent.h"
#include "PlayerHealthComponent.h"

UStatComponent::UStatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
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

		if (ProgressPercent >= GuideBonuses[Index].RequiredProgress)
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

	// 최대체력은 Health 컴포넌트가 관리 -> 보너스만 전달
	if (UPlayerHealthComponent* Health = GetHealth())
	{
		Health->SetBonusMaxHP(BonusMaxHP);
	}

	OnStatsChanged.Broadcast();
}
