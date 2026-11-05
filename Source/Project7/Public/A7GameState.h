// A7GameState.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "A7GameState.generated.h"

// 게임 진행 상태
UENUM(BlueprintType)
enum class EA7GamePhase : uint8
{
    Waiting UMETA(DisplayName = "Waiting"),
    Playing UMETA(DisplayName = "Playing"),
    Cleared UMETA(DisplayName = "Cleared")
};

// 게임 상태가 변경되었을 때 실행되는 이벤트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FA7GamePhaseChanged,
    EA7GamePhase,
    NewPhase
);

// 도감 진행률 변경 이벤트
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FA7StageProgressChanged,
    float,
    NewProgress
);


/**
 * 
 */
UCLASS()
class PROJECT7_API AA7GameState : public AGameStateBase
{
	GENERATED_BODY()
	
public:

    // 현재 게임 상태
    UPROPERTY(BlueprintReadOnly,Category = "A7|GameLoop")
    EA7GamePhase CurrentPhase = EA7GamePhase::Waiting;

    // 현재 스테이지 진행률 (0~100)
    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    float StageProgress = 0.0f;

    // 게임 상태 변경 이벤트
    UPROPERTY(BlueprintAssignable,Category = "A7|Events")
    FA7GamePhaseChanged OnGamePhaseChanged;

    // 진행률 변경 이벤트
    UPROPERTY(BlueprintAssignable, Category = "A7|Events")
    FA7StageProgressChanged OnStageProgressChanged;

    // 게임 상태 변경 함수
    UFUNCTION(BlueprintCallable,Category = "A7|GameLoop")
    void SetGamePhase(EA7GamePhase NewPhase);

    // 현재 게임 상태 가져오기
    UFUNCTION(BlueprintPure,Category = "A7|GameLoop")
    EA7GamePhase GetGamePhase() const;

    // 게임 상태 초기화
    UFUNCTION(BlueprintCallable,Category = "A7|GameLoop")
    void ResetGamePhase();

    // 진행률 변경
    UFUNCTION(BlueprintCallable, Category = "A7|Progress")
    void SetStageProgress(float NewProgress);

    // 진행률 가져오기
    UFUNCTION(BlueprintPure, Category = "A7|Progress")
    float GetStageProgress() const;

    // 진행률 초기화
    UFUNCTION(BlueprintCallable, Category = "A7|Progress")
    void ResetStageProgress();
};
