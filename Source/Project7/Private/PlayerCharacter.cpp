// PlayerCharacter.cpp

#include "PlayerCharacter.h"
#include "Engine/GameInstance.h"
#include "LoadingFadeWidget.h"
#include "LoadingTransitionSubsystem.h"
#include "GameOverWidget.h"
#include "Kismet/GameplayStatics.h"

#include "StatComponent.h"
#include "PlayerHealthComponent.h"
#include "CombatComponent.h"
#include "PotionComponent.h"
#include "InteractionComponent.h"
#include "GuideInteractionComponent.h"
#include "A7GuideInteractable.h"
#include "A7FieldGuideComponent.h"
#include "A7GameMode.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/DamageEvents.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/RootMotionSource.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "TimerManager.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// ── 체형: 여자아이 ~ 청소년 (키 약 150~160cm) ──
	//  캡슐 높이 = HalfHeight x 2 = 156cm, 반지름 30cm (성인 마네킹은 88 / 34)
	//  메시는 발이 캡슐 바닥에 닿도록 -HalfHeight 만큼 내리고, 언리얼 마네킹 기준 -90도 회전
	//  ※ BP_PlayerCharacter 에서 이미 값을 바꿨다면 BP 값이 우선된다.
	GetCapsuleComponent()->InitCapsuleSize(30.0f, 78.0f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -78.0f), FRotator(0.0f, -90.0f, 0.0f));

	// ── 카메라 ──
	//  스프링암: 캐릭터 뒤에서 카메라를 들고 있는 "셀카봉". 벽에 막히면 자동으로 당겨진다.
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 50.0f));   // 캡슐 중심보다 위 = 어깨~머리 높이를 바라봄
	SpringArm->TargetArmLength = 330.0f;                          // 키가 작으니 성인 기준(400)보다 가깝게
	SpringArm->bUsePawnControlRotation = true;                    // 마우스 회전을 따라 돈다
	SpringArm->bEnableCameraLag = true;                           // 카메라가 살짝 늦게 따라와서 부드러움
	SpringArm->CameraLagSpeed = 12.0f;
	SpringArm->SocketOffset = FVector(0.0f, 45.0f, 0.0f);         // 카메라를 오른쪽으로 -> 캐릭터가 화면 중앙보다 살짝 왼쪽
	SpringArm->bDoCollisionTest = true;                           // 벽에 막히면 카메라를 당긴다
	SpringArm->ProbeChannel = ECC_Camera;
	SpringArm->ProbeSize = 20.0f;                                 // 카메라가 벽에 너무 붙어 벽 속이 보이지 않도록 여유

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;                      // 회전은 스프링암이 담당

	// ── 3인칭 회전 규칙 ──
	//  카메라를 돌려도 캐릭터는 그대로, 이동하는 방향으로 몸을 돌린다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
	MoveComp->MaxWalkSpeed = JogSpeed;
	MoveComp->MinAnalogWalkSpeed = 20.0f;
	MoveComp->BrakingDecelerationWalking = 2000.0f;   // 키를 떼면 빨리 멈춤 (미끄러짐 방지)
	MoveComp->JumpZVelocity = 450.0f;
	MoveComp->AirControl = 0.35f;

	// ── 게임플레이 컴포넌트 ──
	// 체력: 팀원 UHealthComponent 를 상속한 플레이어 전용 버전 (최대체력 기본값은 Health 의 MaxHP)
	HealthComponent = CreateDefaultSubobject<UPlayerHealthComponent>(TEXT("Health"));
	// 공격력 / 방어력 / 보너스
	StatComponent = CreateDefaultSubobject<UStatComponent>(TEXT("Stat"));
	CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));
	PotionComponent = CreateDefaultSubobject<UPotionComponent>(TEXT("Potion"));
	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction"));
}

/* ================================================================== */
/*  시작 / 매 프레임                                                    */
/* ================================================================== */

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();   // 여기서 모든 컴포넌트의 BeginPlay 가 먼저 실행된다

	bDefaultOrientToMovement = GetCharacterMovement()->bOrientRotationToMovement;
	BaseCameraTargetOffset = SpringArm->TargetOffset;

	SetupLocalPlayerSettings();

	HealthComponent->OnDeath.AddDynamic(this, &APlayerCharacter::HandleDeath);
	StatComponent->OnGuideBonusUnlocked.AddDynamic(this, &APlayerCharacter::HandleGuideBonusUnlocked);
	CombatComponent->OnSkillUpgraded.AddDynamic(this, &APlayerCharacter::HandleSkillUpgraded);
	CombatComponent->OnEnemyKilled.AddDynamic(this, &APlayerCharacter::HandleEnemyKilled);

	BindFieldGuide();
}

void APlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// 리스폰 등으로 컨트롤러가 다시 붙을 때도 입력이 살아있도록
	SetupLocalPlayerSettings();
}

void APlayerCharacter::SetupLocalPlayerSettings()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	// Enhanced Input: 어떤 키가 어떤 액션인지 적힌 매핑 컨텍스트 등록
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			// 우선순위를 높게 등록 -> 다른 IMC 가 같은 키를 써도 캐릭터 입력이 먼저 처리된다
			Subsystem->AddMappingContext(DefaultMappingContext, MappingContextPriority);
			UE_LOG(LogTemp, Log, TEXT("[Player] Mapping context added: %s (priority %d)"),
				*DefaultMappingContext->GetName(), MappingContextPriority);
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[Player] DefaultMappingContext is not set in BP_PlayerCharacter."));
		}
	}

	// 카메라 상하 각도 제한 (땅 밑이나 머리 바로 위를 보지 않도록)
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->ViewPitchMin = CameraPitchMin;
		PC->PlayerCameraManager->ViewPitchMax = CameraPitchMax;
	}
}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateMovementSpeed(DeltaTime);
	UpdateAttackTurn(DeltaTime);
	UpdateUpperBodyAim(DeltaTime);
	UpdateCameraCollision(DeltaTime);

	// 바빠서 미뤄둔 기뻐하기 모션 -> 행동 가능해지면 재생
	if (bCelebratePending && CanStartAction())
	{
		bCelebratePending = false;
		PlayCelebrate();
	}
}

void APlayerCharacter::UpdateMovementSpeed(float DeltaTime)
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	const bool bMovingOnGround = MoveComp->Velocity.SizeSquared2D() > 100.0f && !MoveComp->IsFalling();

	// Shift 를 누르고 + 땅에서 움직이는 중 + 다른 행동 중이 아닐 때만 질주
	bIsSprinting = bWantsSprint && bMovingOnGround && CharacterState == ECharacterState::Idle;

	float TargetSpeed = JogSpeed;
	if (bIsSprinting)
	{
		TargetSpeed = SprintSpeed;
	}
	else if (CharacterState == ECharacterState::DrinkingPotion)
	{
		TargetSpeed = DrinkingMoveSpeed;
	}
	else if (IsAttackingState())
	{
		TargetSpeed = JogSpeed * AttackMoveSpeedScale;
	}

	MoveComp->MaxWalkSpeed = TargetSpeed;
}

void APlayerCharacter::UpdateCameraCollision(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !SpringArm || !Camera || !IsLocallyControlled())
	{
		return;
	}

	// 1) 벽 때문에 카메라가 얼마나 당겨지는지 "원래 위치" 기준으로 직접 검사
	//    (올린 높이를 기준으로 검사하면 올렸다 내렸다 떨리므로)
	float TargetRaise = 0.0f;
	float FreeDistance = SpringArm->TargetArmLength;

	if (CameraWallRaise > 0.0f && SpringArm->bDoCollisionTest && SpringArm->TargetArmLength > 1.0f)
	{
		const FVector Origin = SpringArm->GetComponentLocation() + BaseCameraTargetOffset;
		const FRotator ArmRotation = SpringArm->GetTargetRotation();
		const FVector Desired = Origin - ArmRotation.Vector() * SpringArm->TargetArmLength
			+ FRotationMatrix(ArmRotation).TransformVector(SpringArm->SocketOffset);

		FCollisionQueryParams Params(SCENE_QUERY_STAT(CameraWallCheck), false, this);
		FHitResult Hit;
		if (World->SweepSingleByChannel(Hit, Origin, Desired, FQuat::Identity, SpringArm->ProbeChannel,
			FCollisionShape::MakeSphere(SpringArm->ProbeSize), Params))
		{
			// 원래 거리의 절반보다 더 당겨지면 그만큼 위로 올린다
			const float Alpha = FMath::Clamp((0.5f - Hit.Time) / 0.5f, 0.0f, 1.0f);
			TargetRaise = CameraWallRaise * Alpha;
			FreeDistance = SpringArm->TargetArmLength * Hit.Time;
		}
	}

	CurrentCameraRaise = FMath::FInterpTo(CurrentCameraRaise, TargetRaise, DeltaTime, 8.0f);

	// 2) 스프링암 시작점을 위로 올림 -> 카메라가 머리 위에서 내려다보는 위치로
	SpringArm->TargetOffset = BaseCameraTargetOffset + FVector(0.0f, 0.0f, CurrentCameraRaise);

	// 올라간 만큼 카메라를 아래로 숙여서 캐릭터가 화면에 계속 보이도록
	const float LookDownPitch = CurrentCameraRaise > 0.5f
		? FMath::RadiansToDegrees(FMath::Atan2(CurrentCameraRaise, FMath::Max(FreeDistance, 40.0f))) * 0.6f
		: 0.0f;
	Camera->SetRelativeRotation(FRotator(-LookDownPitch, 0.0f, 0.0f));

	// 3) 그래도 카메라가 머리 안까지 들어오면 내 화면에서만 캐릭터를 숨긴다 (속이 비쳐 보이는 것 방지)
	if (CameraHideCharacterDistance > 0.0f && GetMesh())
	{
		const FVector Head = GetActorLocation()
			+ FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 15.0f);
		const bool bTooClose = FVector::Dist(Camera->GetComponentLocation(), Head) < CameraHideCharacterDistance;
		if (bTooClose != bMeshHiddenByCamera)
		{
			bMeshHiddenByCamera = bTooClose;
			GetMesh()->SetOwnerNoSee(bTooClose);
		}
	}
}

/* ================================================================== */
/*  입력                                                               */
/* ================================================================== */

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		return;
	}

	// Triggered : 누르고 있는 동안 매 프레임 / Started : 누른 순간 / Completed : 뗀 순간
	// (BP 에서 지정 안 한 액션은 건너뛴다 -> 아직 IA 를 안 만들어도 에러 없음)
	if (MoveAction)
	{
		EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		EIC->BindAction(MoveAction, ETriggerEvent::Completed, this, &APlayerCharacter::OnMoveReleased);
	}
	if (LookAction)
	{
		EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
	}
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &APlayerCharacter::OnJumpStarted);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &APlayerCharacter::OnJumpCompleted);
	}
	if (SprintAction)
	{
		EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &APlayerCharacter::OnSprintStarted);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &APlayerCharacter::OnSprintCompleted);
	}
	if (AttackAction) { EIC->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::OnAttack); }
	if (Skill1Action) { EIC->BindAction(Skill1Action, ETriggerEvent::Started, this, &APlayerCharacter::OnSkill1); }
	if (Skill2Action) { EIC->BindAction(Skill2Action, ETriggerEvent::Started, this, &APlayerCharacter::OnSkill2); }
	if (DodgeAction) { EIC->BindAction(DodgeAction, ETriggerEvent::Started, this, &APlayerCharacter::OnDodge); }
	if (InteractAction) { EIC->BindAction(InteractAction, ETriggerEvent::Started, this, &APlayerCharacter::OnInteract); }
	if (UsePotionAction) { EIC->BindAction(UsePotionAction, ETriggerEvent::Started, this, &APlayerCharacter::OnUsePotion); }
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	// 카메라가 보는 방향(Yaw)을 기준으로 앞/오른쪽을 구한다
	const FVector2D Input = Value.Get<FVector2D>();
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FVector Forward = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
	const FVector Right = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	// 이동이 막혀 있어도 방향은 기억 (공격 방향 전환용)
	CachedMoveInput = (Forward * Input.Y + Right * Input.X).GetSafeNormal2D();

	// 기뻐하기 모션 중 이동 입력 -> 모션 취소하고 바로 움직이기
	if (CharacterState == ECharacterState::Celebrating)
	{
		StopAnimMontage(CelebrateMontage);
		return;
	}

	if (!CanMove())
	{
		return;
	}

	AddMovementInput(Forward, Input.Y);
	AddMovementInput(Right, Input.X);
}

void APlayerCharacter::OnMoveReleased()
{
	CachedMoveInput = FVector::ZeroVector;
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	// 카메라 회전은 어떤 상태에서든 허용 (쓰러져 있어도 주변을 볼 수 있게)
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
}

void APlayerCharacter::OnJumpStarted()
{
	if (CharacterState == ECharacterState::Idle)
	{
		Jump();
	}
}

void APlayerCharacter::OnJumpCompleted()
{
	StopJumping();
}

void APlayerCharacter::OnSprintStarted() { bWantsSprint = true; }
void APlayerCharacter::OnSprintCompleted() { bWantsSprint = false; }

void APlayerCharacter::OnAttack()
{
	CombatComponent->TryBasicAttack();
}

void APlayerCharacter::OnSkill1()
{
	CombatComponent->TrySkill(EAttackType::Skill1);
}

void APlayerCharacter::OnSkill2()
{
	CombatComponent->TrySkill(EAttackType::Skill2);
}

/* ================================================================== */
/*  상태 관리                                                           */
/* ================================================================== */

bool APlayerCharacter::CanStartAction() const
{
	return CharacterState == ECharacterState::Idle
		&& !GetCharacterMovement()->IsFalling();
}

bool APlayerCharacter::CanMove() const
{
	switch (CharacterState)
	{
	case ECharacterState::Idle:           return true;
	case ECharacterState::DrinkingPotion: return bCanMoveWhileDrinking;
	case ECharacterState::Attacking:      return bCanMoveWhileAttacking;
	case ECharacterState::UsingSkill:     return bCanMoveWhileUsingSkill;
	default:                              return false;
	}
}

void APlayerCharacter::SetCharacterState(ECharacterState NewState)
{
	if (CharacterState == NewState)
	{
		return;
	}

	const ECharacterState OldState = CharacterState;
	CharacterState = NewState;

	// 공격 중 이동할 때 몸이 이동 방향으로 돌아가 버리면 엉뚱한 곳을 때리므로,
	// 공격 상태 동안은 "이동 방향으로 회전" 을 끄고 공격 방향을 유지한다.
	GetCharacterMovement()->bOrientRotationToMovement =
		(bKeepFacingWhileAttacking && IsAttackingState()) ? false : bDefaultOrientToMovement;

	OnCharacterStateChanged.Broadcast(OldState, NewState);
}

void APlayerCharacter::ReturnToIdle()
{
	bCurrentActionSuperArmor = false;
	SetCharacterState(ECharacterState::Idle);
}

bool APlayerCharacter::PlayActionMontage(UAnimMontage* Montage, ECharacterState NewState, float PlayRate, bool bSuperArmor)
{
	UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Montage || !AnimInstance)
	{
		return false;
	}

	// 새 행동 번호 발급. 이전 몽타주의 "끝났어요" 콜백은 번호가 달라서 무시된다.
	//  (콤보 2타가 1타를 끊고 들어올 때, 1타 종료 콜백이 상태를 Idle 로 되돌리는 버그 방지)
	const int32 Serial = ++ActionSerial;

	bCurrentActionSuperArmor = bSuperArmor;
	SetCharacterState(NewState);

	const float Duration = AnimInstance->Montage_Play(Montage, PlayRate);
	if (Duration <= 0.0f)
	{
		ReturnToIdle();
		return false;
	}

	FOnMontageEnded EndDelegate = FOnMontageEnded::CreateUObject(this, &APlayerCharacter::OnActionMontageEnded, Serial);
	AnimInstance->Montage_SetEndDelegate(EndDelegate, Montage);
	return true;
}

void APlayerCharacter::OnActionMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Serial)
{
	// 이미 다음 행동이 시작됐으면 무시
	if (Serial != ActionSerial || IsDead())
	{
		return;
	}

	// 몽타주에 노티파이를 안 넣었어도, 끝까지 재생됐다면 효과는 적용해준다
	if (!bInterrupted)
	{
		ApplyPendingPotion();
		ApplyPendingInteraction();
	}
	bPotionPending = false;
	PendingInteractTarget = nullptr;

	if (CharacterState == ECharacterState::Attacking || CharacterState == ECharacterState::UsingSkill)
	{
		CombatComponent->OnAttackFinished();
	}

	ReturnToIdle();
}

void APlayerCharacter::FaceMovementInputDirection()
{
	if (!CachedMoveInput.IsNearlyZero())
	{
		FaceDirection(CachedMoveInput);
	}
}

void APlayerCharacter::FaceDirection(const FVector& Direction, bool bInstant)
{
	const FVector Flat = Direction.GetSafeNormal2D();
	if (Flat.IsNearlyZero())
	{
		return;
	}

	FacingTargetYaw = Flat.Rotation().Yaw;
	if (bInstant || AttackTurnSpeed <= 0.0f)
	{
		bTurningToFacing = false;
		SetActorRotation(FRotator(0.0f, FacingTargetYaw, 0.0f));
		return;
	}
	bTurningToFacing = true;
}

FVector APlayerCharacter::GetDesiredFacingDirection() const
{
	return bTurningToFacing ? FRotator(0.0f, FacingTargetYaw, 0.0f).Vector() : GetActorForwardVector().GetSafeNormal2D();
}

void APlayerCharacter::UpdateAttackTurn(float DeltaTime)
{
	const bool bAttacking = IsAttackingState();

	// 공격 중 노린 적이 있으면 그 적 방향을 계속 목표로 삼는다 (적이 움직여도 따라 돈다)
	AActor* AimTarget = (bAttacking && bTrackTargetWhileAttacking && CombatComponent) ? CombatComponent->GetAimTarget() : nullptr;
	if (IsValid(AimTarget) && AttackTurnSpeed > 0.0f)
	{
		const FVector ToTarget = (AimTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			FacingTargetYaw = ToTarget.Rotation().Yaw;
			bTurningToFacing = true;
		}
	}
	else
	{
		AimTarget = nullptr;
	}

	// 공격이 끝났으면 이동 방향 회전(RotationRate)에게 맡긴다
	if (!bAttacking)
	{
		bTurningToFacing = false;
	}

	// 적을 향해 도는 중에는 "이동 방향으로 회전" 을 잠시 끈다. (둘이 싸우면 몸이 떨리거나 적을 못 본다)
	const bool bHoldFacing = bAttacking && (bKeepFacingWhileAttacking || bTurningToFacing);
	GetCharacterMovement()->bOrientRotationToMovement = bHoldFacing ? false : bDefaultOrientToMovement;

	if (!bTurningToFacing)
	{
		return;
	}

	// 처음엔 빠르게, 목표에 가까워질수록 천천히 (끝에서 툭 멈추지 않도록)
	const float CurrentYaw = GetActorRotation().Yaw;
	const float Delta = FRotator::NormalizeAxis(FacingTargetYaw - CurrentYaw);
	const float Speed = AttackTurnSpeed * FMath::Clamp(FMath::Abs(Delta) / 45.0f, 0.25f, 1.0f);
	const float Step = FMath::Clamp(Delta, -Speed * DeltaTime, Speed * DeltaTime);
	SetActorRotation(FRotator(0.0f, CurrentYaw + Step, 0.0f));

	// 다 돌았으면 끝 (적을 추적 중이면 다음 프레임에 다시 목표가 갱신된다)
	if (!AimTarget && FMath::Abs(Delta - Step) < 0.5f)
	{
		bTurningToFacing = false;
	}
}

void APlayerCharacter::UpdateUpperBodyAim(float DeltaTime)
{
	float TargetYaw = 0.0f;

	// 공격 중 + 노린 적이 살아 있으면 -> 몸 정면과 적 방향의 차이만큼 상체를 비튼다
	const AActor* Target = (IsAttackingState() && CombatComponent) ? CombatComponent->GetAimTarget() : nullptr;
	if (Target && MaxUpperBodyAimYaw > 0.0f)
	{
		const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			const float Delta = FRotator::NormalizeAxis(ToTarget.Rotation().Yaw - GetActorRotation().Yaw);
			TargetYaw = FMath::Clamp(Delta, -MaxUpperBodyAimYaw, MaxUpperBodyAimYaw);
		}
	}

	UpperBodyAimYaw = UpperBodyAimInterpSpeed > 0.0f
		? FMath::FInterpTo(UpperBodyAimYaw, TargetYaw, DeltaTime, UpperBodyAimInterpSpeed)
		: TargetYaw;
}

float APlayerCharacter::GetLocomotionDirection() const
{
	const FVector Vel = GetVelocity().GetSafeNormal2D();
	if (Vel.IsNearlyZero())
	{
		return 0.0f;
	}
	return FRotator::NormalizeAxis(Vel.Rotation().Yaw - GetActorRotation().Yaw);
}

void APlayerCharacter::AddInvincibleLock()
{
	++InvincibleLockCount;
}

void APlayerCharacter::RemoveInvincibleLock()
{
	InvincibleLockCount = FMath::Max(InvincibleLockCount - 1, 0);
}

/* ================================================================== */
/*  회피                                                               */
/* ================================================================== */

void APlayerCharacter::OnDodge()
{
	// 평타 중에는 회피로 캔슬 가능 (스킬은 불가)
	const bool bCanCancelAttack = CharacterState == ECharacterState::Attacking;
	if (GetCharacterMovement()->IsFalling())
	{
		return;
	}
	if (!CanStartAction() && !bCanCancelAttack)
	{
		return;
	}

	if (bCanCancelAttack)
	{
		CombatComponent->CancelAttack();
	}

	// 백스텝인지 결정: 백스텝 몽타주가 있고 + (항상 백스텝 / 방향키 없음 / 몸 기준 뒤쪽 입력)
	const FVector Facing = GetActorForwardVector().GetSafeNormal2D();
	bool bBackstep = bAlwaysBackstep;   // 항상 백스텝이면 몽타주 유무와 상관없이 뒤로
	if (!bBackstep && DodgeBackMontage)
	{
		if (CachedMoveInput.IsNearlyZero())
		{
			bBackstep = true;
		}
		else
		{
			const float CosAngle = FVector::DotProduct(Facing, CachedMoveInput.GetSafeNormal2D());
			bBackstep = CosAngle <= FMath::Cos(FMath::DegreesToRadians(DodgeBackAngle));
		}
	}

	FVector DashDir;
	float DashSpeed;
	float DashDuration;
	UAnimMontage* MontageToPlay;

	if (bBackstep)
	{
		// 몸은 그대로 두고 뒤로 물러난다
		bTurningToFacing = false;
		DashDir = -Facing;
		DashSpeed = DodgeBackDashSpeed > 0.0f ? DodgeBackDashSpeed : DodgeDashSpeed;
		DashDuration = DodgeBackDashDuration > 0.0f ? DodgeBackDashDuration : DodgeDashDuration;
		MontageToPlay = DodgeBackMontage ? DodgeBackMontage.Get() : DodgeMontage.Get();
	}
	else
	{
		// 입력 방향으로 구른다 (입력이 없으면 바라보는 방향). 회피는 즉시 돌아야 한다.
		if (!CachedMoveInput.IsNearlyZero())
		{
			FaceDirection(CachedMoveInput, true);
		}
		DashDir = GetActorForwardVector();
		DashSpeed = DodgeDashSpeed;
		DashDuration = DodgeDashDuration;
		MontageToPlay = DodgeMontage;
	}

	if (MontageToPlay)
	{
		if (!PlayActionMontage(MontageToPlay, ECharacterState::Dodging))
		{
			return;
		}
	}
	else
	{
		// 회피 모션이 아직 없을 때: 모션 없이 빠르게 미끄러지는 회피 (무적 포함)
		const int32 Serial = ++ActionSerial;   // 끊긴 공격 몽타주의 종료 콜백 무시
		StopAnimMontage();
		bCurrentActionSuperArmor = false;
		SetCharacterState(ECharacterState::Dodging);

		GetWorldTimerManager().SetTimer(DodgeEndTimerHandle, FTimerDelegate::CreateWeakLambda(this, [this, Serial]()
		{
			if (Serial == ActionSerial && CharacterState == ECharacterState::Dodging)
			{
				ReturnToIdle();
			}
		}), DashDuration, false);

		// 모션이 없으면 루트모션도 없으니 반드시 밀어준다
		if (DashSpeed <= 0.0f)
		{
			DashSpeed = 900.0f;
		}
	}

	// 무적 시간 (i-frame)
	if (DodgeInvincibleTime > 0.0f)
	{
		FTimerManager& TM = GetWorldTimerManager();
		if (TM.IsTimerActive(DodgeInvincibleTimerHandle))
		{
			TM.ClearTimer(DodgeInvincibleTimerHandle);
			RemoveInvincibleLock();
		}
		AddInvincibleLock();
		TM.SetTimer(DodgeInvincibleTimerHandle, this, &APlayerCharacter::RemoveInvincibleLock, DodgeInvincibleTime, false);
	}

	// 루트모션 없는 회피 애니메이션용 (모션이 없을 때도 사용)
	//  ※ 예전 LaunchCharacter 방식은 캐릭터를 "공중" 상태로 만들어서,
	//    내리막에서는 붕 떠서 회피가 끊기고 / 오르막에서는 경사에 막혀 거의 못 움직였다.
	//    지금은 땅을 따라 일정 속도로 이동시킨다.
	if (DashSpeed > 0.0f)
	{
		StartDodgeDash(DashDir, DashSpeed, DashDuration);
	}
}

void APlayerCharacter::StartDodgeDash(const FVector& Direction, float Speed, float Duration)
{
	StopDodgeDash();

	const FVector Flat = Direction.GetSafeNormal2D();
	if (Flat.IsNearlyZero())
	{
		return;
	}

	// RootMotionSource: 애니메이션 루트모션처럼 이동을 덮어쓴다.
	//  - 수평 속도만 정하고 높이(Z)는 무시 -> 걷기 상태로 경사를 따라 붙어서 이동
	//  - 끝나면 속도를 조깅 속도로 줄여서 미끄러지지 않게
	TSharedPtr<FRootMotionSource_ConstantForce> Dash = MakeShared<FRootMotionSource_ConstantForce>();
	Dash->InstanceName = TEXT("PlayerDodgeDash");
	Dash->AccumulateMode = ERootMotionAccumulateMode::Override;
	Dash->Priority = 5;
	Dash->Force = Flat * Speed;
	Dash->Duration = Duration;
	Dash->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	Dash->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	Dash->FinishVelocityParams.ClampVelocity = JogSpeed;

	DodgeRootMotionID = GetCharacterMovement()->ApplyRootMotionSource(Dash);
}

void APlayerCharacter::StopDodgeDash()
{
	if (DodgeRootMotionID != 0)
	{
		GetCharacterMovement()->RemoveRootMotionSourceByID(DodgeRootMotionID);
		DodgeRootMotionID = 0;
	}
}

/* ================================================================== */
/*  피격 / 사망 / 부활                                                  */
/* ================================================================== */

float APlayerCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	// 죽었거나, 무적(회피/피격 직후)이면 무시
	if (IsDead() || IsInvincible() || DamageAmount <= 0.0f)
	{
		return 0.0f;
	}

	// 1) 방어력 적용 (Stat 컴포넌트)
	const float ReducedDamage = StatComponent->CalculateDamageTaken(DamageAmount);

	// 2) 줄어든 데미지로 부모 처리 -> OnTakeAnyDamage 방송
	//    -> 팀원 HealthComponent(HandleAnyDamage)가 체력을 깎고, 0 이 되면 OnDeath -> HandleDeath
	const float FinalDamage = Super::TakeDamage(ReducedDamage, DamageEvent, EventInstigator, DamageCauser);
	if (FinalDamage <= 0.0f)
	{
		return 0.0f;
	}

	if (DamagedCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->ClientStartCameraShake(DamagedCameraShake);
		}
	}

	BP_OnDamaged(FinalDamage, DamageCauser);

	if (!HealthComponent->IsDead())
	{
		PlayHitReact(DamageCauser);
	}

	return FinalDamage;
}

void APlayerCharacter::FellOutOfWorld(const UDamageType& DmgType)
{
	// 기본 동작(Destroy)을 쓰면 캐릭터가 사라져서 게임이 멈춘다 -> 사망 처리 후 PlayerStart 에서 부활
	if (IsDead())
	{
		return;
	}

	UE_LOG(LogTemp, Warning, TEXT("[Player] Fell out of world -> death / respawn"));

	// 더 떨어지지 않도록 그 자리에 고정 (부활 시 Walking 으로 복구)
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// 방어력 / 무적을 거치지 않고 체력 전부를 깎는다 -> HealthComponent OnDeath -> HandleDeath
	const float LethalDamage = HealthComponent->GetCurrentHP() + 1.0f;
	Super::TakeDamage(LethalDamage, FDamageEvent(DmgType.GetClass()), nullptr, nullptr);
}

void APlayerCharacter::PlayHitReact(AActor* DamageCauser)
{
	// 슈퍼아머 스킬 / 회피 중에는 경직 없음 (데미지는 이미 받음)
	if (bCurrentActionSuperArmor || CharacterState == ECharacterState::Dodging)
	{
		return;
	}

	// 하던 일 끊기 (포션은 아직 안 마셨으면 소모되지 않음)
	CombatComponent->CancelAttack();
	bPotionPending = false;
	PendingInteractTarget = nullptr;

	// 맞은 방향 계산 -> 앞/뒤 모션 선택, 반대 방향으로 밀려남
	FVector ToCauser = FVector::ZeroVector;
	bool bFromBack = false;
	if (IsValid(DamageCauser))
	{
		ToCauser = (DamageCauser->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		bFromBack = FVector::DotProduct(GetActorForwardVector(), ToCauser) < 0.0f;
	}

	if (HitKnockbackStrength > 0.0f && !ToCauser.IsNearlyZero())
	{
		LaunchCharacter(-ToCauser * HitKnockbackStrength, true, false);
	}

	UAnimMontage* HitMontage = (bFromBack && HitReactBackMontage) ? HitReactBackMontage.Get() : HitReactFrontMontage.Get();
	if (!HitMontage || !PlayActionMontage(HitMontage, ECharacterState::HitReact))
	{
		// 피격 몽타주가 없으면: 하던 몽타주만 멈추고 바로 Idle
		++ActionSerial;
		StopAnimMontage();
		ReturnToIdle();
	}

	// 피격 직후 잠깐 무적 (몬스터 여러 마리에게 연속으로 맞아 순삭되는 것 방지)
	FTimerManager& TM = GetWorldTimerManager();
	if (HitInvincibleTime > 0.0f && !TM.IsTimerActive(HitInvincibleTimerHandle))
	{
		AddInvincibleLock();
		TM.SetTimer(HitInvincibleTimerHandle, this, &APlayerCharacter::RemoveInvincibleLock, HitInvincibleTime, false);
	}
}

void APlayerCharacter::HandleDeath(AController* Killer)
{
	// 진행 중인 행동 몽타주 콜백 무효화 + 모든 행동 취소
	++ActionSerial;
	CombatComponent->CancelAttack();
	bPotionPending = false;
	PendingInteractTarget = nullptr;
	bCelebratePending = false;
	bWantsSprint = false;

	SetCharacterState(ECharacterState::Dead);

	StopDodgeDash();
	GetCharacterMovement()->StopMovementImmediately();

	// 몬스터가 쓰러진 캐릭터에 걸리지 않도록 Pawn 과의 충돌만 끈다 (바닥은 그대로 밟음)
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	InteractionComponent->SetSearchEnabled(false);

	if (DeathMontage)
	{
		PlayAnimMontage(DeathMontage);
	}
	else
	{
		StopAnimMontage();
	}

	UE_LOG(LogTemp, Warning, TEXT("[Player] Died. Killer: %s"), Killer ? *Killer->GetName() : TEXT("None"));

	BP_OnDied();
	OnPlayerDied.Broadcast();

	// 부활 타이머 대신 게임오버 애니메이션 완료를 기다린다.
	ShowGameOverScreen();
}

void APlayerCharacter::RequestRespawn()
{
	AController* MyController = GetController();
	UWorld* World = GetWorld();
	if (!MyController || !World)
	{
		return;
	}

	// 팀원 GameMode 의 리스폰 승인 절차를 따른다
	AA7GameMode* StageGameMode = World->GetAuthGameMode<AA7GameMode>();
	if (StageGameMode && !StageGameMode->RequestPlayerRespawn(MyController))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Player] Respawn rejected by GameMode"));
		return;   // 거절 -> 쓰러진 상태 유지 (BP_OnDied 에서 띄운 UI 로 처리)
	}

	// 부활 위치: PlayerStart (없으면 제자리)
	FTransform RespawnTransform = GetActorTransform();
	if (AGameModeBase* GM = World->GetAuthGameMode())
	{
		if (AActor* Start = GM->FindPlayerStart(MyController))
		{
			RespawnTransform = Start->GetActorTransform();
		}
	}

	Revive(RespawnTransform);

	if (StageGameMode)
	{
		StageGameMode->FinishPlayerRespawn(MyController);
	}
}

void APlayerCharacter::Revive(const FTransform& RespawnTransform)
{
	// 같은 캐릭터를 되살린다 (새로 스폰하지 않으므로 도감/포션/보너스 정보가 유지됨)
	FTimerManager& TM = GetWorldTimerManager();
	TM.ClearTimer(RespawnTimerHandle);
	TM.ClearTimer(DodgeInvincibleTimerHandle);
	TM.ClearTimer(DodgeEndTimerHandle);
	TM.ClearTimer(HitInvincibleTimerHandle);
	InvincibleLockCount = 0;

	++ActionSerial;
	StopAnimMontage();
	StopDodgeDash();

	SetActorLocationAndRotation(RespawnTransform.GetLocation(), RespawnTransform.Rotator(),
		false, nullptr, ETeleportType::TeleportPhysics);
	if (Controller)
	{
		Controller->SetControlRotation(RespawnTransform.Rotator());
	}

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);

	HealthComponent->Revive(1.0f);
	if (bRefillPotionsOnRespawn)
	{
		PotionComponent->RefillPotions();
	}
	InteractionComponent->SetSearchEnabled(true);

	ReturnToIdle();
	OnPlayerRevived.Broadcast();
}

/* ================================================================== */
/*  포션 / 상호작용 / 애니메이션 이벤트                                    */
/* ================================================================== */

void APlayerCharacter::OnUsePotion()
{
	if (!CanStartAction())
	{
		return;
	}

	FText Reason;
	if (!PotionComponent->CanUsePotion(Reason))
	{
		PotionComponent->NotifyUseFailed(Reason);   // "포션이 없습니다" 등 UI 표시
		return;
	}

	// 마시는 모션 -> PotionApply 노티파이(또는 몽타주 끝) 시점에 실제 소모 + 회복 시작
	if (DrinkPotionMontage && PlayActionMontage(DrinkPotionMontage, ECharacterState::DrinkingPotion))
	{
		bPotionPending = true;
	}
	else
	{
		PotionComponent->UsePotion();   // 모션이 없으면 바로 사용
	}
}

void APlayerCharacter::ApplyPendingPotion()
{
	if (!bPotionPending)
	{
		return;
	}
	bPotionPending = false;
	PotionComponent->UsePotion();
}

void APlayerCharacter::OnInteract()
{
	if (!CanStartAction())
	{
		return;
	}

	AActor* Target = InteractionComponent->GetFocusedActor();

	// 내 탐색에 안 잡혔어도, HUD 안내(팀원 GuideInteractionComponent)가 잡고 있는 도감 대상이면 사용
	if (!Target)
	{
		if (UGuideInteractionComponent* GuideInteraction = FindComponentByClass<UGuideInteractionComponent>())
		{
			if (GuideInteraction->CanInteract())
			{
				Target = GuideInteraction->GetInteractionTarget();
			}
		}
	}

	if (!Target)
	{
		return;
	}

	// 대상 쪽으로 몸을 돌린다
	const FVector ToTarget = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (!ToTarget.IsNearlyZero())
	{
		SetActorRotation(ToTarget.Rotation());
	}

	if (InteractMontage && PlayActionMontage(InteractMontage, ECharacterState::Interacting))
	{
		PendingInteractTarget = Target;   // InteractApply 노티파이(또는 몽타주 끝)에서 실행
	}
	else
	{
		InteractNow(Target);
	}
}

void APlayerCharacter::InteractNow(AActor* Target)
{
	InteractionComponent->InteractWith(Target);

	// 도감 등록이 끝난 대상은 HUD 의 "조사하기" 안내를 내린다
	// (팀원 GuideInteractionComponent 는 자기 TryInteract 로 조사할 때만 스스로 갱신하므로)
	if (UGuideInteractionComponent* GuideInteraction = FindComponentByClass<UGuideInteractionComponent>())
	{
		GuideInteraction->RefreshInteractionTarget();
	}
}

void APlayerCharacter::ApplyPendingInteraction()
{
	AActor* Target = PendingInteractTarget.Get();
	PendingInteractTarget = nullptr;

	if (Target)
	{
		InteractNow(Target);
	}
}

void APlayerCharacter::HandleAnimEvent(EAnimEvent Event)
{
	switch (Event)
	{
	case EAnimEvent::PotionApply:   ApplyPendingPotion();      break;
	case EAnimEvent::InteractApply: ApplyPendingInteraction(); break;
	default: break;
	}
}

void APlayerCharacter::NotifyHitEnemy(AActor* Target, const FVector& HitLocation, float Damage)
{
	BP_OnHitEnemy(Target, HitLocation, Damage);
}

void APlayerCharacter::PlayCelebrate()
{
	if (!CelebrateMontage || IsDead())
	{
		return;
	}

	// 전투 중이면 끝나고 재생
	if (!CanStartAction())
	{
		bCelebratePending = true;
		return;
	}

	PlayActionMontage(CelebrateMontage, ECharacterState::Celebrating);
}

/* ================================================================== */
/*  도감 / 강화 연동                                                     */
/* ================================================================== */

void APlayerCharacter::BindFieldGuide()
{
	// 도감 컴포넌트는 팀원 시스템이라 BP_PlayerCharacter 에 붙어 있는 것을 찾아서 쓴다
	FieldGuideComponent = FindComponentByClass<UA7FieldGuideComponent>();
	if (!FieldGuideComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Player] A7FieldGuideComponent not found. Add it to BP_PlayerCharacter."));
		return;
	}

	FieldGuideComponent->OnGuideEntryRegistered.AddDynamic(this, &APlayerCharacter::HandleGuideEntryRegistered);

	// 저장 데이터로 복원된 진행률만큼 보너스를 조용히 적용
	RefreshGuideProgress(false);
}

void APlayerCharacter::HandleGuideEntryRegistered(FName EntryID)
{
	// 주의: 팀원 코드 RegisterEntry() 는 이 이벤트를 먼저 보내고 그 다음에 GameMode 진행률을 갱신한다.
	//      그래서 한 틱 뒤에 처리해야 GameMode / GameInstance 의 "스킬 강화 가능" 값이 최신이다.
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		RefreshGuideProgress(true);

		// (이전 방식) 스테이지 강화. bUseStageSkillUpgrades 가 꺼져 있으면 아무것도 안 함
		if (CombatComponent->bAutoAcquireSkillUpgrades)
		{
			CombatComponent->TryAcquireSkillUpgrades();
		}
	}));
}

void APlayerCharacter::RefreshGuideProgress(bool bNotify)
{
	if (FieldGuideComponent)
	{
		// 전체 도감 수집률(0~100) 기준으로 단계 확인: 20/60/100% 스탯, 40/80% 스킬 강화
		StatComponent->UpdateGuideProgress(FieldGuideComponent->GetCollectionProgress(), bNotify);
		ApplyGuideSkillUpgrades(bNotify);
	}
}

void APlayerCharacter::ApplyGuideSkillUpgrades(bool bNotify)
{
	// 강화를 끄는 것은 SyncGuideProgress 에서만 (이전 방식 스테이지 강화를 덮어쓰지 않도록)
	if (StatComponent->IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade::Skill1))
	{
		CombatComponent->SetSkillUpgraded(EAttackType::Skill1, true, bNotify);
	}
	if (StatComponent->IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade::Skill2))
	{
		CombatComponent->SetSkillUpgraded(EAttackType::Skill2, true, bNotify);
	}
}

void APlayerCharacter::SyncGuideProgress()
{
	if (!FieldGuideComponent)
	{
		FieldGuideComponent = FindComponentByClass<UA7FieldGuideComponent>();
	}
	if (!FieldGuideComponent)
	{
		return;
	}

	// 저장 당시 진행률로 처음부터 다시 계산 (진행률이 낮아졌으면 그 위 단계는 빠짐)
	StatComponent->RebuildGuideProgress(FieldGuideComponent->GetCollectionProgress());

	if (!CombatComponent->bUseStageSkillUpgrades)
	{
		CombatComponent->SetSkillUpgraded(EAttackType::Skill1,
			StatComponent->IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade::Skill1), false);
		CombatComponent->SetSkillUpgraded(EAttackType::Skill2,
			StatComponent->IsGuideSkillUpgradeUnlocked(EGuideSkillUpgrade::Skill2), false);
	}
	else
	{
		// 스테이지 강화 기록(GameInstance)으로 처음부터 다시 맞춘다
		CombatComponent->SetSkillUpgraded(EAttackType::Skill1, false, false);
		CombatComponent->SetSkillUpgraded(EAttackType::Skill2, false, false);
		CombatComponent->ApplySkillUpgradesFromGameInstance(false);
		ApplyGuideSkillUpgrades(false);
	}
}

void APlayerCharacter::HandleEnemyKilled(AActor* Target)
{
	if (!FieldGuideComponent || !IsValid(Target))
	{
		return;
	}

	// 약속: 몬스터 BP 의 Actor Tags 에 도감 EntryID 를 넣어두면 처치 기록이 자동으로 남는다.
	//      (MonsterBase 코드를 건드리지 않고 연결하기 위한 방법)
	for (const FName& Tag : Target->Tags)
	{
		if (FieldGuideComponent->HasGuideEntry(Tag))
		{
			FieldGuideComponent->RecordMonsterKill(Tag);
			break;
		}
	}
}

void APlayerCharacter::HandleGuideBonusUnlocked(int32 BonusIndex, const FGuideStatBonus& Bonus)
{
	// 스킬 강화 단계는 OnSkillUpgraded -> HandleSkillUpgraded 에서 기뻐하므로 중복 재생하지 않는다
	if (Bonus.SkillUpgrade == EGuideSkillUpgrade::None)
	{
		PlayCelebrate();
	}
}

void APlayerCharacter::HandleSkillUpgraded(EAttackType SkillType)
{
	// 80% 일괄 강화 때 스킬 1, 2 이벤트가 연달아 와도 기뻐하기는 한 번만
	if (CharacterState == ECharacterState::Celebrating || bCelebratePending)
	{
		return;
	}
	PlayCelebrate();
}

void APlayerCharacter::ShowGameOverScreen()
{
	// 이전 부활 예약이 있으면 취소한다.
	GetWorldTimerManager().ClearTimer(RespawnTimerHandle);

	if (IsValid(GameOverWidget.Get()))
	{
		return;
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!IsValid(PC) || !PC->IsLocalController())
	{
		return;
	}

	if (!GameOverWidgetClass)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[GameOver] Set GameOverWidgetClass In Player Blueprint"));
		return;
	}

	GameOverWidget = CreateWidget<UGameOverWidget>(PC, GameOverWidgetClass);
	if (!IsValid(GameOverWidget.Get()))
	{
		UE_LOG(LogTemp, Error, TEXT("[GameOver] Failed To Create Widget"));
		return;
	}

	GameOverWidget->OnSequenceFinished.AddUniqueDynamic(
		this, &APlayerCharacter::HandleGameOverSequenceFinished);
	GameOverWidget->AddToViewport(500);

	// 게임 입력을 차단하고 마우스 커서를 숨긴다.
	PC->SetInputMode(FInputModeUIOnly());
	PC->bShowMouseCursor = false;

	// 월드가 멈춰도 UMG 애니메이션은 재생된다.
	UGameplayStatics::SetGamePaused(this, true);
	GameOverWidget->PlayGameOver();
}

void APlayerCharacter::HandleGameOverSequenceFinished()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	AA7GameMode* GM = Cast<AA7GameMode>(
		UGameplayStatics::GetGameMode(this));
	UGameInstance* GI = GetGameInstance();
	ULoadingTransitionSubsystem* Loading = GI
		? GI->GetSubsystem<ULoadingTransitionSubsystem>()
		: nullptr;

	if (!IsValid(PC) || !IsValid(GM) ||
		!IsValid(Loading) || !RespawnLoadingWidgetClass)
	{
		UE_LOG(LogTemp, Error,
			TEXT("[GameOver] Respawn Loading Setting Missing"));
		return;
	}

	// 기존 시스템에서 사망 복귀를 한 번만 승인받는다.
	if (!GM->RequestPlayerRespawn(PC))
	{
		UE_LOG(LogTemp, Error,
			TEXT("[GameOver] Respawn Request Rejected"));
		return;
	}

	// 즉시 이동하지 않고 로딩 화면이 완전히 덮인 뒤 이동한다.
	// 도감·포션 정리는 로딩 시스템이 기존 복귀 함수를 호출하여 처리한다.
	if (!Loading->BeginRespawnTravel(RespawnLoadingWidgetClass))
	{
		GM->CancelPlayerRespawn(PC);
		UE_LOG(LogTemp, Error,
			TEXT("[GameOver] Could Not Start Respawn Loading"));
		return;
	}

	if (IsValid(GameOverWidget.Get()))
	{
		GameOverWidget->OnSequenceFinished.RemoveDynamic(
			this, &APlayerCharacter::HandleGameOverSequenceFinished);

		// 로딩 위젯이 표시된 다음 게임오버 위젯을 제거한다.
		GameOverWidget->RemoveFromParent();
		GameOverWidget = nullptr;
	}

	// 성소 준비와 로딩 ED가 끝나면 로딩 시스템이 입력을 복원한다.
}