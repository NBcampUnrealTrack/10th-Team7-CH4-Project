#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

UENUM(BlueprintType)
enum class EMonsterState : uint8
{
	Patrol,
	Alert,
	AttackWait
};

UCLASS()
class PROJECT7_API AMonsterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AMonsterBase();

protected:

	virtual void BeginPlay() override;

	void UpdateAI();

	void MoveRandomPoint();

	APawn* FindNearestPlayer(float& OutDistance) const;

protected:

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolRadius = 1000.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float DetectRang = 800.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float LoseRange = 1200.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolWaitTime = 2.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolSpeed = 200.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	float ChaseSpeed = 450.f;

	UPROPERTY(EditAnywhere, Category = "AI")
	bool bDrawDebug = true;

private:

	EMonsterState State = EMonsterState::Patrol;
	FVector HomeLocation = FVector::ZeroVector;
	bool bWaiting = false;

	FTimerHandle AITimerHandle;
	FTimerHandle PatrolWaitHandle;
};