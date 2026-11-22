#include "MonsterBossMage.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

AMonsterBossMage::AMonsterBossMage()
{
	// 일반 공격은 MonsterBase 의 투사체 발사를 사용
	MonsterType = EMonsterType::Ranged;
}

UAnimMontage* AMonsterBossMage::PrepareAttack()
{
	// 일반 공격을 NormalAttacksBeforeSkill 번 한 뒤 1자 폭발 1회
	bCurrentAttackIsLine = LineExplosionMontage && NormalAttackCount >= NormalAttacksBeforeSkill;

	if (bCurrentAttackIsLine)
	{
		NormalAttackCount = 0;

		// 시전 시작 시점의 플레이어 방향으로 고정 (수평 방향만 사용)
		FVector Dir = GetActorForwardVector();
		if (const AActor* Target = GetCurrentTarget())
		{
			Dir = Target->GetActorLocation() - GetActorLocation();
		}
		Dir.Z = 0.f;
		LockedLineDir = Dir.IsNearlyZero() ? GetActorForwardVector() : Dir.GetSafeNormal();

		return LineExplosionMontage;
	}

	++NormalAttackCount;
	return GetAttackMontage();
}

void AMonsterBossMage::PerformAttackHit()
{
	if (IsDead() || !HasAuthority() || !GetWorld())
	{
		return;
	}

	if (bCurrentAttackIsLine)
	{
		StartLineExplosion();
	}
	else
	{
		Super::PerformAttackHit(); // 일반 공격: MonsterBase 의 투사체 발사
	}
}

void AMonsterBossMage::StartLineExplosion()
{
	UWorld* World = GetWorld();
	const FVector Origin = GetActorLocation();
	const int32 Count = FMath::Max(1, LineExplosionCount);

	// 폭발 지점 계산 (고정된 방향으로 일직선, 바닥에 맞춰 보정)
	TArray<FVector> Points;
	Points.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const float Dist = LineExplosionStartOffset + i * LineExplosionSpacing;
		FVector Point = Origin + LockedLineDir * Dist;

		FHitResult Hit;
		FCollisionQueryParams Params(FName(TEXT("BossLineGround")), false, this);
		if (World->LineTraceSingleByChannel(Hit, Point + FVector(0.f, 0.f, 300.f), Point - FVector(0.f, 0.f, 1000.f), ECC_Visibility, Params))
		{
			Point = Hit.ImpactPoint;
		}
		Points.Add(Point);
	}

	LineHitPlayers.Empty();

	// 끝난 타이머 정리
	ExplosionTimers.RemoveAll([this](const FTimerHandle& Handle)
	{
		return !GetWorldTimerManager().IsTimerActive(Handle);
	});

	// 경고 연출
	OnLineExplosionWarning(Points, LineExplosionWarningTime);

#if ENABLE_DRAW_DEBUG
	if (bDrawAttackDebug)
	{
		for (const FVector& Point : Points)
		{
			DrawDebugSphere(World, Point, LineExplosionRadius, 16, FColor::Yellow, false, LineExplosionWarningTime);
		}
	}
#endif

	// 가까운 곳부터 순서대로 폭발
	for (int32 i = 0; i < Count; ++i)
	{
		const float Delay = FMath::Max(LineExplosionWarningTime + i * LineExplosionInterval, 0.01f);

		FTimerHandle Handle;
		FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &AMonsterBossMage::TriggerExplosionAt, Points[i]);
		GetWorldTimerManager().SetTimer(Handle, Delegate, Delay, false);
		ExplosionTimers.Add(Handle);
	}
}

void AMonsterBossMage::TriggerExplosionAt(FVector Point)
{
	if (IsDead())
	{
		return;
	}

	OnLineExplosion(Point, LineExplosionRadius);
	ApplyDamageToPlayersInSphere(Point, LineExplosionRadius, LineExplosionDamage, &LineHitPlayers);

#if ENABLE_DRAW_DEBUG
	if (bDrawAttackDebug)
	{
		DrawDebugSphere(GetWorld(), Point, LineExplosionRadius, 16, FColor::Orange, false, 0.5f);
	}
#endif
}

void AMonsterBossMage::Die()
{
	// 아직 터지지 않은 폭발 취소
	for (FTimerHandle& Handle : ExplosionTimers)
	{
		GetWorldTimerManager().ClearTimer(Handle);
	}
	ExplosionTimers.Empty();

	Super::Die();
}
