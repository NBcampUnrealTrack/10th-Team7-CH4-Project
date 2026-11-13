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

    // 저장된 위치와 방향으로 플레이어 복원
    UFUNCTION(BlueprintCallable, Category = "A7|Save|Player")
    bool RestoreSavedPlayerTransform();

    // 저장된 게임 이어하기
    // 저장 데이터를 읽고 저장된 레벨로 이동하는 기능
    UFUNCTION(BlueprintCallable, Category = "A7|Save")
    bool ContinueSavedGame();

    // 이어하기로 레벨을 연 뒤 위치 복원이 필요한지 확인
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    bool bPendingContinueRestore = false;

    // 사망 후 성소에 도착하면 자동 저장해야 하는지 확인
    UPROPERTY(BlueprintReadOnly, Category = "A7|Respawn")
    bool bPendingSanctuaryAutoSave = false;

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

   // Stage A 스킬 강화 획득 여부
   // 실제 스킬 능력치 적용 여부와는 별개의 기록
    UPROPERTY(BlueprintReadOnly, Category = "A7|Skill")
    bool bStageASkillUpgradeAcquired = false;

    // Stage B 스킬 강화 획득 여부
    UPROPERTY(BlueprintReadOnly, Category = "A7|Skill")
    bool bStageBSkillUpgradeAcquired = false;

    // Stage A 스킬 강화 획득 처리
    // 강화 가능 상태이고 아직 획득하지 않았다면 true 반환
    UFUNCTION(BlueprintCallable, Category = "A7|Skill")
    bool AcquireStageASkillUpgrade();

    // Stage B 스킬 강화 획득 처리
    // 강화 가능 상태이고 아직 획득하지 않았다면 true 반환
    UFUNCTION(BlueprintCallable, Category = "A7|Skill")
    bool AcquireStageBSkillUpgrade();

    // Stage A 스킬 강화 획득 여부 조회
    UFUNCTION(BlueprintPure, Category = "A7|Skill")
    bool IsStageASkillUpgradeAcquired() const;

    // Stage B 스킬 강화 획득 여부 조회
    UFUNCTION(BlueprintPure, Category = "A7|Skill")
    bool IsStageBSkillUpgradeAcquired() const;

    // 도감 컴포넌트의 현재 데이터를 GameInstance에 전달
    UFUNCTION(BlueprintCallable, Category = "A7|FieldGuide|Save")
    void CaptureFieldGuideData(
        class UA7FieldGuideComponent* FieldGuideComponent
    );

    // GameInstance에 보관된 도감 데이터를 컴포넌트로 복원
    UFUNCTION(BlueprintCallable, Category = "A7|FieldGuide|Save")
    void ApplyFieldGuideData(
        class UA7FieldGuideComponent* FieldGuideComponent
    );

    // 새로 등록된 도감 ID를 GameInstance에 누적 보관
    UFUNCTION(BlueprintCallable, Category = "A7|FieldGuide|Save")
    void RememberGuideEntry(FName EntryID);

    // 몬스터의 최신 누적 처치 횟수를 보관
    UFUNCTION(BlueprintCallable, Category = "A7|FieldGuide|Save")
    void RememberMonsterKillCount(FName EntryID, int32 KillCount);

    // 저장 대상으로 보관 중인 도감 등록 ID
    UPROPERTY(BlueprintReadOnly, Category = "A7|FieldGuide|Save")
    TArray<FName> SavedGuideEntries;

    // 저장 대상으로 보관 중인 몬스터 처치 기록
    UPROPERTY(BlueprintReadOnly, Category = "A7|FieldGuide|Save")
    TMap<FName, int32> SavedMonsterKillCounts;

    // 저장된 플레이어 위치가 있는지
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    bool bHasSavedPlayerTransform = false;

    // 저장된 레벨 이름
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    FString SavedLevelName;

    // 저장된 플레이어 위치
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    FVector SavedPlayerLocation = FVector::ZeroVector;

    // 저장된 플레이어 방향
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    FRotator SavedPlayerRotation = FRotator::ZeroRotator;

    // 저장된 카메라 방향
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    FRotator SavedControlRotation = FRotator::ZeroRotator;

private:

    // 저장 슬롯 이름
    FString SaveSlotName = TEXT("Project7_ContinueTest");

    // 저장 사용자 번호
    int32 SaveUserIndex = 0;
};
