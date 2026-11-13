#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PlayerProjectile.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;
class UCombatComponent;

// ─────────────────────────────────────────────
// 플레이어 원거리 공격 투사체 (마법 구슬 / 화살 등)
//  - CombatComponent 가 공격 노티파이(Attack Hit) 시점에 스폰한다.
//  - 데미지 / 속도 / 사거리 / 관통 여부는 스폰할 때 FAttackData 값으로 채워진다.
//  - 이 클래스를 그대로 써도 회색 구슬이 날아간다.
//    모양/이펙트를 바꾸려면 BP 자식(BP_PlayerProjectile)을 만들어 Mesh 를 바꾸거나 Niagara 를 붙인다.
// ─────────────────────────────────────────────
UCLASS()
class PROJECT7_API APlayerProjectile : public AActor
{
	GENERATED_BODY()

public:
	APlayerProjectile();

	// SpawnActorDeferred 직후, FinishSpawning 전에 호출 (스폰 순간 겹친 적도 정상 처리되도록)
	void InitProjectile(UCombatComponent* InCombat, const FVector& Direction, float InDamage, float InKnockback,
		float InSpeed, float InMaxRange, bool bInPierce, AActor* HomingTarget);

protected:
	// 충돌 구체 (루트). 벽(WorldStatic)에 막히고, 몬스터(Pawn)와는 겹침 판정.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	// 보이는 모양 (충돌 없음)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	// 자동 조준 대상이 있을 때 따라가는 힘 (0 = 직선으로만 날아감)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Projectile", meta = (ClampMin = "0.0"))
	float HomingAcceleration = 6000.0f;

	// 무언가에 맞은 순간 (타격 이펙트 / 효과음). HitActor 가 없으면 벽에 맞은 것.
	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void BP_OnImpact(FVector Location, FVector Normal, AActor* HitActor);

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleStop(const FHitResult& ImpactResult);

private:
	void Finish();

	TWeakObjectPtr<UCombatComponent> Combat;
	float Damage = 0.0f;
	float Knockback = 0.0f;
	bool bPierce = false;
	bool bFinished = false;

	// 관통 시 같은 적을 두 번 때리지 않도록
	TSet<TWeakObjectPtr<AActor>> HitActors;
};
