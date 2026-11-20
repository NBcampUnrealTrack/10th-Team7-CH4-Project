// A7GameInstance.h

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "A7GameInstance.generated.h"

UENUM(BlueprintType)
enum class EA7PotionRestoreReason : uint8
{
    None UMETA(DisplayName = "None"),
    NewGame UMETA(DisplayName = "New Game"),
    ContinueGame UMETA(DisplayName = "Continue Game"),
    SanctuaryRespawn UMETA(DisplayName = "Sanctuary Respawn"),
    LevelTravel UMETA(DisplayName = "Level Travel")
};

class APawn;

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

    // 저장된 현재 체력을 플레이어에게 적용
    UFUNCTION(BlueprintCallable, Category = "A7|Save|Health")
    bool RestoreSavedPlayerHealth();

    // 현재 플레이어에게 저장된 체력을 적용해야 하는지
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Health")
    bool bPendingHealthRestore = false;

    // 저장된 체력 정보
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Health")
    bool bHasSavedHealth = false;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Health")
    float SavedCurrentHP = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Health")
    float SavedMaxHP = 0.0f;

    // 저장된 게임 이어하기
    // 저장 데이터를 읽고 저장된 레벨로 이동하는 기능
    UFUNCTION(BlueprintCallable, Category = "A7|Save")
    bool ContinueSavedGame();

    // 이어하기로 레벨을 연 뒤 위치 복원이 필요한지 확인
    UPROPERTY(BlueprintReadOnly, Category = "A7|Save|Player")
    bool bPendingContinueRestore = false;

    // 이어하기로 불러온 몬스터 상태를 적용해야 하는지
    UPROPERTY(BlueprintReadOnly, Category = "A7|Monster|Save")
    bool bPendingMonsterRestore = false;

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

    // 스테이지 이름과 몬스터 ID를 조합하여
    // 스테이지별 고유 몬스터 ID 생성
    UFUNCTION(BlueprintPure, Category = "A7|Monster|Save")
    FName MakeStageMonsterID(
        FName StageID,
        FName MonsterID
    ) const;

    // 현재 스테이지에서 죽은 몬스터 ID 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Monster|Save")
    void RememberDeadMonster(FName MonsterID);

    // 현재 스테이지에서 해당 몬스터가 죽었는지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Monster|Save")
    bool IsMonsterDead(FName MonsterID) const;

    // 현재 스테이지의 사망 기록 초기화
    // 일반적인 스테이지 재입장에 사용
    UFUNCTION(BlueprintCallable, Category = "A7|Monster|Save")
    void ClearDeadMonsterRecords();

    // 성소에서 일반 포탈로 스테이지에 입장할 때 호출
    UFUNCTION(BlueprintCallable, Category = "A7|Monster|Travel")
    bool PrepareMonstersForNormalStageEntry();

    // 이어하기 몬스터 상태 복원이 완료되었을 때 호출
    UFUNCTION(BlueprintCallable, Category = "A7|Monster|Save")
    bool CompleteMonsterRestore();

    // 현재 플레이 중 죽은 몬스터 ID 목록
    UPROPERTY(BlueprintReadOnly, Category = "A7|Monster|Save")
    TArray<FName> CurrentDeadMonsterIDs;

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

    // 획득한 최대 포션 보유량 (0~6)
    UPROPERTY(BlueprintReadOnly, Category = "A7|Potion")
    int32 SavedPotionCapacity = 0;

    // 현재 남은 포션 개수
    UPROPERTY(BlueprintReadOnly, Category = "A7|Potion")
    int32 SavedPotionRemaining = 0;

    // 이미 개봉한 포션 상자 ID
    UPROPERTY(BlueprintReadOnly, Category = "A7|Potion")
    TArray<FName> OpenedPotionChestIDs;

    // 포션 개수 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    void SetPotionSaveData(int32 NewCapacity, int32 NewRemaining);

    // 플레이어의 현재 포션 정보를 GameInstance에 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    void CapturePotionData(class UPotionComponent* PotionComponent);

    // 개봉한 상자 ID 기록
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    void RememberOpenedPotionChest(FName ChestID);

    // 이미 개봉한 상자인지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    bool IsPotionChestOpened(FName ChestID) const;

    // 포션 상자 ID가 사용 가능한지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    bool IsValidPotionChestID(FName ChestID) const;

    // 포션 상자를 처음 개봉하는 경우에만 ID 등록
    // 최초 등록 성공: true
    // 잘못된 ID 또는 이미 등록된 상자: false
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    bool TryRegisterPotionChest(FName ChestID);

    // 포션 상자 ID가 허용된 6개 중 하나인지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    bool IsAllowedPotionChestID(FName ChestID) const;

    // GameInstance에 저장된 최대 포션 보유량
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    int32 GetSavedPotionCapacity() const;

    // GameInstance에 저장된 현재 포션 개수
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    int32 GetSavedPotionRemaining() const;

    // 저장된 포션 상자 개봉 개수
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    int32 GetOpenedPotionChestCount() const;

    // 포션 저장 및 복원 상태를 Output Log에 출력
    UFUNCTION(BlueprintCallable, Category = "A7|Potion|Debug")
    void PrintPotionSaveStatus() const;

    // 저장된 포션 상자 ID가 모두 허용된 ID인지 검사
    // 모든 ID가 정상이라면 true 반환
    UFUNCTION(BlueprintCallable, Category = "A7|Potion|Debug")
    bool ValidateSavedPotionChestIDs() const;

    // 현재 캐릭터에 저장된 포션 상태가 적용되었는지 확인
    UPROPERTY(Transient, BlueprintReadOnly, Category = "A7|Potion")
    bool bPotionStateRestoredToPlayer = false;

    // 포션 복원이 완료된 캐릭터를 기억
    // 캐릭터가 파괴되면 자동으로 유효하지 않게 됨
    TWeakObjectPtr<APawn> PotionRestoredPawn;

    // 현재 플레이어가 포션 복원이 완료된 캐릭터인지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    bool IsPotionStateRestoredForCurrentPlayer() const;

    // 현재 플레이어에게 저장된 포션 상태를 복원해야 하는지 확인
    UFUNCTION(BlueprintPure, Category = "A7|Potion")
    bool NeedsPotionRestoreForCurrentPlayer() const;

    // 실제 포션 복원 성공 후 완료 상태 기록
    // 복원 대기 상태가 아니면 실패
    bool MarkPotionRestoreCompleted();

    // 저장된 포션 데이터를 현재 플레이어에게 적용
    // 실제 복원에 성공한 경우에만 완료 상태 기록
    bool RestorePotionStateToCurrentPlayer();

    // 일반 레벨 이동 전 포션 상태 보존 및 복원 예약
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    bool PreparePotionForLevelTravel();

    // 일반 레벨 이동 취소 시 포션 복원 대기 상태 복구
    UFUNCTION(BlueprintCallable, Category = "A7|Potion")
    bool CancelPotionLevelTravel();

    // 저장된 포션 상태를 캐릭터에 적용해야 하는지 표시
    UPROPERTY(Transient, BlueprintReadOnly, Category = "A7|Potion")
    bool bPendingPotionRestore = false;

    // 포션 복원 요청이 발생한 이유
    UPROPERTY(BlueprintReadOnly, Category = "A7|Potion")
    EA7PotionRestoreReason PotionRestoreReason =
        EA7PotionRestoreReason::None;

    // 저장된 도감 ID를 기준으로 스탯 보너스 합계를 계산한다.
    // 실제 스탯을 변경하지 않고 계산 결과만 반환한다.
    bool CalculateSavedGuideStatBonuses(
        const class UA7FieldGuideComponent* FieldGuide,
        float& OutBonusMaxHP,
        float& OutBonusAttack,
        float& OutBonusDefense
    ) const;

    // 새로 생성된 플레이어에게 저장된 도감 보너스 복원
    // 성공 또는 이미 복원 완료: true
    // 필요한 컴포넌트가 없거나 안전하게 적용할 수 없으면 false
    bool RestoreSavedGuideStatBonuses();

private:
    // 저장 슬롯 이름
    FString SaveSlotName = TEXT("Project7_ContinueTest");

    // 저장 사용자 번호
    int32 SaveUserIndex = 0;
};
