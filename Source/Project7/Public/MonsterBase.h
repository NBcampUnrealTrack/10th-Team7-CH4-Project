#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

class AMonsterBase;

UENUM(BlueprintType)
enum class EMonsterState : uint8
{
	// 순찰
	Patrol,
	// 경계 (플레이어 발견 후 추적)
	Alert,
	// 공격 대기 (공격 사거리 안)
	AttackWait,
	// 사망
	Dead
};

// 공격 대기 중 이동 방향 (추후 스트레이프 이동 구현 시 사용)
UENUM(BlueprintType)
enum class EStrafeDir : uint8
{
	Forward,
	Back,
	Left,
	Right
};

// HP가 변할 때 (UI 체력바 연동용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMonsterHPChanged, float, CurrentHP, float, MaxHP);
// 사망했을 때
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMonsterDeath, AMonsterBase*, Monster);

UCLASS()
class PROJECT7_API AMonsterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AMonsterBase();

	// 데미지 처리 (UGameplayStatics::ApplyDamage 로 들어옴)
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
		class AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetCurrentHP() const { return CurrentHP; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetMaxHP() const { return MaxHP; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetHPRatio() const { return MaxHP > 0.f ? CurrentHP / MaxHP : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	bool IsDead() const { return State == EMonsterState::Dead; }

	UPROPERTY(BlueprintAssignable, Category = "Monster|HP")
	FOnMonsterHPChanged OnHPChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monster|HP")
	FOnMonsterDeath OnDeath;

protected:

	virtual void BeginPlay() override;

	// AI 갱신 (타이머로 주기적 호출)
	void UpdateAI();

	// 홈 위치 주변의 랜덤 지점으로 이동
	void MoveRandomPoint();

	// 가장 가까운 플레이어 찾기 (없으면 nullptr, OutDistance 는 최대값)
	APawn* FindNearestPlayer(float& OutDistance) const;

	// 상태 전환 헬퍼
	void EnterAlert();
	void EnterAttackWait();
	void ReturnToPatrol();

	// 순찰 대기 끝나면 다음 지점으로 이동
	void OnPatrolWaitFinished();

	// 사망 처리
	virtual void Die();

	// 범위 디버그 표시
	void DrawDebugRanges() const;

	// 이동 속도 변경
	void SetMoveSpeed(float NewSpeed);

protected:

	/* ---------------- AI ---------------- */

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolRadius = 1000.f; // 순찰하는 반경 (스폰 위치 기준)

	UPROPERTY(EditAnywhere, Category = "AI")
	float DetectRange = 800.f; // 플레이어 발견 반경

	UPROPERTY(EditAnywhere, Category = "AI")
	float LoseRange = 1200.f; // 플레이어를 놓치는 반경 (DetectRange 보다 크게)

	UPROPERTY(EditAnywhere, Category = "AI")
	float AttackRange = 150.f; // 공격 대기로 전환되는 반경

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolWaitTime = 2.f; // 위치 이동 후 딜레이 시간

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolSpeed = 200.f; // 순찰하는 속도

	UPROPERTY(EditAnywhere, Category = "AI")
	float ChaseSpeed = 450.f; // 플레이어를 쫓아오는 속도

	UPROPERTY(EditAnywhere, Category = "AI")
	float AIUpdateInterval = 0.2f; // AI 갱신 주기(초)

	UPROPERTY(EditAnywhere, Category = "AI")
	bool bDrawDebug = true; // 범위 디버그용

	/* ---------------- HP ---------------- */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|HP", meta = (ClampMin = "1.0"))
	float MaxHP = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|HP")
	float CurrentHP = 100.f;

	UPROPERTY(EditAnywhere, Category = "Monster|HP")
	float DeadLifeSpan = 5.f; // 사망 후 사라지기까지 시간

private:

	EMonsterState State = EMonsterState::Patrol;
	FVector HomeLocation = FVector::ZeroVector;
	bool bWaiting = false;

	FTimerHandle AITimerHandle;
	FTimerHandle PatrolWaitHandle;
};