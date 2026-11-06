#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

UENUM(BlueprintType)
enum class EMonsterState : uint8
{
	//순찰 
	Patrol,
	//경계 
	Alert,
	//공격 대기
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
	float PatrolRadius = 1000.f;// 순찰하는 반경

	UPROPERTY(EditAnywhere, Category = "AI")
	float DetectRang = 800.f;// 플레이어 발견 반경

	UPROPERTY(EditAnywhere, Category = "AI")
	float LoseRange = 1200.f;// 플레이어를 놓치는 반경

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolWaitTime = 2.f;// 위치 이동후 딜레이 시간

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolSpeed = 200.f;// 순찰하는 속도

	UPROPERTY(EditAnywhere, Category = "AI")
	float ChaseSpeed = 450.f;// 플레이어를 쫒아오는 속도

	UPROPERTY(EditAnywhere, Category = "AI")
	bool bDrawDebug = true; // 범위 디버그용

private:

	EMonsterState State = EMonsterState::Patrol;
	FVector HomeLocation = FVector::ZeroVector;
	bool bWaiting = false;

	FTimerHandle AITimerHandle;
	FTimerHandle PatrolWaitHandle;
};