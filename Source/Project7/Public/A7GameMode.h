// A7GameMode.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"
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

    // 사망 후 돌아갈 성소 맵 이름
    // 현재는 테스트 맵을 임시 성소로 사용
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "A7|Respawn")
    FName SanctuaryLevelName = TEXT("L_A7ContinueTest");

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

    // 승인된 리스폰 요청을 처리하여 성소 맵으로 이동
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    bool TravelToSanctuaryForRespawn(AController* PlayerController);

    // 플레이어 리스폰 완료 처리
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    void FinishPlayerRespawn(AController* PlayerController);

    // 플레이어 리스폰 요청 취소
    UFUNCTION(BlueprintCallable, Category = "A7|Respawn")
    void CancelPlayerRespawn(AController* PlayerController);

    // 이어하기 복원이 남아 있을 때 기존 재시도 타이머 시작
    void StartPendingContinueRestore();

protected:

    virtual void BeginPlay() override;

    // 리스폰 요청 처리 중인지 확인
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "A7|Respawn")
    bool bRespawnRequested = false;

    // 플레이어 시작 처리 후 이어하기 위치 복원
    virtual void HandleStartingNewPlayer_Implementation(
        APlayerController* NewPlayer) override;

    // 현재 리스폰 요청을 보낸 Controller
    UPROPERTY(Transient)
    TObjectPtr<AController> PendingRespawnController = nullptr;

    // 이어하기 위치 복원을 다시 시도하는 함수
    void TryRestoreContinuePlayer();

    // 성소 도착 후 플레이어가 준비되면 자동 저장
    void TryAutoSaveAtSanctuary();

    // 성소 자동 저장을 재시도하기 위한 타이머
    FTimerHandle SanctuaryAutoSaveTimerHandle;

    // 위치 복원 재시도 타이머
    FTimerHandle ContinueRestoreTimerHandle;

    // 일반 맵 이동 후 도감 데이터 복원
    void TryRestoreFieldGuide();

    // 도감 복원 재시도 타이머
    FTimerHandle FieldGuideRestoreTimerHandle;

    // 도감 복원 시도 횟수
    int32 FieldGuideRestoreAttemptCount = 0;

    // 최대 100회 재시도
    static constexpr int32 MaxFieldGuideRestoreAttempts = 100;

    // 현재 Pawn에 도감 복원이 완료되었는지 기록
    TWeakObjectPtr<APawn> FieldGuideRestoredPawn;

    // 위치 복원 시도 횟수
    int32 ContinueRestoreAttemptCount = 0;

    // 최대 복원 시도 횟수
    static constexpr int32 MaxContinueRestoreAttempts = 100;

    // 포션 자동 복원 재시도 함수
    void TryRestorePlayerPotion();

    // 성소에서 포션을 최대 수량까지 충전
    bool TryRefillPotionAtSanctuary();

    // 포션 자동 복원 타이머
    FTimerHandle PotionRestoreTimerHandle;

    // 포션 복원 시도 횟수
    int32 PotionRestoreAttemptCount = 0;

    // 포션 복원 최대 시도 횟수
    static constexpr int32 MaxPotionRestoreAttempts = 100;

    // 실제 플레이어의 체력과 포션 상태 출력
    void LogContinuePlayerStatus(const TCHAR* CheckPoint);

    // 이어하기 1초 후 상태 확인
    void CheckContinueStatusAfterOneSecond();

    // 이어하기 3초 후 상태 확인
    void CheckContinueStatusAfterThreeSeconds();

    // 진단용 타이머
    FTimerHandle ContinueHealthPotionDebugTimer1;
    FTimerHandle ContinueHealthPotionDebugTimer3;
};
