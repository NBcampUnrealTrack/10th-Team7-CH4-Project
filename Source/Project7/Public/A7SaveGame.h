// A7SaveGame.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "A7SaveGame.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT7_API UA7SaveGame : public USaveGame
{
	GENERATED_BODY()
	
public:

    // 스테이지 클리어 기록
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageACleared = false;

    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageBCleared = false;

    // 최종 보스 클리어 기록
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bFinalCleared = false;

    // 스킬 강화 가능 여부
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageASkillUpgradeAvailable = false;

    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageBSkillUpgradeAvailable = false;

    // Stage A 도감 진행률 저장 (0~100)
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    float StageAProgress = 0.0f;

    // Stage B 도감 진행률 저장 (0~100)
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    float StageBProgress = 0.0f;

   // Stage A 스킬 강화 획득 여부 저장
   // true: 강화 획득 완료 / false: 아직 획득하지 않음
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageASkillUpgradeAcquired = false;

    // Stage B 스킬 강화 획득 여부 저장
    // true: 강화 획득 완료 / false: 아직 획득하지 않음
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save")
    bool bStageBSkillUpgradeAcquired = false;

    // 도감에 등록된 항목 ID 목록
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|FieldGuide")
    TArray<FName> RegisteredGuideEntries;

    // 몬스터별 누적 처치 횟수
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|FieldGuide")
    TMap<FName, int32> MonsterGuideKillCounts;

    // 저장한 플레이어 위치가 있는지
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Player")
    bool bHasSavedPlayerTransform = false;

    // 저장 당시 플레이하던 레벨 이름
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Player")
    FString SavedLevelName;

    // 저장 당시 플레이어 위치
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Player")
    FVector SavedPlayerLocation = FVector::ZeroVector;

    // 저장 당시 플레이어 방향
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Player")
    FRotator SavedPlayerRotation = FRotator::ZeroRotator;

    // 저장 당시 카메라가 바라보던 방향
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Player")
    FRotator SavedControlRotation = FRotator::ZeroRotator;

   // 상자를 통해 획득한 최대 포션 보유량 (0~6)
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Potion")
    int32 SavedPotionCapacity = 0;

    // 저장 당시 남아 있던 포션 개수
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Potion")
    int32 SavedPotionRemaining = 0;

    // 이미 개봉한 포션 상자의 고유 ID 목록
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Potion")
    TArray<FName> OpenedPotionChestIDs;

    // 저장 당시 플레이어 체력 정보가 있는지
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Health")
    bool bHasSavedHealth = false;

    // 저장 당시 플레이어의 현재 체력
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Health")
    float SavedCurrentHP = 0.0f;

    // 저장 당시 플레이어의 최대 체력 (검증용)
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Health")
    float SavedMaxHP = 0.0f;

    // 마지막 저장 시점에 죽어 있던 몬스터의 고유 ID 목록
    // 일반 이어하기에서만 사용
    // 성소 방문 후 스테이지 재입장 시에는 적용하지 않음
    UPROPERTY(BlueprintReadWrite, Category = "A7|Save|Monster")
    TArray<FName> SavedDeadMonsterIDs;
};
