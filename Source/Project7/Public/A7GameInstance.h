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

    // 최종 보스 클리어 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Boss")
    void CompleteFinalBoss();

    // 게임 최종 완료 여부
    UFUNCTION(BlueprintPure, Category = "A7|Boss")
    bool IsGameCompleted() const;

    // 스킬 강화 가능 상태 설정
    UFUNCTION(BlueprintCallable, Category = "A7|Skill")
    void EnableStageASkillUpgrade();

    UFUNCTION(BlueprintCallable, Category = "A7|Skill")
    void EnableStageBSkillUpgrade();

    // 스킬 강화 가능 여부 조회
    UFUNCTION(BlueprintPure, Category = "A7|Skill")
    bool IsStageASkillUpgradeAvailable() const;

    UFUNCTION(BlueprintPure, Category = "A7|Skill")
    bool IsStageBSkillUpgradeAvailable() const;

    // 게임 저장
    UFUNCTION(BlueprintCallable, Category = "A7|Save")
    bool SaveGameData();

    // 게임 불러오기
    UFUNCTION(BlueprintCallable, Category = "A7|Save")
    bool LoadGameData();

    // 저장 파일 존재 여부
    UFUNCTION(BlueprintPure, Category = "A7|Save")
    bool DoesSaveExist() const;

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

    // 스킬 강화 가능 여부
    UPROPERTY(BlueprintReadOnly, Category = "A7|Skill")
    bool bStageASkillUpgradeAvailable = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Skill")
    bool bStageBSkillUpgradeAvailable = false;

    // Stage A 도감 진행률 (0~100)
    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    float StageAProgress = 0.0f;

    // Stage B 도감 진행률 (0~100)
    UPROPERTY(BlueprintReadOnly, Category = "A7|Progress")
    float StageBProgress = 0.0f;

    // Stage A 진행률 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Progress")
    void SetStageAProgress(float NewProgress);

    // Stage B 진행률 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Progress")
    void SetStageBProgress(float NewProgress);


private:

    // 저장 슬롯 이름
    FString SaveSlotName = TEXT("Project7_Save");

    // 저장 사용자 번호
    int32 SaveUserIndex = 0;
};
