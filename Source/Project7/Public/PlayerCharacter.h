#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CombatTypes.h"
#include "PlayerCharacter.generated.h"

class UGameOverWidget;
class ULoadingFadeWidget;
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class UCameraShakeBase;
class UStatComponent;
class UPlayerHealthComponent;
class UCombatComponent;
class UPotionComponent;
class UInteractionComponent;
class UA7FieldGuideComponent;
struct FInputActionValue;
struct FDamageEvent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCharacterStateChanged, ECharacterState, OldState, ECharacterState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerDeathEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPlayerRevived);

UCLASS()
class PROJECT7_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// 언리얼 기본 데미지 진입점. 몬스터가 UGameplayStatics::ApplyDamage 로 때리면 여기로 들어온다.
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	// 맵 밖으로 떨어졌을 때 (기본 동작은 캐릭터 삭제 -> 대신 사망 + 리스폰)
	virtual void FellOutOfWorld(const UDamageType& DmgType) override;

	/* ================= 이벤트 ================= */

	UPROPERTY(BlueprintAssignable, Category = "Character|Events")
	FOnCharacterStateChanged OnCharacterStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Character|Events")
	FOnPlayerDeathEvent OnPlayerDied;

	UPROPERTY(BlueprintAssignable, Category = "Character|Events")
	FOnPlayerRevived OnPlayerRevived;

	/* ================= 상태 ================= */

	UFUNCTION(BlueprintPure, Category = "Character|State")
	ECharacterState GetCharacterState() const { return CharacterState; }

	// 새 행동을 시작할 수 있는지 (Idle + 땅 위)
	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool CanStartAction() const;

	// 이동 입력을 받을 수 있는지
	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool CanMove() const;

	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool IsDead() const { return CharacterState == ECharacterState::Dead; }

	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool IsInvincible() const { return InvincibleLockCount > 0; }

	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool IsSprinting() const { return bIsSprinting; }

	// 평타 또는 스킬 사용 중
	UFUNCTION(BlueprintPure, Category = "Character|State")
	bool IsAttackingState() const
	{
		return CharacterState == ECharacterState::Attacking || CharacterState == ECharacterState::UsingSkill;
	}

	/* ================= 컴포넌트 접근 ================= */

	UFUNCTION(BlueprintPure, Category = "Character|Components")
	UStatComponent* GetStatComponent() const { return StatComponent; }

	UFUNCTION(BlueprintPure, Category = "Character|Components")
	UPlayerHealthComponent* GetHealthComponent() const { return HealthComponent; }

	UFUNCTION(BlueprintPure, Category = "Character|Components")
	UCombatComponent* GetCombatComponent() const { return CombatComponent; }

	UFUNCTION(BlueprintPure, Category = "Character|Components")
	UPotionComponent* GetPotionComponent() const { return PotionComponent; }

	UFUNCTION(BlueprintPure, Category = "Character|Components")
	UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	/* ================= 다른 클래스(전투 컴포넌트, 노티파이)에서 호출 ================= */

	// 행동 몽타주 재생 + 상태 변경. 몽타주가 끝나면 자동으로 Idle 로 돌아간다.
	bool PlayActionMontage(UAnimMontage* Montage, ECharacterState NewState, float PlayRate = 1.0f, bool bSuperArmor = false);

	// 이동 입력 방향으로 회전 (공격 직전). AttackTurnSpeed 가 0 보다 크면 부드럽게 돈다.
	void FaceMovementInputDirection();

	// 공격 방향으로 몸을 돌린다. bInstant = false 면 AttackTurnSpeed 로 부드럽게 돈다.
	void FaceDirection(const FVector& Direction, bool bInstant = false);

	// 지금 돌아가려는 방향 (돌고 있지 않으면 캐릭터 정면). 판정/조준은 이 방향 기준.
	FVector GetDesiredFacingDirection() const;

	// 이동 방향과 캐릭터 정면의 각도 (-180 ~ 180). ABP 에서 옆걸음/뒷걸음 블렌드스페이스용.
	UFUNCTION(BlueprintPure, Category = "Character|Movement")
	float GetLocomotionDirection() const;

	// 공격 중 상체가 적을 보기 위해 비틀어야 하는 각도 (도, +면 오른쪽). 부드럽게 변하고, 공격이 아니면 0 으로 돌아온다.
	// ABP 에서 이 값을 척추 뼈 회전(Transform (Modify) Bone)에 나눠 넣으면 된다.
	UFUNCTION(BlueprintPure, Category = "Character|Combat")
	float GetUpperBodyAimYaw() const { return UpperBodyAimYaw; }

	// 무적 잠금 (Invincible 노티파이 / 회피 타이머)
	void AddInvincibleLock();
	void RemoveInvincibleLock();

	// 애니메이션 노티파이 이벤트 (포션 마시는 순간, 상호작용 순간)
	void HandleAnimEvent(EAnimEvent Event);

	// 적을 때렸을 때 (전투 컴포넌트가 호출) -> BP 이벤트로 이펙트/사운드
	void NotifyHitEnemy(AActor* Target, const FVector& HitLocation, float Damage);

	// 강화 성공 기뻐하기 모션 (바쁘면 Idle 로 돌아왔을 때 재생)
	UFUNCTION(BlueprintCallable, Category = "Character|Action")
	void PlayCelebrate();

	// 부활 (GameMode 리스폰 승인 후 호출)
	UFUNCTION(BlueprintCallable, Category = "Character|Respawn")
	void Revive(const FTransform& RespawnTransform);

	// 저장 파일을 불러온 뒤 호출: 현재 도감 진행률로 스탯 단계 / 스킬 강화를 처음부터 다시 맞춘다 (알림 없음)
	UFUNCTION(BlueprintCallable, Category = "Character|FieldGuide")
	void SyncGuideProgress();

	/* ================= 블루프린트에서 구현할 연출 이벤트 ================= */

	// 적 타격 순간 (타격 이펙트, 효과음, 데미지 숫자)
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|FX")
	void BP_OnHitEnemy(AActor* Target, FVector HitLocation, float Damage);

	// 내가 맞은 순간 (피격 이펙트, 화면 붉게)
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|FX")
	void BP_OnDamaged(float Damage, AActor* DamageCauser);

	// 쓰러졌을 때 (게임오버 UI 등)
	UFUNCTION(BlueprintImplementableEvent, Category = "Character|FX")
	void BP_OnDied();

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;

	/* ================= 입력 처리 ================= */

	void Move(const FInputActionValue& Value);
	void OnMoveReleased();
	void Look(const FInputActionValue& Value);
	void OnJumpStarted();
	void OnJumpCompleted();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnAttack();
	void OnSkill1();
	void OnSkill2();
	void OnDodge();
	void OnInteract();
	void OnUsePotion();

	/* ================= 내부 동작 ================= */

	void SetCharacterState(ECharacterState NewState);
	void ReturnToIdle();
	void UpdateMovementSpeed(float DeltaTime);

	// 벽에 붙어 카메라가 캐릭터 안으로 들어가면 카메라를 머리 위로 올린다
	void UpdateCameraCollision(float DeltaTime);

	// 도감 진행률 단계의 스킬 강화를 전투 컴포넌트에 반영
	void ApplyGuideSkillUpgrades(bool bNotify);

	// 회피 이동 (경사면에서도 땅에 붙어서 이동)
	void StartDodgeDash(const FVector& Direction, float Speed, float Duration);
	void StopDodgeDash();

	// 입력 매핑 등록 + 카메라 상하 각도 제한 (로컬 플레이어 컨트롤러 설정)
	void SetupLocalPlayerSettings();

	void PlayHitReact(AActor* DamageCauser);

	UFUNCTION()
	void HandleDeath(AController* Killer);   // UHealthComponent::OnDeath 시그니처에 맞춤
	void RequestRespawn();

	void ApplyPendingPotion();
	void ApplyPendingInteraction();
	void InteractNow(AActor* Target);

	// 도감 연동
	void BindFieldGuide();
	UFUNCTION()
	void HandleGuideEntryRegistered(FName EntryID);
	void RefreshGuideProgress(bool bNotify);
	UFUNCTION()
	void HandleEnemyKilled(AActor* Target);

	// 강화 알림 -> 기뻐하기
	UFUNCTION()
	void HandleGuideBonusUnlocked(int32 BonusIndex, const FGuideStatBonus& Bonus);
	UFUNCTION()
	void HandleSkillUpgraded(EAttackType SkillType);

	// 몽타주 종료 콜백. Serial 로 "지금 행동의 몽타주" 인지 구분한다.
	void OnActionMontageEnded(UAnimMontage* Montage, bool bInterrupted, int32 Serial);

	/* ================= 컴포넌트 ================= */

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStatComponent> StatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPlayerHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPotionComponent> PotionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	// BP 에 붙어있는 도감 컴포넌트를 BeginPlay 에서 찾아서 저장
	UPROPERTY(Transient)
	TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

	/* ================= 입력 에셋 ================= */

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	// 매핑 컨텍스트 우선순위 (숫자가 클수록 먼저 처리)
	// PlayerController 등 다른 곳에서 같은 키(WASD, 마우스)를 쓰는 IMC 를 추가해도
	// 플레이어 캐릭터 입력이 먼저 처리되도록 0 보다 크게 둔다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	int32 MappingContextPriority = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> Skill1Action;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> Skill2Action;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> UsePotionAction;

	/* ================= 이동 ================= */

	// 기본 달리기(조깅) 속도. 여자아이~청소년 체형이라 성인 템플릿(500)보다 살짝 느리게.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float JogSpeed = 420.0f;

	// 질주 속도 (Shift 를 누르고 있는 동안)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float SprintSpeed = 620.0f;

	// 포션 마시는 중 이동 허용 (상체만 움직이는 몽타주일 때 true)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	bool bCanMoveWhileDrinking = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (ClampMin = "0.0"))
	float DrinkingMoveSpeed = 150.0f;

	// 평타 중 이동 허용 (애니메이션 BP 에서 공격 몽타주를 상체 슬롯으로 재생해야 다리가 자연스럽다)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack")
	bool bCanMoveWhileAttacking = true;

	// 스킬 중 이동 허용
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack")
	bool bCanMoveWhileUsingSkill = true;

	// 공격 중 이동 속도 = JogSpeed x 이 값
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AttackMoveSpeedScale = 0.6f;

	// true: 공격 중에는 이동해도 몸이 공격(조준) 방향을 유지한다 (옆걸음/뒷걸음)
	// false: 공격 중에도 이동 방향으로 몸이 돈다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack")
	bool bKeepFacingWhileAttacking = true;

	// 공격 시작 시 공격 방향으로 도는 속도 (도/초). 0 = 즉시 회전. 1440 이면 180도 도는 데 0.125초.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack", meta = (ClampMin = "0.0"))
	float AttackTurnSpeed = 1440.0f;

	// true: 공격 중 노린 적(화면 안의 적)이 있으면 공격이 끝날 때까지 그 적을 향해 몸을 계속 돌린다.
	//       (이동하면서 공격해도 몸이 적을 바라봄. 적이 움직이면 따라 돈다)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack")
	bool bTrackTargetWhileAttacking = true;

	// 상체만 적을 향해 비트는 최대 각도 (넘으면 이 각도까지만). 0 = 상체 조준 끄기
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack", meta = (ClampMin = "0.0", ClampMax = "120.0"))
	float MaxUpperBodyAimYaw = 75.0f;

	// 상체가 목표 각도를 따라가는 빠르기 (클수록 빠름)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Attack", meta = (ClampMin = "0.0"))
	float UpperBodyAimInterpSpeed = 12.0f;

	/* ================= 카메라 ================= */

	// 카메라 상하 각도 제한 (아래로 / 위로)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraPitchMin = -65.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float CameraPitchMax = 35.0f;

	// 맞았을 때 카메라 흔들림
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	TSubclassOf<UCameraShakeBase> DamagedCameraShake;

	// 벽에 붙어서 카메라가 캐릭터 쪽으로 당겨질 때, 최대 이만큼 카메라를 위로 올린다 (cm, 0 = 끄기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraWallRaise = 70.0f;

	// 카메라가 캐릭터 머리에 이 거리(cm)보다 가까우면 캐릭터 모습을 잠깐 숨긴다 (속이 보이는 현상 방지, 0 = 끄기)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.0"))
	float CameraHideCharacterDistance = 25.0f;

	/* ================= 회피 ================= */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge")
	TObjectPtr<UAnimMontage> DodgeMontage;

	// 뒤로 물러나는 회피(백스텝) 몽타주. 비워두면 백스텝 없이 항상 위 DodgeMontage 로 입력 방향 회피
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge")
	TObjectPtr<UAnimMontage> DodgeBackMontage;

	// true: 입력과 상관없이 항상 백스텝 (몸은 그대로, 뒤로 물러남)
	// false: 방향키 없이 누르거나, 몸 정면 기준 뒤쪽(DodgeBackAngle 이상)을 누르면 백스텝 / 나머지는 입력 방향 회피
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge")
	bool bAlwaysBackstep = true;

	// 이 각도 이상 뒤쪽 입력이면 백스텝 (몸 정면 = 0도, 바로 뒤 = 180도)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float DodgeBackAngle = 120.0f;

	// 백스텝 이동 속도 / 시간 (0 이면 일반 회피 값 사용). 이동 거리 = 속도 x 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.0"))
	float DodgeBackDashSpeed = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.0"))
	float DodgeBackDashDuration = 0.0f;

	// 회피 시작부터 무적 시간 (몽타주에 Invincible 노티파이를 쓰면 0 으로)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.0"))
	float DodgeInvincibleTime = 0.4f;

	// 회피 이동 속도 (cm/s). 회피 애니메이션에 루트모션이 있으면 0 으로 (애니메이션이 직접 이동)
	// 땅을 따라 이동하므로 경사면에서도 공중에 뜨지 않는다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.0"))
	float DodgeDashSpeed = 900.0f;

	// 회피 이동 시간 (초). 이동 거리 = 속도 x 시간. 몽타주가 없으면 이 시간이 회피 동작 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Dodge", meta = (ClampMin = "0.05"))
	float DodgeDashDuration = 0.35f;

	/* ================= 피격 / 사망 ================= */

	// 정면에서 맞았을 때
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Hit")
	TObjectPtr<UAnimMontage> HitReactFrontMontage;

	// 뒤에서 맞았을 때 (비워두면 Front 사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Hit")
	TObjectPtr<UAnimMontage> HitReactBackMontage;

	// 맞고 밀려나는 힘
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Hit", meta = (ClampMin = "0.0"))
	float HitKnockbackStrength = 200.0f;

	// 피격 후 잠깐 무적 (연속으로 맞아서 바로 죽는 것 방지)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Hit", meta = (ClampMin = "0.0"))
	float HitInvincibleTime = 0.4f;

	// 쓰러짐 (몽타주 에셋에서 Enable Auto Blend Out 끄기 -> 마지막 포즈 유지)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Death")
	TObjectPtr<UAnimMontage> DeathMontage;

	// 쓰러진 뒤 리스폰 요청까지 시간
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Death", meta = (ClampMin = "0.0"))
	float RespawnDelay = 3.0f;

	// 부활 시 포션도 채울지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Death")
	bool bRefillPotionsOnRespawn = true;

	/* ================= 포션 / 상호작용 / 기뻐하기 ================= */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Potion")
	TObjectPtr<UAnimMontage> DrinkPotionMontage;

	// 조사하기, 상자 열기 모션
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Interact")
	TObjectPtr<UAnimMontage> InteractMontage;

	// 강화(스킬/스탯) 성공 시 기뻐하는 모션
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Action|Celebrate")
	TObjectPtr<UAnimMontage> CelebrateMontage;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Character|State")
	ECharacterState CharacterState = ECharacterState::Idle;

	// 몽타주 구분 번호 (새 행동을 시작할 때마다 +1)
	int32 ActionSerial = 0;

	// 무적 잠금 카운트 (여러 곳에서 동시에 무적을 걸 수 있어서 bool 대신 카운트)
	int32 InvincibleLockCount = 0;

	// 현재 행동이 슈퍼아머인지
	bool bCurrentActionSuperArmor = false;

	// 마지막 이동 입력의 월드 방향 (공격 중엔 이동이 막혀도 방향은 기억해서, 다음 콤보를 그쪽으로 휘두른다)
	FVector CachedMoveInput = FVector::ZeroVector;

	// BP 에 설정된 "이동 방향으로 회전" 원래 값 (공격이 끝나면 되돌린다)
	bool bDefaultOrientToMovement = true;

	// 공격 방향으로 부드럽게 도는 중
	bool bTurningToFacing = false;
	float FacingTargetYaw = 0.0f;
	void UpdateAttackTurn(float DeltaTime);

	// 상체 조준 각도
	float UpperBodyAimYaw = 0.0f;
	void UpdateUpperBodyAim(float DeltaTime);

	// 질주
	bool bWantsSprint = false;
	bool bIsSprinting = false;

	// 몽타주 노티파이를 기다리는 중인 행동
	bool bPotionPending = false;
	TWeakObjectPtr<AActor> PendingInteractTarget;

	// 바빠서 미뤄둔 기뻐하기
	bool bCelebratePending = false;

	FTimerHandle DodgeInvincibleTimerHandle;
	FTimerHandle DodgeEndTimerHandle;

	// 회피 이동 (RootMotionSource) 번호, 0 = 없음
	uint16 DodgeRootMotionID = 0;

	// 카메라 벽 보정 (현재 올라간 높이 / 스프링암 기본 TargetOffset)
	float CurrentCameraRaise = 0.0f;
	FVector BaseCameraTargetOffset = FVector::ZeroVector;
	bool bMeshHiddenByCamera = false;
	FTimerHandle HitInvincibleTimerHandle;
	FTimerHandle RespawnTimerHandle;
protected:
	// BP_PlayerCharacter에서 WBP_GameOver를 지정한다.
	UPROPERTY(EditDefaultsOnly, Category = "Character|Game Over")
	TSubclassOf<UGameOverWidget> GameOverWidgetClass;
	// 게임오버 종료 후 사용할 WBP_LoadingFade를 지정한다.
	UPROPERTY(EditDefaultsOnly, Category = "Character|Game Over")
	TSubclassOf<ULoadingFadeWidget> RespawnLoadingWidgetClass;

private:
	// 현재 표시 중인 게임오버 화면을 유지한다.
	UPROPERTY(Transient)
	TObjectPtr<UGameOverWidget> GameOverWidget;

	// 사망 직후 화면을 표시하고 게임을 일시정지한다.
	void ShowGameOverScreen();

	// 세 애니메이션이 끝난 뒤 기존 시스템으로 성소에 복귀한다.
	UFUNCTION()
	void HandleGameOverSequenceFinished();
};
