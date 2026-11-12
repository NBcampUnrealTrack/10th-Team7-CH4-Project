#include "MonsterBase.h"
#include "A7AIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"

AMonsterBase::AMonsterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// 배치/스폰 시 자동으로 AIController가 붙어서 빙의하도록 고정
	AIControllerClass = AA7AIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
}

void AMonsterBase::BeginPlay()
{
	Super::BeginPlay();

	HomeLocation = GetActorLocation();
	SetMoveSpeed(WalkSpeed);

	Health->OnDeath.AddDynamic(this, &AMonsterBase::HandleDeath);
}

float AMonsterBase::GetCurrentHP() const { return Health->GetCurrentHP(); }
float AMonsterBase::GetMaxHP() const { return Health->GetMaxHP(); }
float AMonsterBase::GetHPRatio() const { return Health->GetHPRatio(); }
bool AMonsterBase::IsDead() const { return Health->IsDead(); } // 

void AMonsterBase::HandleDeath(AController* Killer)
{
	Die();
}

void AMonsterBase::Die()
{
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement(); // 죽었을때 못 움직익이게 하는 코드.
	}

	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DetachFromControllerPendingDestroy();

	SetLifeSpan(DeadLifeSpan);
}

void AMonsterBase::SetWalking() { SetMoveSpeed(WalkSpeed); }
void AMonsterBase::SetRunning() { SetMoveSpeed(RunSpeed); }

void AMonsterBase::SetMoveSpeed(float NewSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}