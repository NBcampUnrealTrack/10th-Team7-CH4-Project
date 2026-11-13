#include "PlayerHealthComponent.h"

UPlayerHealthComponent::UPlayerHealthComponent()
{
	// 부모(HealthComponent)는 Tick 을 안 쓰지만,
	// 천천히 회복하는 동안에만 Tick 을 켜서 사용한다. (평소엔 꺼둬서 비용 0)
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UPlayerHealthComponent::BeginPlay()
{
	// 보너스 적용 전 기본 최대체력을 기억해둔다
	if (!bBaseMaxHPCaptured)
	{
		BaseMaxHP = MaxHP;
		bBaseMaxHPCaptured = true;
	}

	// 부모: CurrentHP = MaxHP, OnTakeAnyDamage 바인딩
	Super::BeginPlay();

	// UI 가 첫 값을 받을 수 있도록
	OnHealthChanged.Broadcast(CurrentHP, MaxHP, 0.0f);
}

void UPlayerHealthComponent::BroadcastHealthChanged(float OldHP)
{
	OnHealthChanged.Broadcast(CurrentHP, MaxHP, CurrentHP - OldHP);
}

/* ============================== 천천히 회복 ============================== */

void UPlayerHealthComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsDead || PendingHeal <= 0.0f)
	{
		CancelHealOverTime();
		return;
	}

	// 매 프레임 "초당 회복량 x 프레임 시간" 만큼만 회복
	//  -> 부모의 Heal() 이 OnHealthChanged 를 매 프레임 보내므로 체력바가 스르륵 차오른다.
	const float HealThisFrame = FMath::Min(HealPerSecond * DeltaTime, PendingHeal);
	PendingHeal -= HealThisFrame;

	Heal(HealThisFrame);

	// 다 회복했거나 체력이 가득 찼으면 종료
	if (PendingHeal <= KINDA_SMALL_NUMBER || CurrentHP >= MaxHP)
	{
		CancelHealOverTime();
	}
}

void UPlayerHealthComponent::StartHealOverTime(float Amount, float Duration)
{
	if (bIsDead || Amount <= 0.0f)
	{
		return;
	}

	// 시간이 0 이하면 즉시 회복
	if (Duration <= 0.0f)
	{
		Heal(Amount);
		return;
	}

	const bool bWasHealing = IsHealingOverTime();

	// 남은 회복량에 더하고, 전체를 Duration 초에 걸쳐 나눠서 회복
	PendingHeal += Amount;
	HealPerSecond = PendingHeal / Duration;

	SetComponentTickEnabled(true);

	if (!bWasHealing)
	{
		OnHealOverTimeStateChanged.Broadcast(true);
	}
}

void UPlayerHealthComponent::CancelHealOverTime()
{
	const bool bWasHealing = IsHealingOverTime();

	PendingHeal = 0.0f;
	HealPerSecond = 0.0f;
	SetComponentTickEnabled(false);

	if (bWasHealing)
	{
		OnHealOverTimeStateChanged.Broadcast(false);
	}
}

/* ============================== 최대체력 보너스 ============================== */

void UPlayerHealthComponent::SetBonusMaxHP(float Bonus)
{
	if (!bBaseMaxHPCaptured)
	{
		BaseMaxHP = MaxHP;
		bBaseMaxHPCaptured = true;
	}

	const float OldHP = CurrentHP;
	const float OldMaxHP = MaxHP;

	MaxHP = FMath::Max(BaseMaxHP + Bonus, 1.0f);

	// 최대체력이 늘었으면 늘어난 만큼 현재 체력도 채워준다 (보상감)
	const float MaxHPDelta = MaxHP - OldMaxHP;
	if (!bIsDead && MaxHPDelta > 0.0f)
	{
		CurrentHP += MaxHPDelta;
	}
	CurrentHP = FMath::Clamp(CurrentHP, 0.0f, MaxHP);

	if (!FMath::IsNearlyEqual(OldMaxHP, MaxHP))
	{
		BroadcastHealthChanged(OldHP);
	}
}

/* ============================== 부활 ============================== */

void UPlayerHealthComponent::Revive(float HPRatio)
{
	CancelHealOverTime();

	const float OldHP = CurrentHP;

	bIsDead = false;
	CurrentHP = FMath::Clamp(MaxHP * HPRatio, 1.0f, MaxHP);

	BroadcastHealthChanged(OldHP);
}
