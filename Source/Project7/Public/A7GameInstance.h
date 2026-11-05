// A7GameInstance.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "A7GameInstance.generated.h"

/**
 * 
 */
UCLASS()
class PROJECT7_API UA7GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:

    // 새 게임 시작
    UFUNCTION(BlueprintCallable, Category = "A7|Game")
    void StartNewGame();

    // A 스테이지 클리어
    UFUNCTION(BlueprintCallable, Category = "A7|Stage")
    void CompleteStageA();

    // B 스테이지 클리어
    UFUNCTION(BlueprintCallable, Category = "A7|Stage")
    void CompleteStageB();

    // 보스 스테이지 해금 여부
    UFUNCTION(BlueprintPure, Category = "A7|Boss")
    bool IsBossUnlocked() const;

    // 현재 진행 상황 출력
    UFUNCTION(BlueprintCallable, Category = "A7|Debug")
    void PrintGameProgress() const;

    // A 스테이지 클리어 기록
    UPROPERTY(BlueprintReadOnly, Category = "A7|Stage")
    bool bStageACleared = false;

    // B 스테이지 클리어 기록
    UPROPERTY(BlueprintReadOnly, Category = "A7|Stage")
    bool bStageBCleared = false;

    // 최종 보스 클리어 기록
    UPROPERTY(BlueprintReadOnly, Category = "A7|Boss")
    bool bFinalCleared = false;
};
