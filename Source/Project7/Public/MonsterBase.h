#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MonsterBase.generated.h"

class AMonsterBase;

UENUM(BlueprintType)
enum class EMonsterState : uint8
{
	// ����
	Patrol,
	// ��� (�÷��̾� �߰� �� ����)
	Alert,
	// ���� ��� (���� ��Ÿ� ��)
	AttackWait,
	// ���
	Dead
};

// ���� ��� �� �̵� ���� (���� ��Ʈ������ �̵� ���� �� ���)
UENUM(BlueprintType)
enum class EStrafeDir : uint8
{
	Forward,
	Back,
	Left,
	Right
};

// HP�� ���� �� (UI ü�¹� ������)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMonsterHPChanged, float, CurrentHP, float, MaxHP);
// ������� ��
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMonsterDeath, AMonsterBase*, Monster);

UCLASS()
class PROJECT7_API AMonsterBase : public ACharacter
{
	GENERATED_BODY()

public:

	AMonsterBase();

	// ������ ó�� (UGameplayStatics::ApplyDamage �� ����)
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

	// AI ���� (Ÿ�̸ӷ� �ֱ��� ȣ��)
	void UpdateAI();

	// Ȩ ��ġ �ֺ��� ���� �������� �̵�
	void MoveRandomPoint();

	// ���� ����� �÷��̾� ã�� (������ nullptr, OutDistance �� �ִ밪)
	APawn* FindNearestPlayer(float& OutDistance) const;

	// ���� ��ȯ ����
	void EnterAlert();
	void EnterAttackWait();
	void ReturnToPatrol();

	// ���� ��� ������ ���� �������� �̵�
	void OnPatrolWaitFinished();

	// ��� ó��
	virtual void Die();

	// ���� ����� ǥ��
	void DrawDebugRanges() const;

	// �̵� �ӵ� ����
	void SetMoveSpeed(float NewSpeed);

protected:

	/* ---------------- AI ---------------- */

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolRadius = 1000.f; // �����ϴ� �ݰ� (���� ��ġ ����)

	UPROPERTY(EditAnywhere, Category = "AI")
	float DetectRange = 800.f; // �÷��̾� �߰� �ݰ�

	UPROPERTY(EditAnywhere, Category = "AI")
	float LoseRange = 1200.f; // �÷��̾ ��ġ�� �ݰ� (DetectRange ���� ũ��)

	UPROPERTY(EditAnywhere, Category = "AI")
	float AttackRange = 150.f; // ���� ���� ��ȯ�Ǵ� �ݰ�

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolWaitTime = 2.f; // ��ġ �̵� �� ������ �ð�

	UPROPERTY(EditAnywhere, Category = "AI")
	float PatrolSpeed = 200.f; // �����ϴ� �ӵ�

	UPROPERTY(EditAnywhere, Category = "AI")
	float ChaseSpeed = 450.f; // �÷��̾ �Ѿƿ��� �ӵ�

	UPROPERTY(EditAnywhere, Category = "AI")
	float AIUpdateInterval = 0.2f; // AI ���� �ֱ�(��)

	UPROPERTY(EditAnywhere, Category = "AI")
	bool bDrawDebug = true;

	/* ---------------- HP ---------------- */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Monster|HP", meta = (ClampMin = "1.0"))
	float MaxHP = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Monster|HP")
	float CurrentHP = 100.f;

	UPROPERTY(EditAnywhere, Category = "Monster|HP")
	float DeadLifeSpan = 5.f; // ��� �� ���������� �ð�

private:

	EMonsterState State = EMonsterState::Patrol;
	FVector HomeLocation = FVector::ZeroVector;
	bool bWaiting = false;

	FTimerHandle AITimerHandle;
	FTimerHandle PatrolWaitHandle;
};