#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

class AMonsterBase;
class UBehaviorTree;
class UHealthComponent;
class UAnimMontage;
class ANavLinkProxy;
class AMagicProjectile;

// 몬스터 공격 타입
UENUM(BlueprintType)
enum class EMonsterType : uint8
{
	Melee	UMETA(DisplayName = "Melee"),	// 근거리
	Ranged	UMETA(DisplayName = "Ranged")	// 원거리
};

UCLASS()
class PROJECT7_API AMonsterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AMonsterBase();

	/* ---------------- HP ---------------- */

	//현재 HP
	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetCurrentHP() const;

	//최대 HP
	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetMaxHP() const;

	//UI용 HP값
	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	float GetHPRatio() const;

	// 죽었을 때
	UFUNCTION(BlueprintPure, Category = "Monster|HP")
	bool IsDead() const;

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

	/* ---------------- 공격 애니메이션 ---------------- */

	// 공격 몽타주 (BP_Monster Class Defaults에서 지정)
	UFUNCTION(BlueprintPure, Category = "Monster|Combat")
	UAnimMontage* GetAttackMontage() const { return AttackMontage; }

	// 공격 모션 재생 중인지 (BT Attack Task가 설정, AnimBP/다른 로직에서 읽기 가능)
	UFUNCTION(BlueprintPure, Category = "Monster|Combat")
	bool IsAttacking() const { return bIsAttacking; }

	void SetAttacking(bool bNewAttacking) { bIsAttacking = bNewAttacking; }

	// 공격 시작 직전에 BT Attack Task 가 호출: 이번 공격에 쓸 몽타주를 반환 (보스는 패턴에 따라 다른 몽타주를 반환)
	virtual UAnimMontage* PrepareAttack() { return AttackMontage; }

	// 공격 몽타주의 타격 시점(AnimNotify)에서 호출. 기본은 몬스터 앞쪽 범위 안의 플레이어에게 근접 데미지
	UFUNCTION(BlueprintCallable, Category = "Monster|Combat")
	virtual void PerformAttackHit();

	// 현재 추적 중인 대상 (Blackboard 의 TargetActor)
	UFUNCTION(BlueprintPure, Category = "Monster|Combat")
	AActor* GetCurrentTarget() const;

	/* ---------------- ID (도감 / 사망 기록) ---------------- */

	// 도감 등록용 종류 ID
	UFUNCTION(BlueprintPure, Category = "Monster|ID")
	FName GetGuideEntryID() const { return GuideEntryID; }

	// 사망 기록용 개체 ID
	UFUNCTION(BlueprintPure, Category = "Monster|ID")
	FName GetMonsterInstanceID() const { return MonsterInstanceID; }

	/* ---------------- NavLink 점프 ---------------- */

	// JumpNavLink가 호출: Destination까지 포물선으로 점프하고, 착지하면 경로 이동을 재개
	void StartLinkJump(ANavLinkProxy* Link, const FVector& Destination, float ArcParam);

	/* ---------------- AI ---------------- */

	// AIController가 읽어서 실행할 Behavior Tree
	UBehaviorTree* GetBehaviorTree() const { return BehaviorTreeAsset; }

	virtual void Landed(const FHitResult& Hit) override;

protected:

	virtual void BeginPlay() override;

	// 사망 처리
	virtual void Die();

	// 이동 속도 변경
	void SetMoveSpeed(float NewSpeed);

	// 점프 종료 처리 (착지 또는 타임아웃)
	void FinishLinkJump();

	// 래그돌(물리 시뮬레이션)로 전환
	void StartRagdoll();

	// Center 중심 구 범위 안의 플레이어에게 데미지. HitSet 을 넘기면 이미 맞은 플레이어는 제외하고 맞은 플레이어를 기록
	void ApplyDamageToPlayersInSphere(const FVector& Center, float Radius, float Damage,
		TSet<TWeakObjectPtr<APawn>>* HitSet = nullptr);

	// [원거리] 투사체 발사. 현재 대상을 조준하고, 대상이 없으면 정면으로 발사
	void FireProjectile();

	// [원거리] 투사체가 나가는 위치 (소켓이 있으면 소켓, 없으면 몬스터 앞쪽 가슴 높이)
	FVector GetProjectileSpawnLocation() const;

	// 사망 시 도감 처치 기록 + 개체 사망 기록
	void ReportDeath(AController* Killer);

	// GameInstance 에 저장할 개체 사망 기록 ID (스테이지_개체ID). 개체 ID가 없으면 NAME_None
	FName GetDeadRecordID() const;

protected:

	//데미지 받은 이후 체력
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|HP")
	TObjectPtr<UHealthComponent> Health;

	UFUNCTION()
	void HandleDeath(AController* Killer);

	/* ---------------- ID ---------------- */

	// 도감 등록용 종류 ID. 같은 종류의 몬스터는 모두 같은 값 (예: StoneGolem)
	// FieldGuideData 에 Category = Monster 로 등록된 EntryID 와 정확히 같아야 함. BP Class Defaults 에서 지정
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Monster|ID")
	FName GuideEntryID;

	// 사망 기록용 개체 ID. 레벨에 배치한 몬스터마다 고유해야 함 (예: StoneGolem_01)
	// 비어 있으면 이어하기 때 죽은 몬스터가 다시 나타남. 복제 후에는 반드시 값을 바꿀 것
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Monster|ID")
	FName MonsterInstanceID;

	/* ---------------- 설정값 ---------------- */

	// 공격 방식: Melee = 몬스터 앞쪽 범위에 근접 공격, Ranged = 투사체(화살 등) 발사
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

	// 공격 애니메이션 몽타주 (AnimBP에 DefaultSlot이 있어야 재생됨)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat")
	TObjectPtr<UAnimMontage> AttackMontage;

	// [근접] 한 번 타격할 때 주는 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat",
		meta = (ClampMin = "0.0", EditCondition = "MonsterType == EMonsterType::Melee", EditConditionHides))
	float AttackDamage = 10.f;

	// [근접] 타격 범위(구) 중심: 몬스터 앞쪽으로 얼마나 떨어뜨릴지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat",
		meta = (ClampMin = "0.0", EditCondition = "MonsterType == EMonsterType::Melee", EditConditionHides))
	float AttackHitForwardOffset = 100.f;

	// [근접] 타격 범위(구) 반지름
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat",
		meta = (ClampMin = "0.0", EditCondition = "MonsterType == EMonsterType::Melee", EditConditionHides))
	float AttackHitRadius = 150.f;

	// 타격 범위를 빨간 구로 표시 (범위 조정용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Combat")
	bool bDrawAttackDebug = false;

	/* ---------------- 원거리 (Monster Type 이 Ranged 일 때만 사용) ---------------- */

	// 발사할 투사체 (AMagicProjectile 을 부모로 한 블루프린트. 화살이면 BP_ArrowProjectile 등)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Ranged",
		meta = (EditCondition = "MonsterType == EMonsterType::Ranged", EditConditionHides))
	TSubclassOf<AMagicProjectile> ProjectileClass;

	// 투사체 적중 시 데미지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Ranged",
		meta = (ClampMin = "0.0", EditCondition = "MonsterType == EMonsterType::Ranged", EditConditionHides))
	float ProjectileDamage = 10.f;

	// 투사체가 나가는 위치(소켓 이름, 예: 활/손 소켓). 비워 두면 몬스터 앞쪽 가슴 높이에서 발사
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Ranged",
		meta = (EditCondition = "MonsterType == EMonsterType::Ranged", EditConditionHides))
	FName ProjectileSocketName;

	/* ---------------- 사망 ---------------- */

	// 사망 애니메이션 몽타주 (AnimBP에 DefaultSlot 필요). 비워 두면 죽자마자 래그돌
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Death")
	TObjectPtr<UAnimMontage> DeathMontage;

	// 사망 모션이 끝나갈 때 래그돌로 전환할지 (스켈레탈 메시에 Physics Asset 필요)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|Death")
	bool bRagdollAfterDeath = true;

	UPROPERTY(EditAnywhere, Category = "Monster|HP")
	float DeadLifeSpan = 5.f; // 사망 모션(있다면)이 끝난 뒤 사라지기까지 시간

private:

	FVector HomeLocation = FVector::ZeroVector;

	bool bIsAttacking = false;
	bool bRagdolling = false;
	FTimerHandle RagdollTimerHandle;

	// 점프 중 경로 이동을 재개해야 하는 NavLink
	TWeakObjectPtr<ANavLinkProxy> PendingJumpLink;
	FTimerHandle LinkJumpTimeoutHandle;
};
