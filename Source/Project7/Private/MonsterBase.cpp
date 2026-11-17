#include "MonsterBase.h"
#include "A7AIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/NavLinkProxy.h"
#include "Engine/World.h"
#include "TimerManager.h"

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
bool AMonsterBase::IsDead() const { return Health->IsDead(); }

void AMonsterBase::HandleDeath(AController* Killer)
{
	Die();
}

void AMonsterBase::Die()
{
	// 진행 중이던 공격/점프 정리
	bIsAttacking = false;
	GetWorldTimerManager().ClearTimer(LinkJumpTimeoutHandle);
	PendingJumpLink.Reset();
	StopAnimMontage();

	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement(); // 죽었을때 못 움직이게 하는 코드.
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

void AMonsterBase::StartLinkJump(ANavLinkProxy* Link, const FVector& Destination, float ArcParam)
{
	if (IsDead())
	{
		return;
	}

	const FVector Start = GetActorLocation();
	// Destination 은 바닥 위치이므로 캡슐 중심 높이만큼 올려줌
	const FVector End = Destination + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	const float GravityZ = GetWorld()->GetGravityZ() * GetCharacterMovement()->GravityScale;

	FVector LaunchVelocity;
	if (UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, LaunchVelocity, Start, End, GravityZ, ArcParam))
	{
		PendingJumpLink = Link;
		LaunchCharacter(LaunchVelocity, true, true);

		// 착지 이벤트가 오지 않는 경우를 대비한 안전장치
		GetWorldTimerManager().SetTimer(LinkJumpTimeoutHandle, this, &AMonsterBase::FinishLinkJump, 4.f, false);
	}
	else if (Link)
	{
		// 점프 궤적을 못 구하면 경로 이동만 재개
		Link->ResumePathFollowing(this);
	}
}

void AMonsterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	FinishLinkJump();
}

void AMonsterBase::FinishLinkJump()
{
	GetWorldTimerManager().ClearTimer(LinkJumpTimeoutHandle);

	if (ANavLinkProxy* Link = PendingJumpLink.Get())
	{
		PendingJumpLink.Reset();
		Link->ResumePathFollowing(this);
	}
}
