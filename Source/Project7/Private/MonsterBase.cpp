#include "MonsterBase.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "TimerManager.h"
 
AMonsterBase::AMonsterBase()
{
	// AI 갱신은 타이머로 처리하므로 Tick 은 필요 없음
	PrimaryActorTick.bCanEverTick = false;
 
	// 레벨에 배치하거나 스폰했을 때 AI 컨트롤러가 자동으로 부착됨
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
 
	bUseControllerRotationYaw = false;
 
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	// 이동 방향으로 몸을 자연스럽게 회전
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 540.f, 0.f);
	MoveComp->MaxWalkSpeed = PatrolSpeed;
}
 
void AMonsterBase::BeginPlay()
{
	Super::BeginPlay();
 
	HomeLocation = GetActorLocation();
	CurrentHP = MaxHP;
	State = EMonsterState::Patrol;
	SetMoveSpeed(PatrolSpeed);
 
	// 몬스터가 여러 마리여도 같은 프레임에 몰리지 않도록 첫 호출을 랜덤하게 분산
	GetWorldTimerManager().SetTimer(
		AITimerHandle, this, &AMonsterBase::UpdateAI,
		AIUpdateInterval, true, FMath::FRandRange(0.f, AIUpdateInterval));
}
 
void AMonsterBase::UpdateAI()
{
	if (State == EMonsterState::Dead)
	{
		return;
	}
 
	float Distance = 0.f;
	APawn* Player = FindNearestPlayer(Distance);
 
	if (bDrawDebug)
	{
		DrawDebugRanges();
	}
 
	switch (State)
	{
	case EMonsterState::Patrol:
	{
		// 플레이어 발견
		if (Player && Distance <= DetectRange)
		{
			EnterAlert();
			break;
		}
 
		// 목적지에 도착(또는 이동 실패)해서 멈춘 상태면 잠시 대기 후 다음 지점으로
		AAIController* AICon = Cast<AAIController>(GetController());
		if (!bWaiting && AICon && AICon->GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			bWaiting = true;
			GetWorldTimerManager().SetTimer(
				PatrolWaitHandle, this, &AMonsterBase::OnPatrolWaitFinished, PatrolWaitTime, false);
		}
		break;
	}
 
	case EMonsterState::Alert:
	{
		// 플레이어를 놓침
		if (!Player || Distance > LoseRange)
		{
			ReturnToPatrol();
			break;
		}
 
		// 공격 사거리 도달
		if (Distance <= AttackRange)
		{
			EnterAttackWait();
			break;
		}
 
		// 계속 추적
		if (AAIController* AICon = Cast<AAIController>(GetController()))
		{
			AICon->MoveToActor(Player, AttackRange * 0.8f);
		}
		break;
	}
 
	case EMonsterState::AttackWait:
	{
		if (!Player || Distance > LoseRange)
		{
			ReturnToPatrol();
			break;
		}
 
		// 플레이어가 사거리 밖으로 벗어나면 다시 추적 (떨림 방지로 여유 20%)
		if (Distance > AttackRange * 1.2f)
		{
			EnterAlert();
			break;
		}
 
		// 플레이어 쪽을 바라보기
		FRotator Look = (Player->GetActorLocation() - GetActorLocation()).Rotation();
		Look.Pitch = 0.f;
		Look.Roll = 0.f;
		SetActorRotation(Look);
 
		// TODO: 여기서 공격 쿨타임 체크 후 공격 실행
		break;
	}
 
	default:
		break;
	}
}
 
void AMonsterBase::MoveRandomPoint()
{
	AAIController* AICon = Cast<AAIController>(GetController());
	UNavigationSystemV1* NavSys = UNavigationSystemV1::GetCurrent(GetWorld());
	if (!AICon || !NavSys)
	{
		return;
	}
 
	// 스폰 위치(HomeLocation) 기준 반경 안에서 이동 가능한 랜덤 지점 찾기
	FNavLocation Result;
	if (NavSys->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, Result))
	{
		AICon->MoveToLocation(Result.Location, 50.f);
	}
}
 
APawn* AMonsterBase::FindNearestPlayer(float& OutDistance) const
{
	OutDistance = TNumericLimits<float>::Max();
	APawn* Nearest = nullptr;
 
	if (!GetWorld())
	{
		return nullptr;
	}
 
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;
		if (!PlayerPawn)
		{
			continue;
		}
 
		const float Dist = FVector::Dist(GetActorLocation(), PlayerPawn->GetActorLocation());
		if (Dist < OutDistance)
		{
			OutDistance = Dist;
			Nearest = PlayerPawn;
		}
	}
 
	return Nearest;
}
 
void AMonsterBase::EnterAlert()
{
	State = EMonsterState::Alert;
	bWaiting = false;
	GetWorldTimerManager().ClearTimer(PatrolWaitHandle);
	SetMoveSpeed(ChaseSpeed);
}
 
void AMonsterBase::EnterAttackWait()
{
	State = EMonsterState::AttackWait;
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}
}
 
void AMonsterBase::ReturnToPatrol()
{
	State = EMonsterState::Patrol;
	bWaiting = false;
	SetMoveSpeed(PatrolSpeed);
	MoveRandomPoint();
}
 
void AMonsterBase::OnPatrolWaitFinished()
{
	bWaiting = false;
	if (State == EMonsterState::Patrol)
	{
		MoveRandomPoint();
	}
}
 
float AMonsterBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (State == EMonsterState::Dead)
	{
		return 0.f;
	}
 
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}
 
	CurrentHP = FMath::Clamp(CurrentHP - ActualDamage, 0.f, MaxHP);
	OnHPChanged.Broadcast(CurrentHP, MaxHP);
 
	if (CurrentHP <= 0.f)
	{
		Die();
	}
	else if (State == EMonsterState::Patrol)
	{
		// 순찰 중 맞으면 바로 경계 상태로
		EnterAlert();
	}
 
	return ActualDamage;
}
 
void AMonsterBase::Die()
{
	State = EMonsterState::Dead;
 
	GetWorldTimerManager().ClearTimer(AITimerHandle);
	GetWorldTimerManager().ClearTimer(PatrolWaitHandle);
 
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
 
void AMonsterBase::DrawDebugRanges() const
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
 
	const float Life = AIUpdateInterval + 0.05f;
	const FVector Pos = GetActorLocation();
	const FVector AxisX(1.f, 0.f, 0.f);
	const FVector AxisY(0.f, 1.f, 0.f);
 
	// 순찰 반경 (홈 위치 기준) - 파랑
	DrawDebugCircle(World, HomeLocation, PatrolRadius, 48, FColor::Blue, false, Life, 0, 3.f, AxisX, AxisY, false);
	// 발견 반경 - 노랑
	DrawDebugCircle(World, Pos, DetectRange, 48, FColor::Yellow, false, Life, 0, 3.f, AxisX, AxisY, false);
	// 놓치는 반경 - 빨강
	DrawDebugCircle(World, Pos, LoseRange, 48, FColor::Red, false, Life, 0, 3.f, AxisX, AxisY, false);
	// 공격 반경 - 주황
	DrawDebugCircle(World, Pos, AttackRange, 32, FColor::Orange, false, Life, 0, 3.f, AxisX, AxisY, false);
#endif
}
 
void AMonsterBase::SetMoveSpeed(float NewSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}