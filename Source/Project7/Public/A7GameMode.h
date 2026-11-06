// A7GameMode.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Controller.h"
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
};

// 게임 진행 상태 UI 전달용 구조체
USTRUCT(BlueprintType)
struct FA7GameProgressInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    EA7StageType CurrentStage = EA7StageType::None;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    float StageProgress = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bIsPlaying = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bStageACleared = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bStageBCleared = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bBossUnlocked = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bGameCompleted = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bStageASkillUpgradeAvailable = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    bool bStageBSkillUpgradeAvailable = false;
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

    // 도감 진행률 전달
    UFUNCTION(BlueprintCallable, Category = "A7|Integration")
    void ReceiveEncyclopediaProgress(float ProgressPercent);

    // 보스 처치 결과 전달
    UFUNCTION(BlueprintCallable, Category = "A7|Integration")
    void ReceiveBossDefeated();

    // 스테이지 클리어 여부 확인
    UFUNCTION(BlueprintPure, Category = "A7|Integration")
    bool IsStageCompleted(EA7StageType StageType) const;

    // 현재 스테이지 플레이 중인지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Status")
    bool IsStagePlaying() const;

    // 현재 도감 진행률 확인
    UFUNCTION(BlueprintPure, Category = "A7|Status")
    float GetCurrentStageProgress() const;

    // 스테이지별 스킬 강화 가능 여부 확인
    UFUNCTION(BlueprintPure, Category = "A7|Status")
    bool IsStageSkillUpgradeAvailable(EA7StageType StageType) const;

    // 게임 진행 상태 정보 한 번에 조회
    UFUNCTION(BlueprintPure, Category = "A7|Status")
    FA7GameProgressInfo GetGameProgressInfo() const;

    // 현재 GameState 가져오기
    UFUNCTION(BlueprintPure, Category = "A7|GameLoop")
    AA7GameState* GetA7GameState() const;

    // 현재 GameInstance 가져오기
    UFUNCTION(BlueprintPure, Category = "A7|GameLoop")
    UA7GameInstance* GetA7GameInstance() const;

    // 플레이어 리스폰 가능 여부 확인
    UFUNCTION(BlueprintPure, Category = "A7|Respawn")
    bool CanPlayerRespawn(AController* PlayerController) const;

    // 플레이어 리스폰 요청
    // true: 요청 승인 / false: 요청 거절
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    bool RequestPlayerRespawn(AController* PlayerController);

    // 플레이어 리스폰 완료 처리
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    void FinishPlayerRespawn(AController* PlayerController);

    // 플레이어 리스폰 요청 취소
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    void CancelPlayerRespawn(AController* PlayerController);

protected:

    virtual void BeginPlay() override;

    // 리스폰 요청 처리 중인지 확인
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "A7|Respawn")
    bool bRespawnRequested = false;

    // 현재 리스폰 요청을 보낸 Controller
    UPROPERTY(Transient)
    TObjectPtr<AController> PendingRespawnController = nullptr;
};
