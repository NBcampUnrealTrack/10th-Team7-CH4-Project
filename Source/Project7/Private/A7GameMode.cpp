// A7GameMode.cpp


#include "A7GameMode.h"
#include "A7GameState.h"
#include "A7GameInstance.h"

AA7GameMode::AA7GameMode()
{
    GameStateClass = AA7GameState::StaticClass();
}

void AA7GameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp,Warning,TEXT("[A7] GameMode BeginPlay"));

    AA7GameState* State = GetA7GameState();

    // GameState가 없으면 초기화할 수 없음
    if (!State)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] BeginPlay Failed: GameState Not Found"));
        return;
    }

    // 이미 스테이지가 시작되었거나 클리어되었다면
    // BeginPlay에서 진행 상태를 초기화하지 않음
    if (State->GetGamePhase() != EA7GamePhase::Waiting)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] BeginPlay Reset Skipped: Stage Already Started"));
        return;
    }

    // 아직 시작하지 않은 스테이지만 초기화
    ResetStage();
}

AA7GameState* AA7GameMode::GetA7GameState() const
{
    return GetGameState<AA7GameState>();
}

UA7GameInstance* AA7GameMode::GetA7GameInstance() const
{
    return Cast<UA7GameInstance>(GetGameInstance());
}

void AA7GameMode::StartStage()
{
    AA7GameState* State = GetA7GameState();

    if (!State)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState Not Found"));
        return;
    }

    if (CurrentStage == EA7StageType::None)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Current Stage Is None"));
        return;
    }

    if (CurrentStage == EA7StageType::Boss)
    {
        StartBossStage();
        return;
    }

    // 이미 클리어한 스테이지 재시작 방지
    if (IsStageCompleted(CurrentStage))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Already Completed"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Already Cleared"));
        return;
    }

    // 현재 스테이지 시작
    State->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Started"));

    // 복원된 진행률이 이미 기준 이상인 경우 처리
    if (IsStageClearConditionMet())
    {
        ClearStage();
    }

    // 스킬 강화 조건 확인
    CheckSkillUpgradeAvailability();
}

void AA7GameMode::ClearStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState or GameInstance Not Found"));
        return;
    }

    // Playing 상태에서만 클리어 처리
    if (State->GetGamePhase() != EA7GamePhase::Playing)
    {
        return;
    }

    // 도감 80% 이상인지 확인
    if (!IsStageClearConditionMet())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Clear Progress Not Reached"));
        return;
    }

    switch (CurrentStage)
    {
    case EA7StageType::StageA:
        Instance->CompleteStageA();
        break;

    case EA7StageType::StageB:
        Instance->CompleteStageB();
        break;

    default:
        UE_LOG(LogTemp, Warning, TEXT("[A7] Invalid Stage"));
        return;
    }

    State->SetGamePhase(EA7GamePhase::Cleared);

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Cleared Successfully"));

    // 보스 해금 확인
    if (Instance->IsBossUnlocked())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Boss Unlocked!"));
    }
}

void AA7GameMode::ResetStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState Not Found"));
        return;
    }

    // 게임 상태를 Waiting으로 초기화
    State->ResetGamePhase();

    // 현재 표시 중인 진행률 초기화
    State->ResetStageProgress();

    // Stage A/B의 기존 도감 진행률 복원
    if (Instance)
    {
        switch (CurrentStage)
        {
        case EA7StageType::StageA:
            State->SetStageProgress(Instance->StageAProgress);
            break;

        case EA7StageType::StageB:
            State->SetStageProgress(Instance->StageBProgress);
            break;

        default:
            break;
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Reset"));
}

void AA7GameMode::UpdateStageProgress(float NewProgress)
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        return;
    }

    if (CurrentStage == EA7StageType::None ||
        CurrentStage == EA7StageType::Boss)
    {
        return;
    }

    // 잘못된 진행률 값 방지
    if (!FMath::IsFinite(NewProgress))
    {
        return;
    }

    const EA7GamePhase Phase = State->GetGamePhase();

    // Playing 또는 Cleared 상태에서만 진행률 갱신
    if (Phase != EA7GamePhase::Playing &&
        Phase != EA7GamePhase::Cleared)
    {
        return;
    }

    // 진행률을 0~100 범위로 제한
    const float ClampedProgress = FMath::Clamp(NewProgress, 0.0f, 100.0f);

    // 현재 스테이지에 맞는 GameInstance 진행률 기록
    float FinalProgress = 0.0f;

    switch (CurrentStage)
    {
    case EA7StageType::StageA:
        Instance->SetStageAProgress(ClampedProgress);
        FinalProgress = Instance->StageAProgress;
        break;

    case EA7StageType::StageB:
        Instance->SetStageBProgress(ClampedProgress);
        FinalProgress = Instance->StageBProgress;
        break;

    default:
        return;
    }

    // GameState에는 현재 스테이지 진행률만 표시
    State->SetStageProgress(FinalProgress);

    // 도감 80% 달성 시 스테이지 클리어
    if (Phase == EA7GamePhase::Playing && IsStageClearConditionMet())
    {
        ClearStage();
    }

    // 스킬 강화 가능 여부 확인
    CheckSkillUpgradeAvailability();
}

bool AA7GameMode::IsStageClearConditionMet() const
{
    const AA7GameState* State = GetA7GameState();

    return State && State->GetStageProgress() >= RequiredProgress;
}

bool AA7GameMode::IsSkillUpgradeConditionMet() const
{
    const AA7GameState* State = GetA7GameState();

    return State && State->GetStageProgress() >= SkillUpgradeRequiredProgress;
}

void AA7GameMode::CheckSkillUpgradeAvailability()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance || !IsSkillUpgradeConditionMet())
    {
        return;
    }

    switch (CurrentStage)
    {
    case EA7StageType::StageA:

        Instance->EnableStageASkillUpgrade();
        break;

    case EA7StageType::StageB:

        Instance->EnableStageBSkillUpgrade();
        break;

    default:
        break;
    }
}

bool AA7GameMode::CanEnterBossStage() const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    return Instance && Instance->IsBossUnlocked();
}

void AA7GameMode::StartBossStage()
{
    AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return;
    }

    if (CurrentStage != EA7StageType::Boss)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Not A Boss Stage"));
        return;
    }

    if (!CanEnterBossStage())
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Boss Stage Locked"));
        return;
    }

    // 이미 최종 보스를 클리어했다면 재시작 방지
    if (IsStageCompleted(EA7StageType::Boss))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Boss Stage Already Completed"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        return;
    }

    State->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp,Warning,TEXT("[A7] Boss Stage Started"));
}

void AA7GameMode::ClearBossStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        return;
    }

    if (CurrentStage != EA7StageType::Boss)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Not Boss Stage"));
        return;
    }

    if (State->GetGamePhase() != EA7GamePhase::Playing)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Boss Not Playing"));
        return;
    }

    if (!CanEnterBossStage())
    {
        return;
    }

    // 이미 최종 보스를 클리어했다면 중복 처리 방지
    if (Instance->IsGameCompleted())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Final Boss Already Completed"));
        return;
    }

    Instance->CompleteFinalBoss();

    if (Instance->IsGameCompleted())
    {
        State->SetGamePhase(EA7GamePhase::Cleared);

        UE_LOG(LogTemp,Warning,TEXT("[A7] Final Game Completed"));
    }
}

// 도감 진행률 전달
void AA7GameMode::ReceiveEncyclopediaProgress(float ProgressPercent)
{
    // 잘못된 진행률 값 방지
    if (!FMath::IsFinite(ProgressPercent))
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Invalid Encyclopedia Progress"));
        return;
    }

    if (CurrentStage == EA7StageType::None)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Encyclopedia Progress Ignored: No Stage"));
        return;
    }

    if (CurrentStage == EA7StageType::Boss)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Encyclopedia Progress Ignored: Boss Stage"));
        return;
    }

    UpdateStageProgress(ProgressPercent);
}

// 보스 처치 결과 전달
void AA7GameMode::ReceiveBossDefeated()
{
    ClearBossStage();
}

// 스테이지 클리어 여부 확인
bool AA7GameMode::IsStageCompleted(EA7StageType StageType) const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return false;
    }

    switch (StageType)
    {
    case EA7StageType::StageA:
        return Instance->bStageACleared;

    case EA7StageType::StageB:
        return Instance->bStageBCleared;

    case EA7StageType::Boss:
        return Instance->IsGameCompleted();

    default:
        return false;
    }
}

// 현재 스테이지 플레이 중인지 확인
bool AA7GameMode::IsStagePlaying() const
{
    const AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return false;
    }

    return State->GetGamePhase() == EA7GamePhase::Playing;
}

// 현재 도감 진행률 확인
float AA7GameMode::GetCurrentStageProgress() const
{
    const AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return 0.0f;
    }

    return State->GetStageProgress();
}

// 스테이지별 스킬 강화 가능 여부 확인
bool AA7GameMode::IsStageSkillUpgradeAvailable(EA7StageType StageType) const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return false;
    }

    switch (StageType)
    {
    case EA7StageType::StageA:
        return Instance->IsStageASkillUpgradeAvailable();

    case EA7StageType::StageB:
        return Instance->IsStageBSkillUpgradeAvailable();

    default:
        return false;
    }
}

// 게임 진행 상태 정보 한 번에 조회
FA7GameProgressInfo AA7GameMode::GetGameProgressInfo() const
{
    FA7GameProgressInfo Info;

    // 현재 스테이지 정보
    Info.CurrentStage = CurrentStage;

    // GameState 정보
    const AA7GameState* State = GetA7GameState();

    if (State)
    {
        Info.StageProgress = State->GetStageProgress();
        Info.bIsPlaying =
            State->GetGamePhase() == EA7GamePhase::Playing;
    }

    // GameInstance 정보
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (Instance)
    {
        Info.bStageACleared = Instance->bStageACleared;
        Info.bStageBCleared = Instance->bStageBCleared;

        Info.bBossUnlocked = Instance->IsBossUnlocked();
        Info.bGameCompleted = Instance->IsGameCompleted();

        Info.bStageASkillUpgradeAvailable =
            Instance->IsStageASkillUpgradeAvailable();

        Info.bStageBSkillUpgradeAvailable =
            Instance->IsStageBSkillUpgradeAvailable();
    }

    return Info;
}

// 플레이어 리스폰 가능 여부 확인
bool AA7GameMode::CanPlayerRespawn(AController* PlayerController) const
{
    if (!IsValid(PlayerController))
    {
        return false;
    }

    if (bRespawnRequested)
    {
        return false;
    }

    if (!IsStagePlaying())
    {
        return false;
    }

    const UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance || Instance->IsGameCompleted())
    {
        return false;
    }

    return true;
}

// 플레이어 리스폰 요청
bool AA7GameMode::RequestPlayerRespawn(AController* PlayerController)
{
    // 리스폰 가능한 상태인지 확인
    if (!CanPlayerRespawn(PlayerController))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Respawn Request Rejected"));

        return false;
    }

    // 중복 요청 방지
    bRespawnRequested = true;

    // 요청한 Controller 기록
    PendingRespawnController = PlayerController;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Accepted"));

    // 실제 캐릭터 부활은 팀원 시스템 연동 후 구현
    return true;
}

// 플레이어 리스폰 완료 처리
void AA7GameMode::FinishPlayerRespawn(AController* PlayerController)
{
    if (!bRespawnRequested)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] No Respawn Request To Finish"));
        return;
    }

    if (!IsValid(PlayerController) ||
        PendingRespawnController.Get() != PlayerController)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Finish Controller Mismatch"));
        return;
    }

    // 리스폰 요청 상태 초기화
    bRespawnRequested = false;
    PendingRespawnController = nullptr;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Finished"));
}

// 플레이어 리스폰 요청 취소
void AA7GameMode::CancelPlayerRespawn(AController* PlayerController)
{
    if (!bRespawnRequested)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] No Respawn Request To Cancel"));
        return;
    }

    if (!IsValid(PlayerController) ||
        PendingRespawnController.Get() != PlayerController)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Cancel Controller Mismatch"));
        return;
    }

    // 리스폰 요청 상태 초기화
    bRespawnRequested = false;
    PendingRespawnController = nullptr;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Cancelled"));
}