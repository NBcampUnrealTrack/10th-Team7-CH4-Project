#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

class AMonsterBase;
class UBehaviorTree;

// 몬스터 공격 타입
UENUM(BlueprintType)
enum class EMonsterType : uint8
{
	Melee	UMETA(DisplayName = "Melee"),	// 근거리
	Ranged	UMETA(DisplayName = "Ranged")	// 원거리
};

// HP가 변할 때 (UI 체력바 연동용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMonsterHPChanged, float, CurrentHP, float, MaxHP);

// 몬스터가 죽었을 때
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMonsterDeath, AMonsterBase*, DeadMonster);

UCLASS()
class PROJECT7_API AMonsterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AMonsterBase();

	// 데미지 처리 (UGameplayStatics::ApplyDamage 로 들어옴)
	virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	/* ---------------- HP ---------------- */

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetCurrentHP() const { return CurrentHP; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetMaxHP() const { return MaxHP; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetHPRatio() const { return MaxHP > 0.f ? CurrentHP / MaxHP : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	bool IsDead() const { return bIsDead; }

	/* ---------------- 타입 ---------------- */

	UFUNCTION(BlueprintPure, Category = "Monster|Type")
	EMonsterType GetMonsterType() const { return MonsterType; }

	UFUNCTION(BlueprintPure, Category = "Monster|Type")
	bool IsMelee() const { return MonsterType == EMonsterType::Melee; }

	UFUNCTION(BlueprintPure, Category = "Monster|Type")
	bool IsRanged() const { return MonsterType == EMonsterType::Ranged; }

	/* ---------------- 이동 / 전투 ---------------- */

	// 걷기 속도로 전환 (순찰 등) - BT Task에서 호출
	UFUNCTION(BlueprintCallable, Category = "Monster|Move")
	void SetWalking();

	// 달리기 속도로 전환 (추적 등) - BT Task에서 호출
	UFUNCTION(BlueprintCallable, Category = "Monster|Move")
	void SetRunning();

	// 생성된 위치 (배회의 중심점)
	UFUNCTION(BlueprintPure, Category = "Monster|Move")
	FVector GetHomeLocation() const { return HomeLocation; }

	// 생성 위치에서 배회할 수 있는 최대 반경
	UFUNCTION(BlueprintPure, Category = "Monster|Move")
	float GetPatrolRadius() const { return PatrolRadius; }

	/* ---------------- 시야 (AIController가 빙의 시 읽어감) ---------------- */

	UFUNCTION(BlueprintPure, Category = "Monster|Perception")
	float GetSightRadius() const { return SightRadius; }

	UFUNCTION(BlueprintPure, Category = "Monster|Perception")
	float GetLoseSightRadius() const { return LoseSightRadius; }

	UFUNCTION(BlueprintPure, Category = "Monster|Perception")
	float GetSightAngle() const { return SightAngle; }

	// 공격 가능 거리 (이 거리까지 접근하면 멈춤)
	UFUNCTION(BlueprintPure, Category = "Monster|Combat")
	float GetAttackRange() const { return AttackRange; }

	/* ---------------- AI ---------------- */

	// AIController가 읽어서 실행할 Behavior Tree
	UBehaviorTree* GetBehaviorTree() const { return BehaviorTreeAsset; }

	/* ---------------- 이벤트 ---------------- */

	UPROPERTY(BlueprintAssignable, Category = "Monster|Event")
	FOnMonsterHPChanged OnHPChanged;

	UPROPERTY(BlueprintAssignable, Category = "Monster|Event")
	FOnMonsterDeath OnDeath;

protected:

	virtual void BeginPlay() override;

	// 사망 처리
	virtual void Die();

	// 이동 속도 변경
	void SetMoveSpeed(float NewSpeed);

protected:

	/* ---------------- 설정값 ---------------- */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Type")
	EMonsterType MonsterType = EMonsterType::Melee;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|AI")
	TObjectPtr<UBehaviorTree> BehaviorTreeAsset;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Move", meta = (ClampMin = "0.0"))
	float WalkSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Move", meta = (ClampMin = "0.0"))
	float RunSpeed = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Move", meta = (ClampMin = "0.0"))
	float PatrolRadius = 1000.f;

	// 이 거리 안에 들어오면 플레이어를 발견
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Perception", meta = (ClampMin = "0.0"))
	float SightRadius = 500.f;

	// 이미 발견한 플레이어를 이 거리 밖으로 벗어나야 놓침 (SightRadius보다 크게 해야함!)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Perception", meta = (ClampMin = "0.0"))
	float LoseSightRadius = 650.f;

	// 시야각 (정면 기준 좌우 각도. 60이면 총 120도)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Perception", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SightAngle = 60.f;

	// 근거리는 짧게, 원거리는 길게 설정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat", meta = (ClampMin = "0.0"))
	float AttackRange = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|HP", meta = (ClampMin = "1.0"))
	float MaxHP = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|HP")
	float CurrentHP = 100.f;

	UPROPERTY(EditAnywhere, Category = "Monster|HP")
	float DeadLifeSpan = 5.f; // 사망 후 사라지기까지 시간

private:

	bool bIsDead = false;
	FVector HomeLocation = FVector::ZeroVector;
};