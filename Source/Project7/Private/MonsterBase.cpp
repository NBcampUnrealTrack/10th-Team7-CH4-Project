#include "MonsterBase.h"
#include "A7AIController.h"
#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HealthComponent.h"
#include "A7GameInstance.h"
#include "A7FieldGuideComponent.h"
#include "GameFramework/DamageType.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimMontage.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/NavLinkProxy.h"
#include "Engine/World.h"
#include "TimerManager.h"

AMonsterBase::AMonsterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// 배치/스폰 시 자동으로 AIController가 붙어서 빙의하도록 고정
	AIControllerClass = AA7AIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
}

void AMonsterBase::BeginPlay()
{
	Super::BeginPlay();

	// 이어하기로 불러온 사망 기록에 있는 개체는 다시 나타나지 않게 제거
	if (UA7GameInstance* GI = Cast<UA7GameInstance>(GetGameInstance()))
	{
		const FName DeadRecordID = GetDeadRecordID();
		if (!DeadRecordID.IsNone() && GI->IsMonsterDead(DeadRecordID))
		{
			Destroy();
			return;
		}
	}

	HomeLocation = GetActorLocation();
	SetMoveSpeed(WalkSpeed);

	Health->OnDeath.AddDynamic(this, &AMonsterBase::HandleDeath);
}

float AMonsterBase::GetCurrentHP() const { return Health->GetCurrentHP(); }
float AMonsterBase::GetMaxHP() const { return Health->GetMaxHP(); }
float AMonsterBase::GetHPRatio() const { return Health->GetHPRatio(); }
bool AMonsterBase::IsDead() const { return Health->IsDead(); }

void AMonsterBase::HandleDeath(AController* Killer)
{
	ReportDeath(Killer);
	Die();
}

FName AMonsterBase::GetDeadRecordID() const
{
	if (MonsterInstanceID.IsNone())
	{
		return NAME_None;
	}

	UA7GameInstance* GI = Cast<UA7GameInstance>(GetGameInstance());
	if (!GI)
	{
		return NAME_None;
	}

	// 스테이지 ID 는 현재 레벨 이름 사용 (레벨 이름 앞의 PIE 접두어는 제거됨)
	const FName StageID(*UGameplayStatics::GetCurrentLevelName(this, true));
	return GI->MakeStageMonsterID(StageID, MonsterInstanceID);
}

void AMonsterBase::ReportDeath(AController* Killer)
{
	// 1) 도감: 플레이어가 처치한 경우에만 종류 ID 로 처치 기록
	if (!GuideEntryID.IsNone())
	{
		APawn* KillerPawn = Killer ? Killer->GetPawn() : nullptr;
		if (!KillerPawn)
		{
			// Killer 가 전달되지 않는 경우를 대비한 대체 경로
			KillerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
		}

		if (KillerPawn && KillerPawn->IsPlayerControlled())
		{
			if (UA7FieldGuideComponent* Guide = KillerPawn->FindComponentByClass<UA7FieldGuideComponent>())
			{
				Guide->RecordMonsterKill(GuideEntryID);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("%s: 플레이어에 A7FieldGuideComponent가 없어 도감에 기록하지 못했습니다."), *GetName());
			}
		}
	}

	// 2) 개체 사망 기록 (이어하기 시 다시 나오지 않게)
	const FName DeadRecordID = GetDeadRecordID();
	if (DeadRecordID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: MonsterInstanceID가 비어 있어 사망 기록을 남기지 않습니다. (이어하기 시 다시 나타남)"), *GetName());
		return;
	}

	if (UA7GameInstance* GI = Cast<UA7GameInstance>(GetGameInstance()))
	{
		GI->RememberDeadMonster(DeadRecordID);
	}
}

void AMonsterBase::Die()
{
	// 진행 중이던 공격/점프 정리
	bIsAttacking = false;
	GetWorldTimerManager().ClearTimer(LinkJumpTimeoutHandle);
	PendingJumpLink.Reset();
	StopAnimMontage();

	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement(); // 죽었을때 못 움직이게 하는 코드.
	}

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DetachFromControllerPendingDestroy();

	// 사망 모션 재생 (없으면 0초)
	float DeathDuration = 0.f;
	if (DeathMontage)
	{
		DeathDuration = PlayAnimMontage(DeathMontage);
	}

	if (bRagdollAfterDeath)
	{
		// 몽타주가 블렌드 아웃되기 직전에 래그돌로 전환해서 자세가 튀지 않게 함
		const float BlendOut = DeathMontage ? DeathMontage->GetDefaultBlendOutTime() : 0.f;
		const float RagdollDelay = DeathDuration - BlendOut;
		if (RagdollDelay > KINDA_SMALL_NUMBER)
		{
			GetWorldTimerManager().SetTimer(RagdollTimerHandle, this, &AMonsterBase::StartRagdoll, RagdollDelay, false);
		}
		else
		{
			StartRagdoll();
		}
	}

	// 사망 모션이 끝난 뒤 DeadLifeSpan 초 후에 제거
	SetLifeSpan(DeathDuration + DeadLifeSpan);
}

void AMonsterBase::StartRagdoll()
{
	if (bRagdolling)
	{
		return;
	}

	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}
	bRagdolling = true;

	if (!MeshComp->GetPhysicsAsset())
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: 스켈레탈 메시에 Physics Asset이 없어 래그돌이 동작하지 않습니다."), *GetName());
	}

	// 현재 포즈에서 이어서 물리 시뮬레이션 시작
	MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	MeshComp->SetAllBodiesSimulatePhysics(true);
	MeshComp->SetSimulatePhysics(true);
	MeshComp->WakeAllRigidBodies();
	MeshComp->bBlendPhysics = true;
}

void AMonsterBase::PerformAttackHit()
{
	if (IsDead() || !HasAuthority() || !GetWorld())
	{
		return;
	}

	// 몬스터 앞쪽에 구를 만들어 겹치는 폰 검색
	const FVector Center = GetActorLocation() + GetActorForwardVector() * AttackHitForwardOffset;

	FCollisionQueryParams Params(FName(TEXT("MonsterAttackHit")), false, this);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(AttackHitRadius), Params);

#if ENABLE_DRAW_DEBUG
	if (bDrawAttackDebug)
	{
		DrawDebugSphere(GetWorld(), Center, AttackHitRadius, 16, FColor::Red, false, 0.5f);
	}
#endif

	// 플레이어만, 한 번의 타격에 한 명당 한 번만 데미지
	TSet<APawn*> Damaged;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* Target = Cast<APawn>(Overlap.GetActor());
		if (!Target || !Target->IsPlayerControlled() || Damaged.Contains(Target))
		{
			continue;
		}

		Damaged.Add(Target);
		UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());

		UE_LOG(LogTemp, Log, TEXT("[Monster] %s 가 %s 에게 데미지 %.1f"), *GetName(), *Target->GetName(), AttackDamage);
	}
}

void AMonsterBase::PerformAttackHit()
{
	if (IsDead() || !HasAuthority() || !GetWorld())
	{
		return;
	}

	// 몬스터 앞쪽에 구를 만들어 겹치는 폰 검색
	const FVector Center = GetActorLocation() + GetActorForwardVector() * AttackHitForwardOffset;

	FCollisionQueryParams Params(FName(TEXT("MonsterAttackHit")), false, this);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(AttackHitRadius), Params);

#if ENABLE_DRAW_DEBUG
	if (bDrawAttackDebug)
	{
		DrawDebugSphere(GetWorld(), Center, AttackHitRadius, 16, FColor::Red, false, 0.5f);
	}
#endif

	// 플레이어만, 한 번의 타격에 한 명당 한 번만 데미지
	TSet<APawn*> Damaged;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		APawn* Target = Cast<APawn>(Overlap.GetActor());
		if (!Target || !Target->IsPlayerControlled() || Damaged.Contains(Target))
		{
			continue;
		}

		Damaged.Add(Target);
		UGameplayStatics::ApplyDamage(Target, AttackDamage, GetController(), this, UDamageType::StaticClass());

		UE_LOG(LogTemp, Log, TEXT("[Monster] %s 가 %s 에게 데미지 %.1f"), *GetName(), *Target->GetName(), AttackDamage);
	}
}

void AMonsterBase::SetWalking() { SetMoveSpeed(WalkSpeed); }
void AMonsterBase::SetRunning() { SetMoveSpeed(RunSpeed); }

void AMonsterBase::SetMoveSpeed(float NewSpeed)
{
	GetCharacterMovement()->MaxWalkSpeed = NewSpeed;
}

void AMonsterBase::StartLinkJump(ANavLinkProxy* Link, const FVector& Destination, float ArcParam)
{
	if (IsDead())
	{
		return;
	}

	const FVector Start = GetActorLocation();
	// Destination 은 바닥 위치이므로 캡슐 중심 높이만큼 올려줌
	const FVector End = Destination + FVector(0.f, 0.f, GetSimpleCollisionHalfHeight());
	const float GravityZ = GetWorld()->GetGravityZ() * GetCharacterMovement()->GravityScale;

	FVector LaunchVelocity;
	if (UGameplayStatics::SuggestProjectileVelocity_CustomArc(this, LaunchVelocity, Start, End, GravityZ, ArcParam))
	{
		PendingJumpLink = Link;
		LaunchCharacter(LaunchVelocity, true, true);

		// 착지 이벤트가 오지 않는 경우를 대비한 안전장치
		GetWorldTimerManager().SetTimer(LinkJumpTimeoutHandle, this, &AMonsterBase::FinishLinkJump, 4.f, false);
	}
	else if (Link)
	{
		// 점프 궤적을 못 구하면 경로 이동만 재개
		Link->ResumePathFollowing(this);
	}
}

void AMonsterBase::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	FinishLinkJump();
}

void AMonsterBase::FinishLinkJump()
{
	GetWorldTimerManager().ClearTimer(LinkJumpTimeoutHandle);

	if (ANavLinkProxy* Link = PendingJumpLink.Get())
	{
		PendingJumpLink.Reset();
		Link->ResumePathFollowing(this);
	}
}
