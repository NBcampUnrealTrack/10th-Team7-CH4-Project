#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CombatTypes.h"
#include "PlayerAnimInstance.generated.h"

class APlayerCharacter;
class UCharacterMovementComponent;

UCLASS()
class PROJECT7_API UPlayerAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	// 수평 이동 속도 (Idle/Walk/Run 블렌드스페이스 입력)
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float Speed = 0.0f;

	// 이동 방향 (-180 ~ 180, 정면 0). 8방향 블렌드스페이스용
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float MoveDirection = 0.0f;

	// 실제로 움직이는 중인지 (속도 + 입력 가속도 둘 다 있을 때)
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsMoving = false;

	// 공중 (점프 / 낙하)
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsInAir = false;

	// 위로 올라가는 중인지 (점프 시작 / 낙하 루프 구분)
	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	float VerticalSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Movement")
	bool bIsSprinting = false;

	UPROPERTY(BlueprintReadOnly, Category = "State")
	bool bIsDead = false;

	UPROPERTY(BlueprintReadOnly, Category = "State")
	ECharacterState ActionState = ECharacterState::Idle;

private:
	UPROPERTY(Transient)
	TObjectPtr<APlayerCharacter> OwnerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> MovementComponent;
};
