// A7GameState.cpp


#include "A7GameState.h"

void AA7GameState::SetGamePhase(EA7GamePhase NewPhase)
{
    // 현재 상태와 같으면 중복 처리하지 않음
    if (CurrentPhase == NewPhase)
    {
        return;
    }

    // 게임 상태 변경
    CurrentPhase = NewPhase;

    // 로그 출력
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7] Game Phase Changed: %d"),
        static_cast<int32>(CurrentPhase)
    );

    // 게임 상태 변경 이벤트 실행
    OnGamePhaseChanged.Broadcast(CurrentPhase);
}

EA7GamePhase AA7GameState::GetGamePhase() const
{
    return CurrentPhase;
}

void AA7GameState::ResetGamePhase()
{
    SetGamePhase(EA7GamePhase::Waiting);
}
