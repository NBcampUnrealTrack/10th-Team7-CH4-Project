#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "CombatTypes.generated.h"

class UAnimMontage;
class APlayerProjectile;

// ─────────────────────────────────────────────
// 캐릭터의 현재 행동 상태
//  - 한 번에 하나의 상태만 가진다.
//  - "지금 공격 중인데 포션을 마실 수 있나?" 같은 판단을 이 값 하나로 한다.
// ─────────────────────────────────────────────
UENUM(BlueprintType)
enum class ECharacterState : uint8
{
	Idle            UMETA(DisplayName = "Idle"),             // 아무 행동도 안 함 (이동/점프 가능)
	Attacking       UMETA(DisplayName = "Attacking"),        // 평타 중
	UsingSkill      UMETA(DisplayName = "Using Skill"),      // 스킬 1, 2 사용 중
	Dodging         UMETA(DisplayName = "Dodging"),          // 회피(구르기) 중
	HitReact        UMETA(DisplayName = "Hit React"),        // 피격 경직 중
	DrinkingPotion  UMETA(DisplayName = "Drinking Potion"),  // 포션 마시는 중
	Interacting     UMETA(DisplayName = "Interacting"),      // 조사 / 상자 열기 중
	Celebrating     UMETA(DisplayName = "Celebrating"),      // 강화 성공 기뻐하기 모션 중
	Dead            UMETA(DisplayName = "Dead")              // 쓰러짐
};

// 공격 종류 (쿨타임 / 강화 / UI 구분용)
UENUM(BlueprintType)
enum class EAttackType : uint8
{
	Basic   UMETA(DisplayName = "Basic Attack"),
	Skill1  UMETA(DisplayName = "Skill 1"),
	Skill2  UMETA(DisplayName = "Skill 2")
};

// 애니메이션 노티파이로 캐릭터에게 보내는 "이 타이밍에 이걸 해라" 신호
UENUM(BlueprintType)
enum class EAnimEvent : uint8
{
	PotionApply    UMETA(DisplayName = "Potion Apply"),    // 포션을 입에 댄 순간 -> 회복 시작
	InteractApply  UMETA(DisplayName = "Interact Apply")   // 손이 닿은 순간 -> 상호작용 실행
};

// ─────────────────────────────────────────────
// 공격 한 번에 대한 데이터
//  - 평타 1타, 2타, 3타 / 스킬 1 / 스킬 2 가 각각 하나씩 가진다.
//  - 기획 수치는 전부 블루프린트 디테일 패널에서 수정 가능.
// ─────────────────────────────────────────────
USTRUCT(BlueprintType)
struct FAttackData
{
	GENERATED_BODY()

	// 재생할 공격 몽타주 (AttackHit / ComboWindow 노티파이가 들어있어야 함)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	TObjectPtr<UAnimMontage> Montage = nullptr;

	// 몽타주 재생 속도
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.1"))
	float PlayRate = 1.0f;

	// 최종 데미지 = 공격력 x DamageMultiplier
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (ClampMin = "0.0"))
	float DamageMultiplier = 1.0f;

	// 히트 판정 구체의 반지름 (cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "1.0"))
	float HitRadius = 60.0f;

	// 판정 위치를 따라갈 소켓 (예: 손 "hand_r", 무기 "weapon_tip")
	// 비워두면 캐릭터 정면 HitForwardOffset 만큼 앞을 판정한다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit")
	FName TraceSocket = NAME_None;

	// TraceSocket 이 없을 때 사용할 정면 거리 (cm)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "0.0"))
	float HitForwardOffset = 90.0f;

	// 맞은 대상을 밀어내는 힘 (0이면 밀지 않음)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Hit", meta = (ClampMin = "0.0"))
	float KnockbackStrength = 250.0f;

	// true 면 이 공격 도중 맞아도 경직(피격 모션)이 일어나지 않는다. (데미지는 받음)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack")
	bool bSuperArmor = false;

	/* ───── 원거리 (ProjectileClass 를 지정하면 근접 판정 대신 투사체를 쏜다) ───── */

	// 발사할 투사체. 비워두면 근접 공격 (HitRadius / TraceSocket 사용)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged")
	TSubclassOf<APlayerProjectile> ProjectileClass;

	// 발사 위치 소켓 (예: "hand_R"). 없으면 캐릭터 기준 ProjectileSpawnOffset 위치
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged")
	FName MuzzleSocket = NAME_None;

	// 소켓이 없을 때 발사 위치 (캐릭터 기준: X 앞, Y 오른쪽, Z 위)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged")
	FVector ProjectileSpawnOffset = FVector(60.0f, 0.0f, 10.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged", meta = (ClampMin = "100.0"))
	float ProjectileSpeed = 2200.0f;

	// 사거리 (cm). 자동 조준 탐색 거리로도 쓰인다.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged", meta = (ClampMin = "100.0"))
	float MaxRange = 1500.0f;

	// 한 번에 쏘는 개수 (2 이상이면 부채꼴로 퍼짐)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged", meta = (ClampMin = "1", ClampMax = "12"))
	int32 ProjectileCount = 1;

	// 부채꼴 전체 각도 (도)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float SpreadAngle = 30.0f;

	// true 면 적을 관통해서 사거리 끝까지 날아간다
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Ranged")
	bool bPierce = false;
};

// ─────────────────────────────────────────────
// 스킬 데이터 = 공격 데이터 + 쿨타임 + 강화 수치
//  - 스킬 1 (기본값): 평타 데이터를 그대로 쓰고 타수를 추가 (ExtraHits)
//  - 스킬 2 (기본값): 일정 시간 데미지 증가 버프 (BuffDamageMultiplier / BuffDuration)
//  두 기능은 어느 스킬에서든 섞어 쓸 수 있다.
// ─────────────────────────────────────────────
USTRUCT(BlueprintType)
struct FSkillData
{
	GENERATED_BODY()

	// true: 평타 1타 데이터(몽타주, 투사체, 배율 ...)를 그대로 사용. Attack 의 Montage 를 넣으면 몽타주만 교체
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	bool bUseBasicAttackData = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FAttackData Attack;

	// 쿨타임 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill", meta = (ClampMin = "0.0"))
	float Cooldown = 5.0f;

	/* ───── 타수 추가 ───── */

	// 한 번 공격에 추가로 더 때리는 횟수 (2 = 총 3타). 원거리는 연사, 근접은 같은 범위를 다시 판정
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|MultiHit", meta = (ClampMin = "0", ClampMax = "20"))
	int32 ExtraHits = 0;

	// 추가 타격 사이 간격 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|MultiHit", meta = (ClampMin = "0.03"))
	float HitInterval = 0.12f;

	/* ───── 데미지 버프 ───── */

	// 스킬을 쓰면 이 배율로 모든 공격 데미지 증가 (1 = 버프 없음, 1.5 = 50% 증가)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Buff", meta = (ClampMin = "1.0"))
	float BuffDamageMultiplier = 1.0f;

	// 버프 지속 시간 (초, 0 = 버프 없음)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Buff", meta = (ClampMin = "0.0"))
	float BuffDuration = 0.0f;

	/* ───── 강화 (도감 진행률로 해금) ───── */

	// 강화 후 데미지에 추가로 곱해지는 배율 (1.5 = 50% 증가)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade", meta = (ClampMin = "1.0"))
	float UpgradeDamageScale = 1.0f;

	// 강화 후 줄어드는 쿨타임 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade", meta = (ClampMin = "0.0"))
	float UpgradeCooldownReduction = 1.0f;

	// 강화 후 추가 타수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade", meta = (ClampMin = "0", ClampMax = "20"))
	int32 UpgradeExtraHits = 0;

	// 강화 후 버프 배율 추가 (0.25 = 1.5배 -> 1.75배)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade", meta = (ClampMin = "0.0"))
	float UpgradeBuffMultiplierBonus = 0.0f;

	// 강화 후 버프 시간 추가 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade", meta = (ClampMin = "0.0"))
	float UpgradeBuffDurationBonus = 0.0f;

	// 강화 후 사용할 다른 몽타주 (비워두면 기존 몽타주 그대로)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill|Upgrade")
	TObjectPtr<UAnimMontage> UpgradedMontage = nullptr;
};

// 도감 진행률 단계에서 받는 스킬 강화
UENUM(BlueprintType)
enum class EGuideSkillUpgrade : uint8
{
	None    UMETA(DisplayName = "None"),
	Skill1  UMETA(DisplayName = "Skill 1 Upgrade"),
	Skill2  UMETA(DisplayName = "Skill 2 Upgrade"),
	All     UMETA(DisplayName = "All Skills Upgrade")   // 스킬 1, 2 일괄 강화
};

// ─────────────────────────────────────────────
// 도감 진행률 보너스 한 단계
//  기본값: 20 / 40 / 60 / 80 / 100% -> 체력·공격력·방어력 기본값의 +10%
//  (스킬 강화 기본은 스테이지 도감 80%: Stage A -> 스킬 1, Stage B -> 스킬 2)
//  % 보너스와 고정 수치 보너스는 함께 써도 된다.
// ─────────────────────────────────────────────
USTRUCT(BlueprintType)
struct FGuideStatBonus
{
	GENERATED_BODY()

	// 이 보너스를 받기 위한 도감 진행률 (0~100)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float RequiredProgress = 20.0f;

	// 기본 스탯 대비 % 증가 (10 = 기본값의 10%). 여러 단계는 더해진다 (10% + 10% = 20%)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus|Percent")
	float MaxHPPercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus|Percent")
	float AttackPercent = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus|Percent")
	float DefensePercent = 0.0f;

	// 이 단계에서 스킬 강화 (None 이면 스탯만)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	EGuideSkillUpgrade SkillUpgrade = EGuideSkillUpgrade::None;

	// ↓ 고정 수치 보너스

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float BonusMaxHP = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float BonusAttack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bonus")
	float BonusDefense = 0.0f;
};
