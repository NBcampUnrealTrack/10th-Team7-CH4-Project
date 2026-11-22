#include "MagicProjectile.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AMagicProjectile::AMagicProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->InitSphereRadius(25.f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);       // 플레이어 적중
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);  // 벽/바닥에 부딪힘
	Collision->SetGenerateOverlapEvents(true);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->InitialSpeed = 1200.f;
	Movement->MaxSpeed = 1200.f;
	Movement->ProjectileGravityScale = 0.f; // 직선으로 날아감
	Movement->bRotationFollowsVelocity = true;
}

void AMagicProjectile::BeginPlay()
{
	Super::BeginPlay();

	// 발사한 몬스터와는 충돌하지 않음
	if (AActor* OwnerActor = GetOwner())
	{
		Collision->IgnoreActorWhenMoving(OwnerActor, true);
	}

	Collision->OnComponentBeginOverlap.AddDynamic(this, &AMagicProjectile::OnOverlap);
	Collision->OnComponentHit.AddDynamic(this, &AMagicProjectile::OnHit);

	SetLifeSpan(LifeSeconds);
}

void AMagicProjectile::OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bExploded || !OtherActor || OtherActor == GetOwner())
	{
		return;
	}

	// 플레이어만 맞음 (다른 몬스터는 통과)
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	UGameplayStatics::ApplyDamage(OtherActor, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
	Explode(GetActorLocation());
}

void AMagicProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor && OtherActor == GetOwner())
	{
		return;
	}

	Explode(Hit.ImpactPoint);
}

void AMagicProjectile::Explode(const FVector& Location)
{
	if (bExploded)
	{
		return;
	}
	bExploded = true;

	OnImpact(Location);
	Destroy();
}
