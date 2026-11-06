// A7GameMode.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "A7GameMode.generated.h"

class AA7GameState;
class UA7GameInstance;

// 현재 스테이지 종류
UENUM(BlueprintType)
enum class EA7StageType : uint8
{
    None UMETA(DisplayName = "None"),
    StageA UMETA(DisplayName = "Stage A"),
    StageB UMETA(DisplayName = "Stage B"),
    Boss UMETA(DisplayName = "Boss")
    StageB UMETA(DisplayName = "Stage B")
};


/**
 * 
 */
UCLASS()
class PROJECT7_API AA7GameMode : public AGameModeBase
{
	GENERATED_BODY()
	
public:

    AA7GameMode();

    // 현재 스테이지 종류
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category = "A7|Stage")
    EA7StageType CurrentStage = EA7StageType::None;

    // 도감 클리어 기준 (0~100)
    // 스테이지 클리어 기준 (0~100)
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "A7|Progress",
        meta = (ClampMin = "0.0", ClampMax = "100.0"))
    float RequiredProgress = 80.0f;

    // 도감 80% 스킬 강화 가능
    UPROPERTY(
        EditDefaultsOnly,
        BlueprintReadOnly,
        Category = "A7|Skill",
        meta = (ClampMin = "0.0", ClampMax = "100.0")
    )
    float SkillUpgradeRequiredProgress = 80.0f;

    // 스테이지 시작
    UFUNCTION(BlueprintCallable, Category = "A7|GameLoop")
    void StartStage();

    // 스테이지 클리어
    UFUNCTION(BlueprintCallable, Category = "A7|GameLoop")
    void ClearStage();

    // 스테이지 초기화
    UFUNCTION(BlueprintCallable, Category = "A7|GameLoop")
    void ResetStage();

    // 도감 진행률 업데이트
    UFUNCTION(BlueprintCallable, Category = "A7|Progress")
    void UpdateStageProgress(float NewProgress);

    // 클리어 조건 검사
    UFUNCTION(BlueprintPure, Category = "A7|Progress")
    bool IsStageClearConditionMet() const;

    // 스킬 강화 가능 조건 확인
    UFUNCTION(BlueprintPure, Category = "A7|Skill")
    bool IsSkillUpgradeConditionMet() const;

    // 스킬 강화 가능 기록 처리
    UFUNCTION(BlueprintCallable, Category = "A7|Skill")
    void CheckSkillUpgradeAvailability();

    // 보스 도전 가능 여부
    UFUNCTION(BlueprintPure, Category = "A7|Boss")
    bool CanEnterBossStage() const;

    // 보스 스테이지 시작
    UFUNCTION(BlueprintCallable, Category = "A7|Boss")
    void StartBossStage();

    // 보스 클리어 처리
    UFUNCTION(BlueprintCallable, Category = "A7|Boss")
    void ClearBossStage();

    // 현재 GameState 가져오기
    UFUNCTION(BlueprintPure, Category = "A7|GameLoop")
    AA7GameState* GetA7GameState() const;

    // 현재 GameInstance 가져오기
    UFUNCTION(BlueprintPure, Category = "A7|GameLoop")
    UA7GameInstance* GetA7GameInstance() const;

protected:

    virtual void BeginPlay() override;
};
