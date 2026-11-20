#include "PlayerProjectile.h"
#include "CombatComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

APlayerProjectile::APlayerProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	// ── 충돌: 벽/바닥(WorldStatic)에는 막히고, 캐릭터·몬스터(Pawn)와는 겹침만 ──
	//  아이템·상자(WorldDynamic)는 그냥 통과한다.
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(20.0f);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Collision->SetGenerateOverlapEvents(true);
	Collision->CanCharacterStepUpOn = ECB_No;
	RootComponent = Collision;

	// ── 모양: 엔진 기본 구체를 작게 (BP 자식에서 교체 가능) ──
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Collision);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.3f));
	Mesh->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	// ── 이동: 중력 없이 직선 비행 ──
	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Collision;
	Movement->InitialSpeed = 2000.0f;
	Movement->MaxSpeed = 0.0f;                         // 0 = 속도 제한 없음
	Movement->ProjectileGravityScale = 0.0f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bShouldBounce = false;
	Movement->bInitialVelocityInLocalSpace = false;    // InitProjectile 에서 월드 방향으로 직접 넣는다

	InitialLifeSpan = 1.0f;
}

void APlayerProjectile::InitProjectile(UCombatComponent* InCombat, const FVector& Direction, float InDamage,
	float InKnockback, float InSpeed, float InMaxRange, bool bInPierce, AActor* HomingTarget)
{
	Combat = InCombat;
	Damage = InDamage;
	Knockback = InKnockback;
	bPierce = bInPierce;

	const float Speed = FMath::Max(InSpeed, 100.0f);
	const FVector Dir = Direction.IsNearlyZero() ? GetActorForwardVector() : Direction.GetSafeNormal();
	Movement->InitialSpeed = Speed;
	Movement->Velocity = Dir * Speed;

	// 사거리 = 속도 x 수명. (BeginPlay 에서 InitialLifeSpan 이 적용되므로 스폰 완료 전에 넣어둔다)
	InitialLifeSpan = FMath::Max(InMaxRange, 100.0f) / Speed;

	// 유도: 조준 대상이 있으면 살짝 휘어서 따라간다
	if (IsValid(HomingTarget) && HomingAcceleration > 0.0f)
	{
		Movement->bIsHomingProjectile = true;
		Movement->HomingTargetComponent = HomingTarget->GetRootComponent();
		Movement->HomingAccelerationMagnitude = HomingAcceleration;
	}

	Collision->OnComponentBeginOverlap.AddDynamic(this, &APlayerProjectile::HandleOverlap);
	Movement->OnProjectileStop.AddDynamic(this, &APlayerProjectile::HandleStop);
}

void APlayerProjectile::HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bFinished || !IsValid(OtherActor) || OtherActor == GetOwner() || OtherActor == GetInstigator()
		|| !OtherActor->CanBeDamaged() || HitActors.Contains(OtherActor))
	{
		return;
	}

	UCombatComponent* CombatComp = Combat.Get();
	if (!CombatComp)
	{
		return;
	}

	const FVector HitLocation = bFromSweep ? FVector(SweepResult.ImpactPoint) : GetActorLocation();
	const FVector Direction = Movement->Velocity.GetSafeNormal();

	// 이미 죽은 몬스터 등 데미지가 들어가지 않은 대상은 그냥 통과
	if (!CombatComp->ApplyProjectileHit(OtherActor, HitLocation, Damage, Knockback, Direction))
	{
		return;
	}

	HitActors.Add(OtherActor);
	BP_OnImpact(HitLocation, -Direction, OtherActor);

	if (!bPierce)
	{
		Finish();
	}
}

void APlayerProjectile::HandleStop(const FHitResult& ImpactResult)
{
	// 벽 / 바닥에 막힘
	if (!bFinished)
	{
		BP_OnImpact(ImpactResult.ImpactPoint, ImpactResult.ImpactNormal, nullptr);
		Finish();
	}
}

void APlayerProjectile::Finish()
{
	bFinished = true;
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Movement->StopMovementImmediately();
	Destroy();
}
