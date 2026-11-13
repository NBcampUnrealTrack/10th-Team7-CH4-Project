#include "PlayerAnimInstance.h"
#include "PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

void UPlayerAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	// 매 프레임 Cast 하지 않도록 처음에 한 번 저장
	OwnerCharacter = Cast<APlayerCharacter>(TryGetPawnOwner());
	if (OwnerCharacter)
	{
		MovementComponent = OwnerCharacter->GetCharacterMovement();
	}
}

void UPlayerAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// 에디터 미리보기 창에서는 캐릭터가 없으므로 그냥 종료
	if (!OwnerCharacter || !MovementComponent)
	{
		return;
	}

	const FVector Velocity = MovementComponent->Velocity;

	Speed = Velocity.Size2D();
	VerticalSpeed = Velocity.Z;
	bIsInAir = MovementComponent->IsFalling();
	bIsMoving = Speed > 3.0f && !MovementComponent->GetCurrentAcceleration().IsNearlyZero();
	bIsSprinting = OwnerCharacter->IsSprinting();

	// 이동 방향: 캐릭터가 바라보는 방향 대비 속도 방향의 각도
	if (Speed > 3.0f)
	{
		const FRotator VelocityRot = Velocity.ToOrientationRotator();
		MoveDirection = FRotator::NormalizeAxis(VelocityRot.Yaw - OwnerCharacter->GetActorRotation().Yaw);
	}
	else
	{
		MoveDirection = 0.0f;
	}

	ActionState = OwnerCharacter->GetCharacterState();
	bIsDead = OwnerCharacter->IsDead();
}
