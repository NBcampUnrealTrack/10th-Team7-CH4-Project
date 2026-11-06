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
    AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] GameState Not Found"));
        return;
    }

    if (CurrentStage == EA7StageType::None)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Current Stage Is None"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Already Cleared"));
        return;
    }

    State->SetGamePhase(EA7GamePhase::Playing);
    if (A7GameState->GetGamePhase() == EA7GamePhase::Cleared)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Already Cleared"));
        return;
    }

    A7GameState->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Started"));
}

void AA7GameMode::ClearStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    AA7GameState* A7GameState = GetA7GameState();
    UA7GameInstance* A7GameInstance = GetA7GameInstance();

    if (!A7GameState || !A7GameInstance)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] GameState or GameInstance Not Found"));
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
        UE_LOG(LogTemp,Warning,TEXT("[A7] Clear Progress Not Reached"));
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
        UE_LOG(LogTemp,Warning,TEXT("[A7] Invalid Stage"));
        return;
    }

    State->SetGamePhase(EA7GamePhase::Cleared);

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Cleared Successfully"));

    if (Instance->IsBossUnlocked())
    // Playing 상태에서만 클리어 가능
    if (A7GameState->GetGamePhase() != EA7GamePhase::Playing)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Stage Is Not Playing"));
        return;
    }

    // 스테이지별 클리어 기록
    switch (CurrentStage)
    {
    case EA7StageType::StageA:

        A7GameInstance->CompleteStageA();
        break;

    case EA7StageType::StageB:

        A7GameInstance->CompleteStageB();
        break;

    default:

        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Invalid Stage"));
        return;
    }

    // GameState 클리어 처리
    A7GameState->SetGamePhase(EA7GamePhase::Cleared);

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Cleared Successfully"));

    // 보스 해금 확인
    if (A7GameInstance->IsBossUnlocked())
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Boss Unlocked!"));
    }
}

void AA7GameMode::ResetStage()
{
    AA7GameState* State = GetA7GameState();

    if (!State)
    AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] GameState Not Found"));
        return;
    }

    State->ResetGamePhase();
    State->ResetStageProgress();
    A7GameState->ResetGamePhase();
    A7GameState->ResetStageProgress();

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Reset"));
}

void AA7GameMode::UpdateStageProgress(float NewProgress)
{
    AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return;
    }

    if (CurrentStage == EA7StageType::None || CurrentStage == EA7StageType::Boss)
    {
        return;
    }

    const EA7GamePhase Phase = State->GetGamePhase();

    // Playing 또는 Cleared 상태에서 진행률 갱신
    if (Phase != EA7GamePhase::Playing &&
        Phase != EA7GamePhase::Cleared)
    {
        return;
    }

    // 0~100 범위로 제한
    const float ClampedProgress = FMath::Clamp(
        NewProgress,
        0.0f,
        100.0f
    );

    // 기존 진행률보다 낮아지지 않도록 처리
    const float FinalProgress = FMath::Max(
        State->GetStageProgress(),
        ClampedProgress
    );

    State->SetStageProgress(FinalProgress);

    // 80% 도달 시 클리어
    if (Phase == EA7GamePhase::Playing && IsStageClearConditionMet())
    {
        ClearStage();
    }

    // 80% 도달 시 스킬 강화 가능 처리
    CheckSkillUpgradeAvailability();
    AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState Not Found"));
        return;
    }

    // Playing 상태에서만 진행률 업데이트
    if (A7GameState->GetGamePhase() != EA7GamePhase::Playing)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Cannot Update Progress: Not Playing"));
        return;
    }

    // 진행률 저장
    A7GameState->SetStageProgress(NewProgress);

    // 클리어 조건 충족 시 자동 클리어
    if (IsStageClearConditionMet())
    {
        ClearStage();
    }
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
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Not A Boss Stage"));
        return;
    }

    if (!CanEnterBossStage())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Boss Stage Locked"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        return;
    }

    State->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Boss Stage Started"));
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
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Cannot Clear: Not Boss Stage"));
        return;
    }

    if (State->GetGamePhase() != EA7GamePhase::Playing)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Cannot Clear: Boss Not Playing"));
        return;
    }

    if (!CanEnterBossStage())
    {
        return;
    }

    Instance->CompleteFinalBoss();

    if (Instance->IsGameCompleted())
    {
        State->SetGamePhase(EA7GamePhase::Cleared);

        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Final Game Completed"));
    }
    const AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        return false;
    }

    return A7GameState->GetStageProgress() >= RequiredProgress;
}