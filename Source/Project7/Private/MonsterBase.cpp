#include "MonsterBase.h"
#include "A7AIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AMonsterBase::AMonsterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// 배치/스폰 시 자동으로 AIController가 붙어서 빙의하도록 고정
	AIControllerClass = AA7AIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AMonsterBase::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	CurrentHP = MaxHP;
	SetMoveSpeed(WalkSpeed);
	OnHPChanged.Broadcast(CurrentHP, MaxHP);
}

float AMonsterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead)
	{
		return 0.f;
	}

	const float AppliedDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (AppliedDamage <= 0.f)
	{
		return 0.f;
	}

	CurrentHP = FMath::Clamp(CurrentHP - AppliedDamage, 0.f, MaxHP);
	OnHPChanged.Broadcast(CurrentHP, MaxHP);

	if (CurrentHP <= 0.f)
	{
		Die();
	}

	return AppliedDamage;
}

void AMonsterBase::Die()
{
	if (bIsDead)
	{
		return;
	}
	bIsDead = true;

	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DetachFromControllerPendingDestroy();

	OnDeath.Broadcast(this);

	// TODO: 사망 애니메이션 / 래그돌 / 아이템 드롭 등
	SetLifeSpan(DeadLifeSpan);
}

void AMonsterBase::SetWalking()
{
	SetMoveSpeed(WalkSpeed);
}

void AMonsterBase::SetRunning()
{
	SetMoveSpeed(RunSpeed);
}

void AMonsterBase::SetMoveSpeed(float NewSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}