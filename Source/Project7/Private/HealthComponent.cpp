#include "HealthComponent.h"

UHealthComponent::UHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;   // Tick 불필요
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;
	if (AActor* Owner = GetOwner())
	{
		Owner->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleAnyDamage);
	}
}

void UHealthComponent::HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* InstigatedBy, AActor* DamageCauser)
{
	if (bIsDead || Damage <= 0.f) return;   // 조기 리턴

	const float Old = CurrentHP;
	CurrentHP = FMath::Clamp(CurrentHP - Damage, 0.f, MaxHP);
	OnHealthChanged.Broadcast(CurrentHP, MaxHP, CurrentHP - Old);

	if (CurrentHP <= 0.f)
	{
		bIsDead = true;
		OnDeath.Broadcast(InstigatedBy);
	}
}

void UHealthComponent::Heal(float Amount)
{
	if (bIsDead || Amount <= 0.f) return;

	const float Old = CurrentHP;
	CurrentHP = FMath::Clamp(CurrentHP + Amount, 0.f, MaxHP);
	OnHealthChanged.Broadcast(CurrentHP, MaxHP, CurrentHP - Old);
}

