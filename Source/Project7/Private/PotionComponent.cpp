#include "PotionComponent.h"
#include "PlayerHealthComponent.h"

#define LOCTEXT_NAMESPACE "Potion"

UPotionComponent::UPotionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPotionComponent::BeginPlay()
{
	Super::BeginPlay();

	Capacity = FMath::Clamp(Capacity, 0, MaxCapacityLimit);
	Remaining = FMath::Clamp(StartCount, 0, Capacity);

	BroadcastState();
}

UPlayerHealthComponent* UPotionComponent::GetHealth() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UPlayerHealthComponent>() : nullptr;
}

bool UPotionComponent::CanUsePotion(FText& OutReason) const
{
	const UPlayerHealthComponent* Health = GetHealth();

	if (!Health || Health->IsDead())
	{
		OutReason = LOCTEXT("Dead", "지금은 사용할 수 없습니다.");
		return false;
	}

	if (Remaining <= 0)
	{
		OutReason = LOCTEXT("Empty", "포션이 없습니다.");
		return false;
	}

	if (!bAllowUseAtFullHP && Health->GetCurrentHP() >= Health->GetMaxHP())
	{
		OutReason = LOCTEXT("FullHP", "체력이 가득 찼습니다.");
		return false;
	}

	return true;
}

void UPotionComponent::NotifyUseFailed(const FText& Reason)
{
	OnPotionUseFailed.Broadcast(Reason);
}

bool UPotionComponent::UsePotion()
{
	FText Reason;
	if (!CanUsePotion(Reason))
	{
		NotifyUseFailed(Reason);
		return false;
	}

	UPlayerHealthComponent* Health = GetHealth();

	--Remaining;

	// 핵심: 즉시 회복이 아니라 HealDuration 초에 걸쳐 천천히 회복
	const float HealAmount = Health->GetMaxHP() * HealPercentOfMaxHP + HealFlat;
	Health->StartHealOverTime(HealAmount, HealDuration);

	UE_LOG(LogTemp, Log, TEXT("[Potion] Used. Heal %.1f over %.1fs. Remaining %d/%d"),
		HealAmount, HealDuration, Remaining, Capacity);

	// HUD: 해당 칸 사용 연출
	OnPotionUsed.Broadcast(Remaining);
	return true;
}

void UPotionComponent::AddPotion(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	Remaining = FMath::Clamp(Remaining + Amount, 0, Capacity);
	BroadcastState();
}

void UPotionComponent::IncreaseCapacity(int32 Amount, bool bAlsoFill)
{
	if (Amount <= 0)
	{
		return;
	}

	const int32 OldCapacity = Capacity;
	Capacity = FMath::Clamp(Capacity + Amount, 0, MaxCapacityLimit);

	if (bAlsoFill)
	{
		Remaining = FMath::Clamp(Remaining + (Capacity - OldCapacity), 0, Capacity);
	}

	BroadcastState();
}

void UPotionComponent::RefillPotions()
{
	Remaining = Capacity;
	BroadcastState();
}

void UPotionComponent::RestorePotionState(
	int32 NewCapacity,
	int32 NewRemaining)
{
	// 최대 보유량을 0~6 범위로 제한
	Capacity = FMath::Clamp(
		NewCapacity,
		0,
		FMath::Min(MaxCapacityLimit, 6)
	);

	// 남은 수량은 최대 보유량을 초과하지 않도록 제한
	Remaining = FMath::Clamp(
		NewRemaining,
		0,
		Capacity
	);

	// 복원된 포션 상태를 HUD에 전달
	BroadcastState();

	UE_LOG(
		LogTemp,
		Log,
		TEXT("[Potion] State Restored: %d / %d"),
		Remaining,
		Capacity
	);
}

void UPotionComponent::BroadcastState()
{
	OnPotionStateChanged.Broadcast(Remaining, Capacity);
}

#undef LOCTEXT_NAMESPACE
