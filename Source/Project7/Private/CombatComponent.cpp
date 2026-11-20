#include "CombatComponent.h"
#include "PlayerCharacter.h"
#include "StatComponent.h"
#include "A7GameInstance.h"
#include "HealthComponent.h"
#include "PlayerProjectile.h"
#include "AnimNotifies.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/DecalComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

namespace
{
	bool HasAttackHitNotify(const TArray<FAnimNotifyEvent>& Notifies)
	{
		for (const FAnimNotifyEvent& Notify : Notifies)
		{
			if (Notify.NotifyStateClass && Notify.NotifyStateClass->IsA<UAnimNotifyState_AttackHit>())
			{
				return true;
			}
		}
		return false;
	}

	// 몽타주(또는 몽타주 안의 애니메이션)에 Attack Hit 노티파이가 있는지
	bool MontageHasAttackHitNotify(const UAnimMontage* Montage)
	{
		if (!Montage)
		{
			return false;
		}
		if (HasAttackHitNotify(Montage->Notifies))
		{
			return true;
		}
		for (const FSlotAnimationTrack& Slot : Montage->SlotAnimTracks)
		{
			for (const FAnimSegment& Segment : Slot.AnimTrack.AnimSegments)
			{
				const UAnimSequenceBase* Anim = Segment.GetAnimReference();
				if (Anim && HasAttackHitNotify(Anim->Notifies))
				{
					return true;
				}
			}
		}
		return false;
	}
}

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 스킬 1: 평타를 그대로 쓰고 타수 추가 (기본 3타, 강화 시 5타)
	Skill1.bUseBasicAttackData = true;
	Skill1.Cooldown = 5.0f;
	Skill1.ExtraHits = 2;
	Skill1.HitInterval = 0.12f;
	Skill1.UpgradeExtraHits = 2;
	Skill1.UpgradeDamageScale = 1.0f;
	Skill1.UpgradeCooldownReduction = 1.0f;

	// 스킬 2: 일정 시간 데미지 증가 (기본 8초 1.5배, 강화 시 12초 1.75배)
	Skill2.Cooldown = 15.0f;
	Skill2.BuffDamageMultiplier = 1.5f;
	Skill2.BuffDuration = 8.0f;
	Skill2.UpgradeBuffMultiplierBonus = 0.25f;
	Skill2.UpgradeBuffDurationBonus = 4.0f;
	Skill2.UpgradeDamageScale = 1.0f;
	Skill2.UpgradeCooldownReduction = 3.0f;

	// 원거리: 투사체가 지정 안 된 공격은 기본 구슬 투사체를 쏜다
	DefaultProjectileClass = APlayerProjectile::StaticClass();
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// 이전 스테이지에서 얻은 스킬 강화를 조용히 복원
	ApplySkillUpgradesFromGameInstance(false);
}

APlayerCharacter* UCombatComponent::GetOwnerCharacter() const
{
	return Cast<APlayerCharacter>(GetOwner());
}

UStatComponent* UCombatComponent::GetStat() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UStatComponent>() : nullptr;
}

/* ============================== 공격 시작 ============================== */

bool UCombatComponent::TryBasicAttack()
{
	APlayerCharacter* Char = GetOwnerCharacter();
	if (!Char || ComboAttacks.Num() == 0)
	{
		return false;
	}

	// 이미 평타 중이라면 -> 콤보 입력 구간에서만 다음 타를 "예약"
	if (Char->GetCharacterState() == ECharacterState::Attacking)
	{
		if (bComboWindowOpen && ComboAttacks.IsValidIndex(ComboIndex + 1))
		{
			bComboQueued = true;
			return true;
		}
		return false;
	}

	if (!Char->CanStartAction())
	{
		return false;
	}

	// 1타부터 시작
	ComboIndex = 0;
	return StartAttack(ComboAttacks[ComboIndex], ECharacterState::Attacking, 1.0f);
}

bool UCombatComponent::TrySkill(EAttackType SkillType)
{
	APlayerCharacter* Char = GetOwnerCharacter();
	const FSkillData* Skill = GetSkillData(SkillType);

	if (!Char || !Skill || !Char->CanStartAction())
	{
		return false;
	}

	if (!IsSkillReady(SkillType))
	{
		UE_LOG(LogTemp, Log, TEXT("[Combat] Skill on cooldown: %.1fs"), GetCooldownRemaining(SkillType));
		return false;
	}

	const bool bUpgraded = IsSkillUpgraded(SkillType);

	// 공격 데이터: 평타 데이터를 쓰는 스킬이면 1타 데이터 복사 (스킬 몽타주가 있으면 몽타주만 교체)
	FAttackData Data = Skill->Attack;
	if (Skill->bUseBasicAttackData && ComboAttacks.Num() > 0)
	{
		Data = ComboAttacks[0];
		if (Skill->Attack.Montage)
		{
			Data.Montage = Skill->Attack.Montage;
		}
	}
	if (bUpgraded && Skill->UpgradedMontage)
	{
		Data.Montage = Skill->UpgradedMontage;
	}

	const float DamageScale = bUpgraded ? Skill->UpgradeDamageScale : 1.0f;
	const int32 ExtraHits = Skill->ExtraHits + (bUpgraded ? Skill->UpgradeExtraHits : 0);
	const float BuffDuration = Skill->BuffDuration + (bUpgraded ? Skill->UpgradeBuffDurationBonus : 0.0f);
	const float BuffMultiplier = Skill->BuffDamageMultiplier + (bUpgraded ? Skill->UpgradeBuffMultiplierBonus : 0.0f);
	const bool bHasBuff = BuffDuration > 0.0f && BuffMultiplier > 1.0f;

	if (Data.Montage)
	{
		if (!StartAttack(Data, ECharacterState::UsingSkill, DamageScale, ExtraHits, Skill->HitInterval))
		{
			return false;
		}
	}
	else if (!bHasBuff)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] Skill montage is not set."));
		return false;
	}
	// 몽타주 없는 버프 스킬 -> 모션 없이 바로 버프

	if (bHasBuff)
	{
		StartDamageBuff(BuffMultiplier, BuffDuration);
	}

	ComboIndex = 0;

	// 쿨타임 시작: "언제 다시 쓸 수 있는지" 시각을 기록하고, 그 시각에 OnSkillReady 를 알리는 타이머
	const float Cooldown = GetSkillCooldown(SkillType);
	const float ReadyTime = GetWorld()->GetTimeSeconds() + Cooldown;

	FTimerHandle& Handle = (SkillType == EAttackType::Skill1) ? Skill1ReadyTimerHandle : Skill2ReadyTimerHandle;
	(SkillType == EAttackType::Skill1 ? Skill1ReadyTime : Skill2ReadyTime) = ReadyTime;

	if (Cooldown > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(Handle,
			FTimerDelegate::CreateUObject(this, &UCombatComponent::HandleSkillReady, SkillType),
			Cooldown, false);
	}

	OnSkillUsed.Broadcast(SkillType, Cooldown);
	return true;
}

bool UCombatComponent::StartAttack(const FAttackData& InData, ECharacterState State, float ExtraDamageScale,
	int32 ExtraHits, float HitInterval)
{
	APlayerCharacter* Char = GetOwnerCharacter();

	if (!Char || !InData.Montage)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] Attack montage is not set."));
		return false;
	}

	// 원거리 모드인데 공격 데이터에 투사체가 비어 있으면 기본 투사체 사용
	FAttackData Data = InData;
	if (bUseRangedAttack && !Data.ProjectileClass)
	{
		Data.ProjectileClass = DefaultProjectileClass ? DefaultProjectileClass : TSubclassOf<APlayerProjectile>(APlayerProjectile::StaticClass());
	}

	// 이전 공격의 남은 추가 타격은 정리
	StopExtraHits();

	CurrentAttack = Data;
	CurrentDamageScale = ExtraDamageScale;
	CurrentExtraHits = FMath::Max(ExtraHits, 0);
	CurrentHitInterval = FMath::Max(HitInterval, 0.03f);
	bExtraHitsStarted = false;
	bComboWindowOpen = false;
	bComboQueued = false;
	bHitWindowActive = false;

	if (Data.ProjectileClass)
	{
		// 원거리: 조준 방향(카메라) 근처의 몬스터를 찾아 그쪽으로 몸을 돌린다
		const FVector Intent = GetAimIntentDirection();
		AActor* Target = FindAutoAimTarget(Char->GetActorLocation(), Intent, Data.MaxRange);
		AimTarget = Target;

		AimDirection = Intent;
		if (Target)
		{
			const FVector ToTarget = (Target->GetActorLocation() - Char->GetActorLocation()).GetSafeNormal2D();
			if (!ToTarget.IsNearlyZero())
			{
				AimDirection = ToTarget;
			}
		}
		FaceTowards(AimDirection);
	}
	else
	{
		// 근접: 공격 직전에 입력 방향으로 몸을 돌린다 (원하는 방향으로 때리기)
		AimTarget = nullptr;
		Char->FaceMovementInputDirection();

		// 근처(판정 거리의 2배)에 보이는 적이 있으면 그쪽으로 돌려서 때린다
		const float MeleeAimRange = (Data.HitForwardOffset + Data.HitRadius) * 2.0f;
		if (AActor* Target = FindAutoAimTarget(Char->GetActorLocation(), Char->GetDesiredFacingDirection(), MeleeAimRange))
		{
			AimTarget = Target;
			FaceTowards(Target->GetActorLocation() - Char->GetActorLocation());
		}
	}

	if (!Char->PlayActionMontage(Data.Montage, State, Data.PlayRate, Data.bSuperArmor))
	{
		return false;
	}

	// 범위 표시 + BP 이벤트
	const float Range = Data.ProjectileClass ? Data.MaxRange : Data.HitForwardOffset + Data.HitRadius;
	ShowIndicators(AimTarget.Get(), Range);
	OnAttackAimed.Broadcast(AimTarget.Get(), Data.ProjectileClass ? AimDirection : Char->GetDesiredFacingDirection(), Range);

	// 몽타주에 Attack Hit 노티파이가 없으면 발사 타이밍을 알 수 없으니 바로 쏜다 (테스트용)
	if (Data.ProjectileClass && !MontageHasAttackHitNotify(Data.Montage))
	{
		FireProjectiles();
		StartExtraHits();
	}
	return true;
}

/* ============================== 범위 / 타겟 표시 ============================== */

UDecalComponent* UCombatComponent::EnsureDecal(TObjectPtr<UDecalComponent>& Decal, UMaterialInterface* Material,
	USceneComponent* Parent)
{
	if (!Material)
	{
		return nullptr;
	}
	if (!Decal)
	{
		Decal = NewObject<UDecalComponent>(GetOwner());
		Decal->RegisterComponent();
		if (Parent)
		{
			Decal->AttachToComponent(Parent, FAttachmentTransformRules::KeepRelativeTransform);
		}
		Decal->SetHiddenInGame(true);
	}
	Decal->SetDecalMaterial(Material);
	return Decal;
}

void UCombatComponent::ShowIndicators(AActor* Target, float Range)
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	UWorld* World = GetWorld();
	if (!Char || !World)
	{
		return;
	}
	const float HalfHeight = Char->GetCapsuleComponent() ? Char->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 80.0f;

	// 1) 사거리 원: 캐릭터 발밑 중심, 반지름 = 사거리 (캐릭터를 따라다님)
	if (UDecalComponent* Decal = EnsureDecal(RangeDecal, RangeIndicatorMaterial, Char->GetRootComponent()))
	{
		Decal->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfHeight));
		Decal->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));   // 아래로 투영
		Decal->DecalSize = FVector(150.0f, Range, Range);
		Decal->MarkRenderStateDirty();
		Decal->SetHiddenInGame(false);
	}

	// 2) 타겟 마커: 노리는 적 발밑 (월드 위치 고정, 짧게 표시)
	if (UDecalComponent* Decal = EnsureDecal(TargetDecal, TargetMarkerMaterial, nullptr))
	{
		if (IsValid(Target))
		{
			FVector Feet = Target->GetActorLocation();
			if (const ACharacter* TargetChar = Cast<ACharacter>(Target))
			{
				Feet.Z -= TargetChar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			}
			Decal->SetWorldLocationAndRotation(Feet, FRotator(-90.0f, 0.0f, 0.0f));
			Decal->DecalSize = FVector(150.0f, TargetMarkerSize, TargetMarkerSize);
			Decal->MarkRenderStateDirty();
			Decal->SetHiddenInGame(false);
		}
		else
		{
			Decal->SetHiddenInGame(true);
		}
	}

	if (RangeDecal || TargetDecal)
	{
		World->GetTimerManager().SetTimer(IndicatorTimerHandle, this, &UCombatComponent::HideIndicators, IndicatorDuration, false);
	}
}

void UCombatComponent::HideIndicators()
{
	if (RangeDecal)
	{
		RangeDecal->SetHiddenInGame(true);
	}
	if (TargetDecal)
	{
		TargetDecal->SetHiddenInGame(true);
	}
}

float UCombatComponent::GetCurrentDamage() const
{
	const UStatComponent* Stat = GetStat();
	const float Attack = Stat ? Stat->GetAttack() : 0.0f;
	return Attack * CurrentAttack.DamageMultiplier * CurrentDamageScale * GetDamageBuffMultiplier();
}

/* ============================== 추가 타격 (스킬 1) ============================== */

void UCombatComponent::StartExtraHits()
{
	// 한 공격에서 한 번만 (Attack Hit 노티파이가 여러 개여도 중복 시작 X)
	if (bExtraHitsStarted || CurrentExtraHits <= 0)
	{
		return;
	}
	bExtraHitsStarted = true;
	RemainingExtraHits = CurrentExtraHits;

	GetWorld()->GetTimerManager().SetTimer(ExtraHitTimerHandle, this, &UCombatComponent::DoExtraHit,
		CurrentHitInterval, true);
}

void UCombatComponent::DoExtraHit()
{
	const APlayerCharacter* Char = GetOwnerCharacter();
	if (RemainingExtraHits <= 0 || !Char || Char->IsDead())
	{
		StopExtraHits();
		return;
	}
	--RemainingExtraHits;

	if (IsRangedAttack())
	{
		FireProjectiles();
	}
	else
	{
		// 근접: 같은 판정 범위를 한 번 더 검사 (이미 맞은 적도 다시 맞는다)
		const bool bWasActive = bHitWindowActive;
		HitActorsThisWindow.Reset();
		LastHitLocation = GetHitLocation();
		bHitWindowActive = true;
		TickHitWindow();
		bHitWindowActive = bWasActive;
	}

	if (RemainingExtraHits <= 0)
	{
		StopExtraHits();
	}
}

void UCombatComponent::StopExtraHits()
{
	RemainingExtraHits = 0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ExtraHitTimerHandle);
	}
}

/* ============================== 데미지 버프 (스킬 2) ============================== */

void UCombatComponent::StartDamageBuff(float Multiplier, float Duration)
{
	UWorld* World = GetWorld();
	if (!World || Duration <= 0.0f)
	{
		return;
	}

	// 버프 중에 다시 쓰면 배율은 큰 쪽, 시간은 새로 갱신
	DamageBuffMultiplier = IsDamageBuffActive() ? FMath::Max(DamageBuffMultiplier, Multiplier) : Multiplier;
	DamageBuffEndTime = World->GetTimeSeconds() + Duration;

	World->GetTimerManager().SetTimer(DamageBuffTimerHandle, this, &UCombatComponent::EndDamageBuff, Duration, false);

	UE_LOG(LogTemp, Log, TEXT("[Combat] Damage buff x%.2f for %.1fs"), DamageBuffMultiplier, Duration);
	OnDamageBuffChanged.Broadcast(true, DamageBuffMultiplier, Duration);
}

void UCombatComponent::EndDamageBuff()
{
	DamageBuffMultiplier = 1.0f;
	DamageBuffEndTime = 0.0f;
	OnDamageBuffChanged.Broadcast(false, 1.0f, 0.0f);
}

bool UCombatComponent::IsDamageBuffActive() const
{
	const UWorld* World = GetWorld();
	return World && DamageBuffEndTime > World->GetTimeSeconds();
}

float UCombatComponent::GetDamageBuffRemaining() const
{
	const UWorld* World = GetWorld();
	return World ? FMath::Max(DamageBuffEndTime - World->GetTimeSeconds(), 0.0f) : 0.0f;
}

/* ============================== 원거리 ============================== */

bool UCombatComponent::IsRangedAttack() const
{
	return CurrentAttack.ProjectileClass != nullptr;
}

FVector UCombatComponent::GetAimIntentDirection() const
{
	const APlayerCharacter* Char = GetOwnerCharacter();
	if (!Char)
	{
		return FVector::ForwardVector;
	}

	// 카메라가 보는 수평 방향
	if (bAimWithCamera && Char->GetController())
	{
		return FRotator(0.0f, Char->GetControlRotation().Yaw, 0.0f).Vector();
	}

	// 이동 입력 방향 (가속 방향 = 지금 누르고 있는 방향)
	const FVector InputDir = Char->GetCharacterMovement()->GetCurrentAcceleration().GetSafeNormal2D();
	return InputDir.IsNearlyZero() ? Char->GetActorForwardVector().GetSafeNormal2D() : InputDir;
}

AActor* UCombatComponent::FindAutoAimTarget(const FVector& Origin, const FVector& AimDir, float Range) const
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (AutoAimAngle <= 0.0f || !World || !Owner)
	{
		return nullptr;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AutoAim), false, Owner);
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Range), QueryParams);

	const FVector Forward = AimDir.GetSafeNormal2D();
	const float CosLimit = FMath::Cos(FMath::DegreesToRadians(AutoAimAngle));

	// 화면 기준 조준: 플레이어 컨트롤러 + 화면 크기
	const APawn* OwnerPawn = Cast<APawn>(Owner);
	const APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	int32 ViewX = 0, ViewY = 0;
	if (PC)
	{
		PC->GetViewportSize(ViewX, ViewY);
	}
	const bool bUseScreen = bAutoAimOnScreen && PC && ViewX > 0 && ViewY > 0;

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	TSet<AActor*> Checked;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsValid(Candidate) || Candidate == Owner || Checked.Contains(Candidate))
		{
			continue;
		}
		Checked.Add(Candidate);

		// 체력이 있고 살아있는 대상만 (몬스터 / 보스). 플레이어는 제외
		const UHealthComponent* Health = Candidate->FindComponentByClass<UHealthComponent>();
		if (!Health || Health->IsDead() || Candidate->IsA<APlayerCharacter>())
		{
			continue;
		}

		const FVector ToTarget = Candidate->GetActorLocation() - Origin;
		const float Dist = ToTarget.Size();
		if (Dist > Range)
		{
			continue;
		}

		// 조준 오차 (0 = 정중앙). 화면 모드: 화면에 보이는지 / 각도 모드: 조준 방향 원뿔 안인지
		float AimError = 0.0f;
		const float Cos = FVector::DotProduct(Forward, ToTarget.GetSafeNormal2D());
		FVector2D ScreenPos;
		if (bUseScreen && PC->ProjectWorldLocationToScreen(Candidate->GetActorLocation(), ScreenPos))
		{
			const FVector2D Normalized(ScreenPos.X / ViewX, ScreenPos.Y / ViewY);
			const float Min = AutoAimScreenMargin;
			const float Max = 1.0f - AutoAimScreenMargin;
			if (Normalized.X < Min || Normalized.X > Max || Normalized.Y < Min || Normalized.Y > Max)
			{
				continue;   // 화면 밖
			}
			AimError = (Normalized - FVector2D(0.5f, 0.5f)).Size();   // 0 ~ 0.7
		}
		else if (bUseScreen)
		{
			continue;   // 카메라 뒤쪽
		}
		else
		{
			if (Cos < CosLimit)
			{
				continue;
			}
			AimError = 1.0f - Cos;
		}

		// 벽 / 지형 뒤에 숨은 적은 제외
		FCollisionQueryParams LosParams(SCENE_QUERY_STAT(AutoAimLOS), false, Owner);
		LosParams.AddIgnoredActor(Candidate);
		if (World->LineTraceTestByObjectType(Origin, Candidate->GetActorLocation(),
			FCollisionObjectQueryParams(ECC_WorldStatic), LosParams))
		{
			continue;
		}

		// 조준선에 가까울수록, 가까이 있을수록 우선
		const float Score = AimError * 2.0f + Dist / Range;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

FVector UCombatComponent::GetMuzzleLocation() const
{
	const ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char)
	{
		return FVector::ZeroVector;
	}

	const USkeletalMeshComponent* Mesh = Char->GetMesh();
	if (!CurrentAttack.MuzzleSocket.IsNone() && Mesh && Mesh->DoesSocketExist(CurrentAttack.MuzzleSocket))
	{
		return Mesh->GetSocketLocation(CurrentAttack.MuzzleSocket);
	}
	return Char->GetActorTransform().TransformPosition(CurrentAttack.ProjectileSpawnOffset);
}

void UCombatComponent::FaceTowards(const FVector& Direction) const
{
	if (APlayerCharacter* Char = GetOwnerCharacter())
	{
		Char->FaceDirection(Direction);   // AttackTurnSpeed 로 부드럽게 회전
		return;
	}

	AActor* Owner = GetOwner();
	const FVector Flat = Direction.GetSafeNormal2D();
	if (Owner && !Flat.IsNearlyZero())
	{
		Owner->SetActorRotation(FRotator(0.0f, Flat.Rotation().Yaw, 0.0f));
	}
}

void UCombatComponent::FireProjectiles()
{
	APlayerCharacter* Char = GetOwnerCharacter();
	UStatComponent* Stat = GetStat();
	UWorld* World = GetWorld();
	if (!Char || !Stat || !World || !CurrentAttack.ProjectileClass)
	{
		return;
	}

	// 공격 시작 때 노린 대상이 그 사이 죽었으면 다시 찾는다
	AActor* Target = AimTarget.Get();
	if (Target)
	{
		const UHealthComponent* Health = Target->FindComponentByClass<UHealthComponent>();
		if (!Health || Health->IsDead())
		{
			Target = nullptr;
		}
	}
	if (!Target)
	{
		Target = FindAutoAimTarget(Char->GetActorLocation(), AimDirection, CurrentAttack.MaxRange);
		AimTarget = Target;
	}
	if (Target)
	{
		const FVector ToTarget = (Target->GetActorLocation() - Char->GetActorLocation()).GetSafeNormal2D();
		if (!ToTarget.IsNearlyZero())
		{
			AimDirection = ToTarget;
		}
	}

	// 이동하면서 쏘는 중이어도 발사 순간에는 조준 방향을 본다
	FaceTowards(AimDirection);

	const FVector Muzzle = GetMuzzleLocation();

	// 대상이 있으면 높이까지 맞춰서 정확히 그쪽으로, 없으면 수평으로
	FVector BaseDir = AimDirection;
	if (Target)
	{
		const FVector ToTarget3D = (Target->GetActorLocation() - Muzzle).GetSafeNormal();
		if (!ToTarget3D.IsNearlyZero())
		{
			BaseDir = ToTarget3D;
		}
	}

	const float Damage = GetCurrentDamage();
	const int32 Count = FMath::Max(CurrentAttack.ProjectileCount, 1);

	for (int32 i = 0; i < Count; ++i)
	{
		// 여러 발이면 부채꼴로 고르게 퍼뜨린다
		const float YawOffset = (Count > 1)
			? FMath::Lerp(-CurrentAttack.SpreadAngle * 0.5f, CurrentAttack.SpreadAngle * 0.5f, static_cast<float>(i) / (Count - 1))
			: 0.0f;
		const FVector Dir = BaseDir.RotateAngleAxis(YawOffset, FVector::UpVector);
		const FTransform SpawnTransform(Dir.Rotation(), Muzzle);

		APlayerProjectile* Projectile = World->SpawnActorDeferred<APlayerProjectile>(CurrentAttack.ProjectileClass,
			SpawnTransform, Char, Char, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Projectile)
		{
			continue;
		}

		// 한 발일 때만 유도 (부채꼴이 한 점으로 모이지 않도록)
		Projectile->InitProjectile(this, Dir, Damage, CurrentAttack.KnockbackStrength, CurrentAttack.ProjectileSpeed,
			CurrentAttack.MaxRange, CurrentAttack.bPierce, Count == 1 ? Target : nullptr);
		Projectile->FinishSpawning(SpawnTransform);

		if (bDrawHitDebug)
		{
			DrawDebugLine(World, Muzzle, Muzzle + Dir * CurrentAttack.MaxRange, FColor::Cyan, false, 1.0f, 0, 1.5f);
		}
	}

	if (bDrawHitDebug && Target)
	{
		DrawDebugSphere(World, Target->GetActorLocation(), 40.0f, 12, FColor::Yellow, false, 1.0f);
	}
}

bool UCombatComponent::ApplyProjectileHit(AActor* Target, const FVector& HitLocation, float Damage, float Knockback,
	const FVector& Direction)
{
	// 투사체는 멀리서 맞으므로 히트스톱은 맞은 적에게만 (내 애니메이션은 멈추지 않음)
	return ApplyHitCommon(Target, HitLocation, Damage, Knockback, Direction.GetSafeNormal2D(), false);
}

/* ============================== 콤보 ============================== */

void UCombatComponent::OpenComboWindow()
{
	bComboWindowOpen = true;
}

void UCombatComponent::CloseComboWindow()
{
	bComboWindowOpen = false;

	APlayerCharacter* Char = GetOwnerCharacter();

	// 콤보 구간 동안 공격 버튼을 눌렀다면 -> 구간이 끝나는 순간 다음 타로 넘어간다
	if (bComboQueued && Char && Char->GetCharacterState() == ECharacterState::Attacking)
	{
		bComboQueued = false;

		if (ComboAttacks.IsValidIndex(ComboIndex + 1))
		{
			++ComboIndex;
			StartAttack(ComboAttacks[ComboIndex], ECharacterState::Attacking, 1.0f);
		}
	}

	bComboQueued = false;
}

void UCombatComponent::CancelAttack()
{
	ComboIndex = 0;
	bComboWindowOpen = false;
	bComboQueued = false;
	bHitWindowActive = false;
	HitActorsThisWindow.Reset();

	// 피격 / 회피 / 사망으로 끊기면 남은 추가 타격도 취소
	StopExtraHits();
}

void UCombatComponent::OnAttackFinished()
{
	// 몽타주가 정상적으로 끝난 경우: 남은 추가 타격(연사)은 마저 나가도록 둔다
	ComboIndex = 0;
	bComboWindowOpen = false;
	bComboQueued = false;
	bHitWindowActive = false;
	HitActorsThisWindow.Reset();
}

/* ============================== 히트 판정 ============================== */

FVector UCombatComponent::GetHitLocation() const
{
	const ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char)
	{
		return FVector::ZeroVector;
	}

	// 소켓이 지정되어 있고 실제로 있으면 -> 손/무기 위치를 따라간다
	const USkeletalMeshComponent* Mesh = Char->GetMesh();
	if (!CurrentAttack.TraceSocket.IsNone() && Mesh && Mesh->DoesSocketExist(CurrentAttack.TraceSocket))
	{
		return Mesh->GetSocketLocation(CurrentAttack.TraceSocket);
	}

	// 아니면 캐릭터 정면 일정 거리
	// 아직 공격 방향으로 도는 중이어도 판정은 노린 방향으로 나간다
	const APlayerCharacter* Player = Cast<APlayerCharacter>(Char);
	const FVector Facing = Player ? Player->GetDesiredFacingDirection() : Char->GetActorForwardVector();
	return Char->GetActorLocation() + Facing * CurrentAttack.HitForwardOffset;
}

void UCombatComponent::BeginHitWindow()
{
	// 원거리 공격: 노티파이 시작 순간 = 발사 순간 (근접 판정은 하지 않음)
	if (IsRangedAttack())
	{
		bHitWindowActive = false;
		FireProjectiles();
		StartExtraHits();
		return;
	}

	bHitWindowActive = true;
	HitActorsThisWindow.Reset();
	LastHitLocation = GetHitLocation();

	// 판정 구간이 아주 짧아도 최소 한 번은 검사
	TickHitWindow();
	StartExtraHits();
}

void UCombatComponent::TickHitWindow()
{
	if (!bHitWindowActive)
	{
		return;
	}

	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner)
	{
		return;
	}

	const FVector CurrentLocation = GetHitLocation();
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(CurrentAttack.HitRadius);

	// 몬스터 캡슐은 Pawn 채널
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(AttackHit), false, Owner);

	TArray<AActor*> Candidates;

	// 1) 현재 위치에서 겹친 대상
	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, CurrentLocation, FQuat::Identity, ObjectParams, Sphere, QueryParams);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		Candidates.AddUnique(Overlap.GetActor());
	}

	// 2) 지난 프레임 위치 -> 현재 위치 사이를 쓸고 지나간 대상
	//    (빠르게 휘두르면 프레임 사이에 적을 "건너뛰는" 문제를 막아준다)
	if (FVector::DistSquared(LastHitLocation, CurrentLocation) > 1.0f)
	{
		TArray<FHitResult> SweepHits;
		World->SweepMultiByObjectType(SweepHits, LastHitLocation, CurrentLocation, FQuat::Identity,
			ObjectParams, Sphere, QueryParams);
		for (const FHitResult& Hit : SweepHits)
		{
			Candidates.AddUnique(Hit.GetActor());
		}
	}

	if (bDrawHitDebug)
	{
		DrawDebugSphere(World, CurrentLocation, CurrentAttack.HitRadius, 12, FColor::Red, false, 0.5f);
		DrawDebugLine(World, LastHitLocation, CurrentLocation, FColor::Orange, false, 0.5f, 0, 2.0f);
	}

	for (AActor* Target : Candidates)
	{
		if (!IsValid(Target) || Target == Owner || HitActorsThisWindow.Contains(Target))
		{
			continue;
		}
		ApplyHit(Target, CurrentLocation);
	}

	LastHitLocation = CurrentLocation;
}

void UCombatComponent::EndHitWindow()
{
	bHitWindowActive = false;
	HitActorsThisWindow.Reset();
}

void UCombatComponent::ApplyHit(AActor* Target, const FVector& HitLocation)
{
	// 이번 휘두르기에서 이미 맞은 대상으로 기록 (중복 타격 방지)
	HitActorsThisWindow.Add(Target);

	APlayerCharacter* Char = GetOwnerCharacter();
	UStatComponent* Stat = GetStat();
	if (!Char || !Stat)
	{
		return;
	}

	// 최종 데미지 = 공격력 x 공격 배율 x (스킬 강화 배율) x (데미지 버프)
	const float Damage = GetCurrentDamage();

	// 넉백 방향: 나 -> 적
	const FVector Dir = (Target->GetActorLocation() - Char->GetActorLocation()).GetSafeNormal2D();

	ApplyHitCommon(Target, HitLocation, Damage, CurrentAttack.KnockbackStrength, Dir, true);
}

bool UCombatComponent::ApplyHitCommon(AActor* Target, const FVector& HitLocation, float Damage, float Knockback,
	const FVector& KnockbackDir, bool bHitStopSelf)
{
	APlayerCharacter* Char = GetOwnerCharacter();
	if (!Char || !IsValid(Target))
	{
		return false;
	}

	// 이미 죽은 적은 무시 (팀원의 HealthComponent 사용)
	UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>();
	if (TargetHealth && TargetHealth->IsDead())
	{
		return false;
	}

	// 언리얼 기본 데미지 시스템 -> 대상의 OnTakeAnyDamage -> HealthComponent 가 체력 감소
	UGameplayStatics::ApplyDamage(Target, Damage, Char->GetController(), Char, UDamageType::StaticClass());

	// 넉백 (태그로 제외 가능)
	if (Knockback > 0.0f && !KnockbackDir.IsNearlyZero() && !Target->ActorHasTag(NoKnockbackTag))
	{
		if (ACharacter* TargetChar = Cast<ACharacter>(Target))
		{
			TargetChar->LaunchCharacter(KnockbackDir * Knockback + FVector(0, 0, 80.0f), true, false);
		}
	}

	// 타격감
	if (HitCameraShake)
	{
		if (APlayerController* PC = Cast<APlayerController>(Char->GetController()))
		{
			PC->ClientStartCameraShake(HitCameraShake);
		}
	}
	StartHitStop(Target, bHitStopSelf);

	Char->NotifyHitEnemy(Target, HitLocation, Damage);
	OnHitEnemy.Broadcast(Target, Damage);

	// 이 공격으로 죽었는지
	if (TargetHealth && TargetHealth->IsDead())
	{
		OnEnemyKilled.Broadcast(Target);
	}
	return true;
}

void UCombatComponent::StartHitStop(AActor* Target, bool bIncludeSelf)
{
	if (HitStopDuration <= 0.0f)
	{
		return;
	}

	// CustomTimeDilation: 이 액터만 시간이 느리게 흐른다 (애니메이션도 같이 느려짐)
	// 월드 타이머는 영향을 받지 않으므로 HitStopDuration 후 정확히 복구된다.
	if (bIncludeSelf)
	{
		AActor* Owner = GetOwner();
		Owner->CustomTimeDilation = HitStopTimeDilation;
		HitStopActors.AddUnique(Owner);
	}

	if (IsValid(Target))
	{
		Target->CustomTimeDilation = HitStopTimeDilation;
		HitStopActors.AddUnique(Target);
	}

	GetWorld()->GetTimerManager().SetTimer(HitStopTimerHandle, this, &UCombatComponent::EndHitStop,
		HitStopDuration, false);
}

void UCombatComponent::EndHitStop()
{
	for (const TWeakObjectPtr<AActor>& Actor : HitStopActors)
	{
		if (Actor.IsValid())
		{
			Actor->CustomTimeDilation = 1.0f;
		}
	}
	HitStopActors.Reset();
}

/* ============================== 쿨타임 ============================== */

const FSkillData* UCombatComponent::GetSkillData(EAttackType SkillType) const
{
	switch (SkillType)
	{
	case EAttackType::Skill1: return &Skill1;
	case EAttackType::Skill2: return &Skill2;
	default:                    return nullptr;
	}
}

float UCombatComponent::GetSkillCooldown(EAttackType SkillType) const
{
	const FSkillData* Skill = GetSkillData(SkillType);
	if (!Skill)
	{
		return 0.0f;
	}

	const float Reduction = IsSkillUpgraded(SkillType) ? Skill->UpgradeCooldownReduction : 0.0f;
	return FMath::Max(Skill->Cooldown - Reduction, 0.0f);
}

float UCombatComponent::GetCooldownRemaining(EAttackType SkillType) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return 0.0f;
	}

	float ReadyTime = 0.0f;
	switch (SkillType)
	{
	case EAttackType::Skill1: ReadyTime = Skill1ReadyTime; break;
	case EAttackType::Skill2: ReadyTime = Skill2ReadyTime; break;
	default: return 0.0f;
	}

	return FMath::Max(ReadyTime - World->GetTimeSeconds(), 0.0f);
}

float UCombatComponent::GetCooldownRatio(EAttackType SkillType) const
{
	const float Total = GetSkillCooldown(SkillType);
	return Total > 0.0f ? FMath::Clamp(GetCooldownRemaining(SkillType) / Total, 0.0f, 1.0f) : 0.0f;
}

void UCombatComponent::HandleSkillReady(EAttackType SkillType)
{
	OnSkillReady.Broadcast(SkillType);
}

/* ============================== 스킬 강화 ============================== */

bool UCombatComponent::IsSkillUpgraded(EAttackType SkillType) const
{
	switch (SkillType)
	{
	case EAttackType::Skill1: return bSkill1Upgraded;
	case EAttackType::Skill2: return bSkill2Upgraded;
	default:                    return false;
	}
}

void UCombatComponent::SetSkillUpgraded(EAttackType SkillType, bool bUpgraded, bool bNotify)
{
	bool* Flag = nullptr;
	switch (SkillType)
	{
	case EAttackType::Skill1: Flag = &bSkill1Upgraded; break;
	case EAttackType::Skill2: Flag = &bSkill2Upgraded; break;
	default: return;
	}

	if (*Flag == bUpgraded)
	{
		return;
	}
	*Flag = bUpgraded;

	UE_LOG(LogTemp, Log, TEXT("[Combat] Skill%d upgrade: %s"), SkillType == EAttackType::Skill1 ? 1 : 2,
		bUpgraded ? TEXT("ON") : TEXT("OFF"));

	if (bUpgraded && bNotify)
	{
		OnSkillUpgraded.Broadcast(SkillType);
	}
}

void UCombatComponent::ApplySkillUpgradesFromGameInstance(bool bNotify)
{
	const UA7GameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UA7GameInstance>() : nullptr;
	if (!GI || !bUseStageSkillUpgrades)
	{
		return;
	}

	// Stage A 강화 -> 스킬 1
	if (GI->IsStageASkillUpgradeAcquired() && !bSkill1Upgraded)
	{
		bSkill1Upgraded = true;
		UE_LOG(LogTemp, Log, TEXT("[Combat] Skill1 upgraded"));
		if (bNotify)
		{
			OnSkillUpgraded.Broadcast(EAttackType::Skill1);
		}
	}

	// Stage B 강화 -> 스킬 2
	if (GI->IsStageBSkillUpgradeAcquired() && !bSkill2Upgraded)
	{
		bSkill2Upgraded = true;
		UE_LOG(LogTemp, Log, TEXT("[Combat] Skill2 upgraded"));
		if (bNotify)
		{
			OnSkillUpgraded.Broadcast(EAttackType::Skill2);
		}
	}
}

void UCombatComponent::TryAcquireSkillUpgrades()
{
	UA7GameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UA7GameInstance>() : nullptr;
	if (!GI || !bUseStageSkillUpgrades)
	{
		return;
	}

	// AcquireStageXSkillUpgrade 는 "강화 가능 + 아직 획득 안 함" 일 때만 true 를 반환한다
	if (GI->IsStageASkillUpgradeAvailable())
	{
		GI->AcquireStageASkillUpgrade();
	}
	if (GI->IsStageBSkillUpgradeAvailable())
	{
		GI->AcquireStageBSkillUpgrade();
	}

	ApplySkillUpgradesFromGameInstance(true);
}
