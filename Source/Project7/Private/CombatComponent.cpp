#include "CombatComponent.h"
#include "PlayerCharacter.h"
#include "StatComponent.h"
#include "A7GameInstance.h"
#include "HealthComponent.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraShakeBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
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

	// 강화되었다면 몽타주 / 데미지 배율 교체
	const bool bUpgraded = IsSkillUpgraded(SkillType);

	FAttackData Data = Skill->Attack;
	if (bUpgraded && Skill->UpgradedMontage)
	{
		Data.Montage = Skill->UpgradedMontage;
	}
	const float DamageScale = bUpgraded ? Skill->UpgradeDamageScale : 1.0f;

	if (!StartAttack(Data, ECharacterState::UsingSkill, DamageScale))
	{
		return false;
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

bool UCombatComponent::StartAttack(const FAttackData& Data, ECharacterState State, float ExtraDamageScale)
{
	APlayerCharacter* Char = GetOwnerCharacter();

	if (!Char || !Data.Montage)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Combat] Attack montage is not set."));
		return false;
	}

	CurrentAttack = Data;
	CurrentDamageScale = ExtraDamageScale;
	bComboWindowOpen = false;
	bComboQueued = false;
	bHitWindowActive = false;

	// 공격 직전에 입력 방향으로 몸을 돌린다 (원하는 방향으로 때리기)
	Char->FaceMovementInputDirection();

	return Char->PlayActionMontage(Data.Montage, State, Data.PlayRate, Data.bSuperArmor);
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
}

void UCombatComponent::OnAttackFinished()
{
	CancelAttack();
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
	return Char->GetActorLocation() + Char->GetActorForwardVector() * CurrentAttack.HitForwardOffset;
}

void UCombatComponent::BeginHitWindow()
{
	bHitWindowActive = true;
	HitActorsThisWindow.Reset();
	LastHitLocation = GetHitLocation();

	// 판정 구간이 아주 짧아도 최소 한 번은 검사
	TickHitWindow();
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

	// 이미 죽은 적은 무시 (팀원의 HealthComponent 사용)
	UHealthComponent* TargetHealth = Target->FindComponentByClass<UHealthComponent>();
	if (TargetHealth && TargetHealth->IsDead())
	{
		return;
	}

	// 최종 데미지 = 공격력 x 공격 배율 x (스킬 강화 배율)
	const float Damage = Stat->GetAttack() * CurrentAttack.DamageMultiplier * CurrentDamageScale;

	// 언리얼 기본 데미지 시스템 -> 대상의 OnTakeAnyDamage -> HealthComponent 가 체력 감소
	UGameplayStatics::ApplyDamage(Target, Damage, Char->GetController(), Char, UDamageType::StaticClass());

	// 넉백 (태그로 제외 가능)
	if (CurrentAttack.KnockbackStrength > 0.0f && !Target->ActorHasTag(NoKnockbackTag))
	{
		if (ACharacter* TargetChar = Cast<ACharacter>(Target))
		{
			FVector Dir = Target->GetActorLocation() - Char->GetActorLocation();
			Dir.Z = 0.0f;
			Dir.Normalize();
			TargetChar->LaunchCharacter(Dir * CurrentAttack.KnockbackStrength + FVector(0, 0, 80.0f), true, false);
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
	StartHitStop(Target);

	Char->NotifyHitEnemy(Target, HitLocation, Damage);
	OnHitEnemy.Broadcast(Target, Damage);

	// 이 공격으로 죽었는지
	if (TargetHealth && TargetHealth->IsDead())
	{
		OnEnemyKilled.Broadcast(Target);
	}
}

void UCombatComponent::StartHitStop(AActor* Target)
{
	if (HitStopDuration <= 0.0f)
	{
		return;
	}

	// CustomTimeDilation: 이 액터만 시간이 느리게 흐른다 (애니메이션도 같이 느려짐)
	// 월드 타이머는 영향을 받지 않으므로 HitStopDuration 후 정확히 복구된다.
	AActor* Owner = GetOwner();
	Owner->CustomTimeDilation = HitStopTimeDilation;
	HitStopActors.AddUnique(Owner);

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

void UCombatComponent::ApplySkillUpgradesFromGameInstance(bool bNotify)
{
	const UA7GameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<UA7GameInstance>() : nullptr;
	if (!GI)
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
	if (!GI)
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
