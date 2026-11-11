// A7GameInstance.cpp


#include "A7GameInstance.h"
#include "A7SaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "A7FieldGuideComponent.h"

void UA7GameInstance::StartNewGame()
{
    bStageACleared = false;
    bStageBCleared = false;
    bFinalCleared = false;

    bStageASkillUpgradeAvailable = false;
    bStageBSkillUpgradeAvailable = false;

    // 새 게임 시작 시 스킬 강화 획득 기록 초기화
    bStageASkillUpgradeAcquired = false;
    bStageBSkillUpgradeAcquired = false;

    // 새 게임 시작 시 도감 진행률 초기화
    StageAProgress = 0.0f;
    StageBProgress = 0.0f;

    SavedGuideEntries.Empty();
    SavedMonsterKillCounts.Empty();

    UE_LOG(LogTemp,Warning,TEXT("[A7] New Game Started"));

    PrintGameProgress();
}

void UA7GameInstance::CompleteStageA()
{
    if (bStageACleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Already Cleared"));

        return;
    }

    bStageACleared = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Cleared"));

    PrintGameProgress();
}

void UA7GameInstance::CompleteStageB()
{
    if (bStageBCleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Already Cleared"));

        return;
    }

    bStageBCleared = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Cleared"));

    PrintGameProgress();
}

bool UA7GameInstance::IsBossUnlocked() const
{
    return bStageACleared && bStageBCleared;
}

void UA7GameInstance::CompleteFinalBoss()
{
    if (bFinalCleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Final Boss Already Cleared"));
        return;
    }

    if (!IsBossUnlocked())
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear Boss: Stage A/B Not Cleared"));
        return;
    }

    bFinalCleared = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Final Boss Cleared! Game Completed"));

    PrintGameProgress();
}

bool UA7GameInstance::IsGameCompleted() const
{
    return bFinalCleared;
}

void UA7GameInstance::EnableStageASkillUpgrade()
{
    if (bStageASkillUpgradeAvailable)
    {
        return;
    }

    bStageASkillUpgradeAvailable = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Skill Upgrade Available"));
}

void UA7GameInstance::EnableStageBSkillUpgrade()
{
    if (bStageBSkillUpgradeAvailable)
    {
        return;
    }

    bStageBSkillUpgradeAvailable = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Skill Upgrade Available"));
}

bool UA7GameInstance::IsStageASkillUpgradeAvailable() const
{
    return bStageASkillUpgradeAvailable;
}

bool UA7GameInstance::IsStageBSkillUpgradeAvailable() const
{
    return bStageBSkillUpgradeAvailable;
}

// Stage A 도감 진행률 기록
void UA7GameInstance::SetStageAProgress(float NewProgress)
{
    // NaN, 무한대 등의 잘못된 값 방지
    if (!FMath::IsFinite(NewProgress))
    {
        return;
    }

    // 0~100 범위 제한
    const float ClampedProgress =
        FMath::Clamp(NewProgress, 0.0f, 100.0f);

    // 기존 진행률보다 낮아지지 않도록 처리
    const float FinalProgress =
        FMath::Max(StageAProgress, ClampedProgress);

    if (FMath::IsNearlyEqual(StageAProgress, FinalProgress))
    {
        return;
    }

    StageAProgress = FinalProgress;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Stage A Progress: %.1f%%"),
        StageAProgress);
}

    // Stage B 도감 진행률 기록
void UA7GameInstance::SetStageBProgress(float NewProgress)
{
    if (!FMath::IsFinite(NewProgress))
    {
        return;
    }

    const float ClampedProgress =
        FMath::Clamp(NewProgress, 0.0f, 100.0f);

    const float FinalProgress =
        FMath::Max(StageBProgress, ClampedProgress);

    if (FMath::IsNearlyEqual(StageBProgress, FinalProgress))
    {
        return;
    }

    StageBProgress = FinalProgress;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Stage B Progress: %.1f%%"),
        StageBProgress);
}


bool UA7GameInstance::SaveGameData()
{
    UA7SaveGame* SaveObject = Cast<UA7SaveGame>(
        UGameplayStatics::CreateSaveGameObject(
            UA7SaveGame::StaticClass()
        )
    );

    if (!SaveObject)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] Failed To Create SaveGame Object"));
        return false;
    }

    // 현재 GameInstance 값을 저장 객체에 복사
    SaveObject->bStageACleared = bStageACleared;
    SaveObject->bStageBCleared = bStageBCleared;
    SaveObject->bFinalCleared = bFinalCleared;

    SaveObject->bStageASkillUpgradeAvailable =
        bStageASkillUpgradeAvailable;

    SaveObject->bStageBSkillUpgradeAvailable =
        bStageBSkillUpgradeAvailable;

    // Stage A/B 진행률 저장
    SaveObject->StageAProgress = StageAProgress;
    SaveObject->StageBProgress = StageBProgress;

    // Stage A/B 스킬 강화 획득 기록 저장
    SaveObject->bStageASkillUpgradeAcquired =
        bStageASkillUpgradeAcquired;

    SaveObject->bStageBSkillUpgradeAcquired =
        bStageBSkillUpgradeAcquired;

    // 도감 등록 정보 저장
    SaveObject->RegisteredGuideEntries =
        SavedGuideEntries;

    // 몬스터 처치 기록 저장
    SaveObject->MonsterGuideKillCounts =
        SavedMonsterKillCounts;

    // 저장 파일에 기록
    const bool bSuccess =
        UGameplayStatics::SaveGameToSlot(
            SaveObject,
            SaveSlotName,
            SaveUserIndex
        );

    if (bSuccess)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Game Saved Successfully"));
    }
    else
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] Game Save Failed"));
    }

    return bSuccess;
}

// stage A 스킬 강화 획득 처리
bool UA7GameInstance::AcquireStageASkillUpgrade()
{
    // 도감 80% 조건을 달성하지 않았다면 획득 불가
    if (!bStageASkillUpgradeAvailable)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] Stage A Skill Upgrade Not Available"));
        return false;
    }

    // 이미 획득했다면 중복 획득 방지
    if (bStageASkillUpgradeAcquired)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Skill Upgrade Already Acquired"));
        return false;
    }

    // 강화 획득 기록
    bStageASkillUpgradeAcquired = true;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Stage A Skill Upgrade Acquired"));

    return true;
}

// Stage B 스킬 강화 획득 처리
bool UA7GameInstance::AcquireStageBSkillUpgrade()
{
    // 도감 80% 조건을 달성하지 않았다면 획득 불가
    if (!bStageBSkillUpgradeAvailable)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Skill Upgrade Not Available"));
        return false;
    }

    // 이미 획득했다면 중복 획득 방지
    if (bStageBSkillUpgradeAcquired)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Skill Upgrade Already Acquired"));
        return false;
    }

    // 강화 획득 기록
    bStageBSkillUpgradeAcquired = true;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Stage B Skill Upgrade Acquired"));

    return true;
}

// 스킬 강화 획득 여부 조회
bool UA7GameInstance::IsStageASkillUpgradeAcquired() const
{
    return bStageASkillUpgradeAcquired;
}

bool UA7GameInstance::IsStageBSkillUpgradeAcquired() const
{
    return bStageBSkillUpgradeAcquired;
}

bool UA7GameInstance::LoadGameData()
{
    // 저장 파일 존재 여부 확인
    if (!DoesSaveExist())
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] No Save File Found"));
        return false;
    }

    USaveGame* LoadedObject =
        UGameplayStatics::LoadGameFromSlot(
            SaveSlotName,
            SaveUserIndex
        );

    UA7SaveGame* SaveObject =
        Cast<UA7SaveGame>(LoadedObject);

    if (!SaveObject)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] Failed To Load SaveGame"));
        return false;
    }

    // 저장된 값을 GameInstance에 복원
    bStageACleared = SaveObject->bStageACleared;
    bStageBCleared = SaveObject->bStageBCleared;
    bFinalCleared = SaveObject->bFinalCleared;

    bStageASkillUpgradeAvailable =
        SaveObject->bStageASkillUpgradeAvailable;

    bStageBSkillUpgradeAvailable =
        SaveObject->bStageBSkillUpgradeAvailable;

    // Stage A/B 진행률 복원
    StageAProgress = FMath::Clamp(
        SaveObject->StageAProgress, 0.0f, 100.0f);

    StageBProgress = FMath::Clamp(
        SaveObject->StageBProgress, 0.0f, 100.0f);

    // Stage A/B 스킬 강화 획득 기록 복원
    bStageASkillUpgradeAcquired =
        SaveObject->bStageASkillUpgradeAcquired;

    bStageBSkillUpgradeAcquired =
        SaveObject->bStageBSkillUpgradeAcquired;

    // 도감 등록 정보 불러오기
    SavedGuideEntries =
        SaveObject->RegisteredGuideEntries;

    // 몬스터 처치 기록 불러오기
    SavedMonsterKillCounts =
        SaveObject->MonsterGuideKillCounts;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Game Loaded Successfully"));

    PrintGameProgress();

    return true;
}

bool UA7GameInstance::DoesSaveExist() const
{
    return UGameplayStatics::DoesSaveGameExist(
        SaveSlotName,
        SaveUserIndex
    );
}

void UA7GameInstance::PrintGameProgress() const
{
    const FString Message = FString::Printf(
        TEXT("Stage A: %s | Stage B: %s | Boss: %s"),
        bStageACleared ? TEXT("Clear") : TEXT("Not Clear"),
        bStageBCleared ? TEXT("Clear") : TEXT("Not Clear"),
        IsBossUnlocked() ? TEXT("Unlocked") : TEXT("Locked")
    );

    UE_LOG(LogTemp,Warning,TEXT("[A7] %s"),*Message);

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Upgrade A: %s | Upgrade B: %s"),
        bStageASkillUpgradeAvailable
        ? TEXT("Available") : TEXT("Locked"),
        bStageBSkillUpgradeAvailable
        ? TEXT("Available") : TEXT("Locked")
    );

    // Stage A/B 도감 진행률 출력
    UE_LOG(LogTemp, Warning,TEXT("[A7] Encyclopedia A: %.1f%% | B: %.1f%%"),
        StageAProgress,
        StageBProgress
    );


    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Green,
            Message
        );
    }
}

void UA7GameInstance::CaptureFieldGuideData(
    UA7FieldGuideComponent* FieldGuideComponent
)
{
    if (!IsValid(FieldGuideComponent))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] CaptureFieldGuideData: Invalid Component"));
        return;
    }

    SavedGuideEntries =
        FieldGuideComponent->GetRegisteredGuideEntries();

    SavedMonsterKillCounts =
        FieldGuideComponent->GetMonsterGuideKillCounts();

    UE_LOG(LogTemp, Log, TEXT("[A7] FieldGuide Data Captured"));
}

void UA7GameInstance::ApplyFieldGuideData(
    UA7FieldGuideComponent* FieldGuideComponent
)
{
    if (!IsValid(FieldGuideComponent))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] ApplyFieldGuideData: Invalid Component"));
        return;
    }

    FieldGuideComponent->RestoreGuideData(
        SavedGuideEntries,
        SavedMonsterKillCounts
    );

    UE_LOG(LogTemp, Log, TEXT("[A7] FieldGuide Data Applied"));
}

