#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MagicProjectile.generated.h"

class USphereComponent;
class UProjectileMovementComponent;

// 마법 투사체. 플레이어에게 닿거나 벽에 부딪히면 사라짐.
// 이 클래스를 부모로 한 블루프린트(BP_MagicProjectile)를 만들어 모양/이펙트를 꾸미고, 속도는 Movement 의 Initial Speed 로 조절
UCLASS()
class PROJECT7_API AMagicProjectile : public AActor
{
	GENERATED_BODY()

public:

	AMagicProjectile();

	// 적중 시 데미지 (발사하는 쪽에서 설정)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Projectile", meta = (ExposeOnSpawn = "true"))
	float Damage = 10.f;

protected:

	virtual void BeginPlay() override;

	// 적중 연출 (BP에서 이펙트/사운드 처리). 이 이벤트 직후 투사체는 사라짐
	UFUNCTION(BlueprintImplementableEvent, Category = "Projectile")
	void OnImpact(const FVector& Location);

	UFUNCTION()
	void OnOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Projectile")
	TObjectPtr<UProjectileMovementComponent> Movement;

	// 아무것에도 맞지 않았을 때 사라지는 시간(초)
	UPROPERTY(EditAnywhere, Category = "Projectile", meta = (ClampMin = "0.1"))
	float LifeSeconds = 5.f;

private:

	void Explode(const FVector& Location);

	bool bExploded = false;
};
