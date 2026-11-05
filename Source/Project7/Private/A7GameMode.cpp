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
    AA7GameState* A7GameState = GetA7GameState();
    UA7GameInstance* A7GameInstance = GetA7GameInstance();

    if (!A7GameState || !A7GameInstance)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] GameState or GameInstance Not Found"));
        return;
    }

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
    AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] GameState Not Found"));
        return;
    }

    A7GameState->ResetGamePhase();
    A7GameState->ResetStageProgress();

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage Reset"));
}

void AA7GameMode::UpdateStageProgress(float NewProgress)
{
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
    const AA7GameState* A7GameState = GetA7GameState();

    if (!A7GameState)
    {
        return false;
    }

    return A7GameState->GetStageProgress() >= RequiredProgress;
}