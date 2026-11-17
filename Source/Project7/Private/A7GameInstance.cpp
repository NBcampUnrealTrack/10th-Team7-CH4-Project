// A7GameInstance.cpp


#include "A7GameInstance.h"
#include "A7SaveGame.h"
#include "A7GameMode.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "A7FieldGuideComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PotionComponent.h"
#include "PotionChest.h"
#include "PlayerHealthComponent.h"
#include "StatComponent.h"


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

    // 새 게임 시작 시 포션 기록 초기화
    SavedPotionCapacity = 0;
    SavedPotionRemaining = 0;
    OpenedPotionChestIDs.Empty();

    // 새 게임에서는 이전 체력 저장 정보를 사용하지 않음
    bHasSavedHealth = false;
    SavedCurrentHP = 0.0f;
    SavedMaxHP = 0.0f;
    bPendingHealthRestore = false;

    bPotionStateRestoredToPlayer = false;
    PotionRestoredPawn.Reset();
    bPendingPotionRestore = true;

    PotionRestoreReason = EA7PotionRestoreReason::NewGame;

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
    // 저장 직전 현재 플레이어의 포션 수량을 확인한다.
    // 복원 대기 중인 캐릭터의 초기값으로 저장 데이터를 덮어쓰지 않는다.

    if (UWorld* World = GetWorld())
    {
        if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
        {
            if (UPotionComponent* Potion =
                PlayerPawn->FindComponentByClass<UPotionComponent>())
            {
                if (!bPendingPotionRestore &&
                    !bPendingContinueRestore &&
                    !bPendingSanctuaryAutoSave)
                {
                    CapturePotionData(Potion);

                    UE_LOG(
                        LogTemp,
                        Warning,
                        TEXT("[A7 Potion] Save Captured Current Potion: %d / %d"),
                        Potion->GetRemaining(),
                        Potion->GetCapacity()
                    );
                }
                else
                {
                    UE_LOG(
                        LogTemp,
                        Warning,
                        TEXT("[A7 Potion] Save Capture Skipped: Restore Or Respawn Pending")
                    );
                }
            }
        }
    }

    // 저장 전 포션 상자 ID 검사
    // 잘못된 ID가 있어도 다른 게임 데이터 저장은 유지
    if (!ValidateSavedPotionChestIDs())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Saving With Invalid Chest IDs")
        );
    }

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

    // 포션 상태 저장
    SaveObject->SavedPotionCapacity =
        SavedPotionCapacity;

    SaveObject->SavedPotionRemaining =
        SavedPotionRemaining;

    // 개봉한 포션 상자 ID 저장
    SaveObject->OpenedPotionChestIDs =
        OpenedPotionChestIDs;

    // 플레이어 위치와 방향 저장
    UWorld* World = GetWorld();

    if (World)
    {
        APlayerController* PC =
            UGameplayStatics::GetPlayerController(World, 0);

        APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;

        if (IsValid(PlayerPawn))
        {
            // 플레이어의 현재 체력 저장
            if (UPlayerHealthComponent* Health =
                PlayerPawn->FindComponentByClass<UPlayerHealthComponent>())
            {
                SaveObject->SavedCurrentHP = Health->GetCurrentHP();
                SaveObject->SavedMaxHP = Health->GetMaxHP();
                SaveObject->bHasSavedHealth = true;

                UE_LOG(LogTemp, Warning,
                    TEXT("[A7 Health] Saved: %.1f / %.1f"),
                    SaveObject->SavedCurrentHP,
                    SaveObject->SavedMaxHP);
            }
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("[A7 Health] Health Component Not Found"));
            }

            SaveObject->SavedLevelName =
                UGameplayStatics::GetCurrentLevelName(World, true);

            SaveObject->SavedPlayerLocation =
                PlayerPawn->GetActorLocation();

            SaveObject->SavedPlayerRotation =
                PlayerPawn->GetActorRotation();

            SaveObject->SavedControlRotation =
                PC->GetControlRotation();

            SaveObject->bHasSavedPlayerTransform = true;

            // GameInstance에도 동일한 정보 보관
            SavedLevelName = SaveObject->SavedLevelName;
            SavedPlayerLocation = SaveObject->SavedPlayerLocation;
            SavedPlayerRotation = SaveObject->SavedPlayerRotation;
            SavedControlRotation = SaveObject->SavedControlRotation;
            bHasSavedPlayerTransform = true;

            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[A7] Player Position Saved: %s / %s"),
                *SavedLevelName,
                *SavedPlayerLocation.ToString()
            );
        }
        else
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[A7] Player Pawn Not Found - Position Not Saved")
            );
        }
    }

        // 플레이어 위치를 확보하지 못했다면 저장하지 않음
        // 기존 저장 파일이 잘못된 위치 정보로 덮어써지는 것을 방지
        if (!SaveObject->bHasSavedPlayerTransform ||
            SaveObject->SavedLevelName.IsEmpty())
        {
            UE_LOG(LogTemp, Error,
                TEXT("[A7] Save Failed: Valid Player Transform Not Found"));

            return false;
        }

   // 성공적으로 저장할 데이터의 체력 상태를 GameInstance에도 보관
   bHasSavedHealth = SaveObject->bHasSavedHealth;
   SavedCurrentHP = SaveObject->SavedCurrentHP;
   SavedMaxHP = SaveObject->SavedMaxHP;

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
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] No Save File Found")
        );
        return false;
    }

    // 저장 파일 불러오기
    USaveGame* LoadedObject =
        UGameplayStatics::LoadGameFromSlot(
            SaveSlotName,
            SaveUserIndex
        );

    UA7SaveGame* SaveObject =
        Cast<UA7SaveGame>(LoadedObject);

    if (!SaveObject)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7] Failed To Load SaveGame")
        );
        return false;
    }

    // 기존 게임 진행 상태 복원
    bStageACleared = SaveObject->bStageACleared;
    bStageBCleared = SaveObject->bStageBCleared;
    bFinalCleared = SaveObject->bFinalCleared;

    bStageASkillUpgradeAvailable =
        SaveObject->bStageASkillUpgradeAvailable;

    bStageBSkillUpgradeAvailable =
        SaveObject->bStageBSkillUpgradeAvailable;

    StageAProgress = FMath::Clamp(
        SaveObject->StageAProgress,
        0.0f,
        100.0f
    );

    StageBProgress = FMath::Clamp(
        SaveObject->StageBProgress,
        0.0f,
        100.0f
    );

    bStageASkillUpgradeAcquired =
        SaveObject->bStageASkillUpgradeAcquired;

    bStageBSkillUpgradeAcquired =
        SaveObject->bStageBSkillUpgradeAcquired;

    // 도감 등록 기록 불러오기
    SavedGuideEntries =
        SaveObject->RegisteredGuideEntries;

    // 몬스터 처치 기록 불러오기
    SavedMonsterKillCounts =
        SaveObject->MonsterGuideKillCounts;

    // 저장된 포션 개수 복원
    SetPotionSaveData(
        SaveObject->SavedPotionCapacity,
        SaveObject->SavedPotionRemaining
    );

    // 저장 데이터는 읽었지만// 저장된 포션 데이터를 실제 캐릭터에 적용해야 함
    bPendingPotionRestore = true;

    PotionRestoreReason = EA7PotionRestoreReason::ContinueGame;

    // 실제 캐릭터에는 아직 복원되지 않은 상태
    bPotionStateRestoredToPlayer = false;

    PotionRestoredPawn.Reset();

    // 개봉한 포션 상자 기록 복원
    OpenedPotionChestIDs =
        SaveObject->OpenedPotionChestIDs;

    // 저장된 체력 데이터 불러오기
    bHasSavedHealth = SaveObject->bHasSavedHealth;
    SavedCurrentHP = SaveObject->SavedCurrentHP;
    SavedMaxHP = SaveObject->SavedMaxHP;

    // 체력 정보가 있는 저장 파일에서만 복원 예약
    bPendingHealthRestore = bHasSavedHealth;

    // 현재 레벨에 존재하는 모든 포션 상자 상태 갱신
    if (UWorld* CurrentWorld = GetWorld())
    {
        for (TActorIterator<APotionChest> It(CurrentWorld); It; ++It)
        {
            APotionChest* Chest = *It;

            if (IsValid(Chest))
            {
                Chest->RefreshChestFromSave();
            }
        }
    }

    // 불러온 포션 상자 ID 검사
    // 검사 실패 시에도 저장 데이터는 변경하지 않음
    if (!ValidateSavedPotionChestIDs())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Loaded Chest IDs Contain Invalid Data")
        );
    }

    // 저장된 플레이어 위치 정보 불러오기
    bHasSavedPlayerTransform =
        SaveObject->bHasSavedPlayerTransform;

    SavedLevelName =
        SaveObject->SavedLevelName;

    SavedPlayerLocation =
        SaveObject->SavedPlayerLocation;

    SavedPlayerRotation =
        SaveObject->SavedPlayerRotation;

    SavedControlRotation =
        SaveObject->SavedControlRotation;

    // 저장된 위치 정보 확인용 로그
    if (bHasSavedPlayerTransform)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] Saved Player Position Loaded: %s / %s"),
            *SavedLevelName,
            *SavedPlayerLocation.ToString()
        );
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] No Saved Player Position")
        );
    }

    // 현재 월드의 도감 컴포넌트에 복원
    UWorld* World = GetWorld();

    if (World)
    {
        int32 RestoredComponentCount = 0;

        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* Actor = *It;

            if (!IsValid(Actor))
            {
                continue;
            }

            TArray<UA7FieldGuideComponent*> Components;
            Actor->GetComponents<UA7FieldGuideComponent>(
                Components
            );

            for (UA7FieldGuideComponent* Component : Components)
            {
                if (!IsValid(Component))
                {
                    continue;
                }

                ApplyFieldGuideData(Component);
                ++RestoredComponentCount;
            }
        }

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[A7] Restored %d FieldGuide Components"),
            RestoredComponentCount
        );
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7] Game Loaded Successfully")
    );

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

void UA7GameInstance::CaptureFieldGuideData(UA7FieldGuideComponent* FieldGuideComponent)
{
    if (!IsValid(FieldGuideComponent))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] CaptureFieldGuideData: Invalid Component")
        );
        return;
    }

    // 현재 컴포넌트에 등록된 ID를 기존 기록에 누적
    const TArray<FName> CurrentEntries =
        FieldGuideComponent->GetRegisteredGuideEntries();

    for (const FName& EntryID : CurrentEntries)
    {
        if (EntryID.IsNone())
        {
            continue;
        }

        // 도감 저장 기록만 누적한다.
        // 실제 스탯 보너스 지급 기록은 변경하지 않는다.
        SavedGuideEntries.AddUnique(EntryID);
    }

    for (const FName& EntryID : CurrentEntries)
    {
        RememberGuideEntry(EntryID);
    }

    // 몬스터 처치 기록도 기존 횟수와 비교해 병합
    const TMap<FName, int32> CurrentKillCounts =
        FieldGuideComponent->GetMonsterGuideKillCounts();

    for (const TPair<FName, int32>& Pair : CurrentKillCounts)
    {
        RememberMonsterKillCount(
            Pair.Key,
            Pair.Value
        );
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[A7] FieldGuide Data Merged: %d Entries, %d Monsters"),
        SavedGuideEntries.Num(),
        SavedMonsterKillCounts.Num()
    );
}

void UA7GameInstance::ApplyFieldGuideData(UA7FieldGuideComponent* FieldGuideComponent)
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

void UA7GameInstance::RememberGuideEntry(FName EntryID)
{
    if (EntryID.IsNone())
    {
        return;
    }

    // 현재 플레이어 확인
    UWorld* World = GetWorld();

    APawn* CurrentPawn = World
        ? UGameplayStatics::GetPlayerPawn(World, 0)
        : nullptr;

    // 새로운 플레이어가 생성되었다면
    // 이전 플레이어의 보너스 추적 기록 초기화
    if (IsValid(CurrentPawn) &&
        GuideBonusTrackedPawn.Get() != CurrentPawn)
    {
        GuideBonusTrackedPawn = CurrentPawn;
        GuideBonusAppliedEntryIDs.Empty();
    }

    // 기존 도감 등록 기록은 그대로 유지
    SavedGuideEntries.AddUnique(EntryID);

    // 실제 플레이어의 도감 컴포넌트 확인
    if (IsValid(CurrentPawn))
    {
        UA7FieldGuideComponent* FieldGuide =
            CurrentPawn->FindComponentByClass<UA7FieldGuideComponent>();

        if (IsValid(FieldGuide))
        {
            FA7GuideEntry Entry;

            // 실제 도감에 존재하는 항목인지 확인
            if (FieldGuide->GetGuideEntry(EntryID, Entry))
            {
                // 몬스터는 스탯 보너스를 지급하지 않음
                if (Entry.Category != EA7GuideCategory::Monster)
                {
                    // 현재 플레이어의 도감에 등록되어 있는지 확인
                    if (FieldGuide->IsEntryRegistered(EntryID))
                    {
                        // 이미 지급된 도감 ID로 기록
                        GuideBonusAppliedEntryIDs.Add(EntryID);
                    }
                }
            }
        }
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[A7] Guide Entry Remembered: %s"),
        *EntryID.ToString()
    );
}

void UA7GameInstance::RememberMonsterKillCount(FName EntryID,int32 KillCount)
{
    if (EntryID.IsNone() || KillCount <= 0)
    {
        return;
    }

    // 몬스터 최초 처치 기록도 도감 등록 목록에 포함
    RememberGuideEntry(EntryID);

    // 기존에 기록된 횟수보다 낮아지지 않도록 처리
    int32& SavedCount =
        SavedMonsterKillCounts.FindOrAdd(EntryID);

    SavedCount = FMath::Max(SavedCount, KillCount);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[A7] Monster Kill Remembered: %s / %d"),
        *EntryID.ToString(),
        SavedCount
    );
}

bool UA7GameInstance::RestoreSavedPlayerTransform()
{
    // 저장된 위치 정보가 없으면 복원하지 않음
    if (!bHasSavedPlayerTransform)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] No Saved Player Transform"));

        return false;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 현재 레벨이 저장된 레벨과 같은지 확인
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(World, true);

    if (CurrentLevelName != SavedLevelName)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Saved Level Mismatch: Current=%s, Saved=%s"),
            *CurrentLevelName,
            *SavedLevelName);

        return false;
    }

    // 플레이어 컨트롤러 가져오기
    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    if (!IsValid(PC))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] PlayerController Not Found"));

        return false;
    }

    // 현재 조종 중인 Pawn 가져오기
    APawn* PlayerPawn = PC->GetPawn();

    if (!IsValid(PlayerPawn))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Player Pawn Not Found"));

        return false;
    }

    // 플레이어 위치와 방향 복원
    const bool bMoved = PlayerPawn->SetActorLocationAndRotation(
        SavedPlayerLocation,
        SavedPlayerRotation,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );

    if (!bMoved)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Player Transform Restore Failed"));

        return false;
    }

    // 카메라 시점 방향 복원
    PC->SetControlRotation(SavedControlRotation);

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Player Transform Restored: %s / %s"),
        *SavedLevelName,
        *SavedPlayerLocation.ToString());

    return true;
}

bool UA7GameInstance::ContinueSavedGame()
{
    // 저장 파일이 있는지 확인
    if (!DoesSaveExist())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Continue Failed: No Save Data"));

        return false;
    }

    // 저장 데이터 불러오기
    if (!LoadGameData())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7] Continue Failed: LoadGameData Failed")
        );

        return false;
    }

    // 저장된 플레이어 위치가 있는지 확인
    if (!bHasSavedPlayerTransform || SavedLevelName.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Continue Failed: No Saved Player Location"));

        return false;
    }

    // 현재 월드 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Continue Failed: World Not Found"));

        return false;
    }

    // 저장된 맵 이름 확인
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(World, true);

    // 이어하기 위치 복원을 예약
    bPendingContinueRestore = true;

    // 이미 저장된 맵에 있다면 이동하지 않음
    if (CurrentLevelName == SavedLevelName)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] Continue: Already In Saved Level")
        );

        // 1. 먼저 저장된 포션 상태를 복원한다.
        // 포션 복원에 실패하면 플레이어 위치를 이동하지 않는다.
        if (!RestorePotionStateToCurrentPlayer())
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[A7 Potion] Same Level Continue Failed: Potion Restore Failed")
            );

            // 포션 복원에 실패했으므로 자동 재시도 시작
            AA7GameMode* A7Mode = Cast<AA7GameMode>(
                UGameplayStatics::GetGameMode(World)
            );

            if (IsValid(A7Mode))
            {
                A7Mode->StartPendingContinueRestore();
            }
            else
            {
                UE_LOG(
                    LogTemp,
                    Error,
                    TEXT("[A7] Continue Retry Failed: A7GameMode Not Found")
                );
            }

            // 포션과 위치 복원 대기 상태 유지
            return false;
        }

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Same Level Continue: Potion Restore Completed")
        );

        // 체력 복원이 완료된 뒤 위치를 복원한다.
        if (!RestoreSavedPlayerHealth())
        {
            UE_LOG(LogTemp, Warning, TEXT("[A7 Health] Same Level Restore Waiting"));

            AA7GameMode* A7Mode = Cast<AA7GameMode>(
                UGameplayStatics::GetGameMode(World));

            if (IsValid(A7Mode))
            {
                A7Mode->StartPendingContinueRestore();
            }

            return false;
        }

        // 2. 포션 복원이 성공한 경우에만
        // 저장된 위치와 방향을 복원한다.
        if (!RestoreSavedPlayerTransform())
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[A7] Same Level Continue Failed: Transform Restore Failed")
            );

            // 위치 복원 실패 시 자동 재시도 시작
            AA7GameMode* A7Mode = Cast<AA7GameMode>(
                UGameplayStatics::GetGameMode(World)
            );

            if (IsValid(A7Mode))
            {
                A7Mode->StartPendingContinueRestore();
            }
            else
            {
                UE_LOG(
                    LogTemp,
                    Error,
                    TEXT("[A7] Continue Retry Failed: A7GameMode Not Found")
                );
            }

            // 이어하기 위치 복원 대기 상태 유지
            return false;
        }

        // 3. 포션과 위치 복원이 모두 성공했을 때만
        // 이어하기 위치 복원 대기 상태를 해제한다.
        bPendingContinueRestore = false;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] Continue: Same Level Restore Completed")
        );

        return true;
    }

    // 저장된 맵으로 이동
    UE_LOG(LogTemp, Warning, TEXT("[A7] Continue: Opening Level %s"),
        *SavedLevelName);

    UGameplayStatics::OpenLevel(
        World,
        FName(*SavedLevelName)
    );

    return true;
}

void UA7GameInstance::SetPotionSaveData(int32 NewCapacity, int32 NewRemaining)
{
    SavedPotionCapacity = FMath::Clamp(NewCapacity, 0, 6);

    SavedPotionRemaining = FMath::Clamp(
        NewRemaining, 0, SavedPotionCapacity);

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Potion Data Updated: %d / %d"),
        SavedPotionRemaining,
        SavedPotionCapacity);
}

void UA7GameInstance::RememberOpenedPotionChest(FName ChestID)
{
    if (ChestID.IsNone())
    {
        return;
    }

    OpenedPotionChestIDs.AddUnique(ChestID);

    UE_LOG(LogTemp, Warning, TEXT("[A7] Potion Chest Remembered: %s"),
        *ChestID.ToString());
}

bool UA7GameInstance::IsPotionChestOpened(FName ChestID) const
{
    return !ChestID.IsNone()
        && OpenedPotionChestIDs.Contains(ChestID);
}

bool UA7GameInstance::IsValidPotionChestID(FName ChestID) const
{
    if (ChestID.IsNone())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Invalid Chest ID: None")
        );

        return false;
    }

    return true;
}

void UA7GameInstance::CapturePotionData(UPotionComponent* PotionComponent)
{
    if (!IsValid(PotionComponent))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] CapturePotionData: Invalid PotionComponent")
        );

        return;
    }

    SetPotionSaveData(
        PotionComponent->GetCapacity(),
        PotionComponent->GetRemaining()
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7] Potion Data Captured: %d / %d"),
        SavedPotionRemaining,
        SavedPotionCapacity
    );
}

int32 UA7GameInstance::GetSavedPotionCapacity() const
{
    return SavedPotionCapacity;
}

int32 UA7GameInstance::GetSavedPotionRemaining() const
{
    return SavedPotionRemaining;
}

int32 UA7GameInstance::GetOpenedPotionChestCount() const
{
    return OpenedPotionChestIDs.Num();
}

bool UA7GameInstance::IsPotionStateRestoredForCurrentPlayer() const
{
    if (!bPotionStateRestoredToPlayer)
    {
        return false;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    APawn* CurrentPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    return IsValid(CurrentPawn)
        && PotionRestoredPawn.Get() == CurrentPawn;
}

bool UA7GameInstance::NeedsPotionRestoreForCurrentPlayer() const
{
    // 1. 저장된 포션 복원이 예약되어 있는지 확인
    if (!bPendingPotionRestore)
    {
        return false;
    }

    // 2. 월드가 존재하는지 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 3. 현재 플레이어 캐릭터가 존재하는지 확인
    APawn* CurrentPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(CurrentPawn))
    {
        return false;
    }

    // 4. 포션 컴포넌트가 있는지 확인
    UPotionComponent* Potion =
        CurrentPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        return false;
    }

    // 5. 현재 캐릭터에 이미 복원이 완료되었는지 확인
    if (IsPotionStateRestoredForCurrentPlayer())
    {
        return false;
    }

    // 복원이 예약되어 있고 캐릭터도 준비되었으므로
    // 실제 포션 복원이 필요한 상태
    return true;
}

bool UA7GameInstance::MarkPotionRestoreCompleted()
{
    // 1. 실제 복원을 진행할 수 있는 상태인지 확인
    if (!NeedsPotionRestoreForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Restore Completion Rejected: Not Ready")
        );

        return false;
    }

    // 2. 현재 플레이어 캐릭터 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    APawn* CurrentPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(CurrentPawn))
    {
        return false;
    }

    // 3. 복원 완료된 캐릭터 기록
    PotionRestoredPawn = CurrentPawn;

    // 4. 복원 완료 상태 변경
    bPotionStateRestoredToPlayer = true;
    bPendingPotionRestore = false;

    // 사망 후 성소 복귀는 포션 충전과 자동 저장이
    // 완료될 때까지 요청 종류를 유지한다.
    if (PotionRestoreReason != EA7PotionRestoreReason::SanctuaryRespawn)
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[A7 Potion] Restore Reason Cleared After Restore")
        );

        PotionRestoreReason = EA7PotionRestoreReason::None;
    }
    else
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[A7 Potion] Sanctuary Respawn Reason Kept Until AutoSave")
        );
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Restore Completion Recorded")
    );

    return true;
}

bool UA7GameInstance::RestorePotionStateToCurrentPlayer()
{
    // 1. 현재 플레이어에게 복원이 필요한지 확인
    if (!NeedsPotionRestoreForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Restore Skipped: Not Ready")
        );

        return false;
    }

    // 2. 현재 월드 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 3. 현재 플레이어 캐릭터 가져오기
    APawn* CurrentPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(CurrentPawn))
    {
        return false;
    }

    // 4. 플레이어의 포션 컴포넌트 찾기
    UPotionComponent* Potion =
        CurrentPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Restore Failed: PotionComponent Missing")
        );

        return false;
    }

    // 5. 저장된 포션 수량을 실제 플레이어에게 적용
    Potion->RestorePotionState(
        SavedPotionCapacity,
        SavedPotionRemaining
    );

    // 6. 실제 적용된 수량 확인
    if (Potion->GetCapacity() != SavedPotionCapacity ||
        Potion->GetRemaining() != SavedPotionRemaining)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Restore Failed: State Mismatch")
        );

        return false;
    }

    // 7. 실제 복원 성공 후에만 완료 상태 기록
    if (!MarkPotionRestoreCompleted())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Restore Failed: Completion Not Recorded")
        );

        return false;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Player Potion Restored: %d / %d"),
        Potion->GetRemaining(),
        Potion->GetCapacity()
    );

    return true;
}

bool UA7GameInstance::PreparePotionForLevelTravel()
{
   // 이미 포션 복원이 예약되어 있다면
   // 중복으로 이동 준비를 실행하지 않는다.
    if (bPendingPotionRestore)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Level Travel Prepare Rejected: Restore Already Pending")
        );

        return false;
    }

    // 1. 현재 플레이어의 포션 복원이 완료되었는지 확인
    if (!IsPotionStateRestoredForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Blocked: Potion Not Ready")
        );

        return false;
    }

    // 2. 현재 월드 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 3. 현재 플레이어 확인
    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(PlayerPawn))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Blocked: Pawn Missing")
        );

        return false;
    }

    // 4. 포션 컴포넌트 확인
    UPotionComponent* Potion =
        PlayerPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Blocked: PotionComponent Missing")
        );

        return false;
    }

    // 5. 현재 포션 상태를 GameInstance에 기록
    CapturePotionData(Potion);

    // 6. 실제 포션 수량과 저장된 수량이 같은지 확인
    if (GetSavedPotionCapacity() != Potion->GetCapacity() ||
        GetSavedPotionRemaining() != Potion->GetRemaining())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Blocked: Capture Mismatch")
        );

        return false;
    }

    // 7. 다음 레벨의 플레이어에게 포션 복원 예약
    bPendingPotionRestore = true;
    bPotionStateRestoredToPlayer = false;

    PotionRestoreReason = EA7PotionRestoreReason::LevelTravel;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Level Travel Prepared: %d / %d"),
        GetSavedPotionRemaining(),
        GetSavedPotionCapacity()
    );

    return true;
}

bool UA7GameInstance::CancelPotionLevelTravel()
{
    // 1. 복원 대기 상태가 아니라면 취소할 준비가 없음
    if (!bPendingPotionRestore)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Level Travel Cancel Rejected: No Pending Restore")
        );

        return false;
    }

    // 2. 사망 후 성소 이동 중에는 일반 이동 취소 금지
    if (bPendingSanctuaryAutoSave)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Cancel Rejected: Sanctuary Respawn Pending")
        );

        return false;
    }

    // 3. 이어하기로 불러온 포션 복원 대기 상태 보호
    if (bPendingContinueRestore)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Cancel Rejected: Continue Restore Pending")
        );

        return false;
    }

    // 4. 현재 월드 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 5. 현재 플레이어 확인
    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(PlayerPawn))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Cancel Failed: Pawn Missing")
        );

        return false;
    }

    // 6. 현재 플레이어의 포션 컴포넌트 확인
    UPotionComponent* Potion =
        PlayerPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Cancel Failed: PotionComponent Missing")
        );

        return false;
    }

    // 7. 이동 준비 당시의 포션 수량과 현재 수량 비교
    if (Potion->GetCapacity() != GetSavedPotionCapacity() ||
        Potion->GetRemaining() != GetSavedPotionRemaining())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Level Travel Cancel Failed: Potion State Changed")
        );

        return false;
    }

    // 일반 레벨 이동 요청만 취소할 수 있다.
    if (PotionRestoreReason != EA7PotionRestoreReason::LevelTravel)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Cancel Rejected: Not Level Travel")
        );

        return false;
    }

    // 8. 현재 플레이어를 복원 완료 상태로 다시 등록
    PotionRestoredPawn = PlayerPawn;
    bPotionStateRestoredToPlayer = true;
    bPendingPotionRestore = false;

    PotionRestoreReason = EA7PotionRestoreReason::None;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Level Travel Cancelled: %d / %d"),
        Potion->GetRemaining(),
        Potion->GetCapacity()
    );

    return true;
}

void UA7GameInstance::PrintPotionSaveStatus() const
{
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Saved Remaining: %d / Capacity: %d"),
        SavedPotionRemaining,
        SavedPotionCapacity
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Opened Chest Count: %d"),
        OpenedPotionChestIDs.Num()
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Pending Restore: %s"),
        bPendingPotionRestore ? TEXT("True") : TEXT("False")
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Restored To Current Player: %s"),
        IsPotionStateRestoredForCurrentPlayer()
        ? TEXT("True")
        : TEXT("False")
    );
}

bool UA7GameInstance::TryRegisterPotionChest(FName ChestID)
{
    // 1. 비어 있는 ID인지 확인
    if (!IsValidPotionChestID(ChestID))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Chest Registration Failed: Invalid ID")
        );

        return false;
    }

    // 2. 허용된 6개 상자 ID인지 확인
    if (!IsAllowedPotionChestID(ChestID))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Chest Registration Failed: Not Allowed ID %s"),
            *ChestID.ToString()
        );

        return false;
    }

    // 3. 이미 등록된 상자인지 확인
    if (IsPotionChestOpened(ChestID))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Chest Already Registered: %s"),
            *ChestID.ToString()
        );

        return false;
    }

    // 4. 처음 등록하는 상자만 기록
    RememberOpenedPotionChest(ChestID);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Chest Registered Successfully: %s"),
        *ChestID.ToString()
    );

    return true;
}

bool UA7GameInstance::IsAllowedPotionChestID(FName ChestID) const
{
    static const TArray<FName> AllowedChestIDs =
    {
        FName(TEXT("PotionChest_01")),
        FName(TEXT("PotionChest_02")),
        FName(TEXT("PotionChest_03")),
        FName(TEXT("PotionChest_04")),
        FName(TEXT("PotionChest_05")),
        FName(TEXT("PotionChest_06"))
    };

    return AllowedChestIDs.Contains(ChestID);
}

bool UA7GameInstance::ValidateSavedPotionChestIDs() const
{
    bool bAllValid = true;

    // 이미 확인한 ID를 보관하여 중복 기록도 검사
    TSet<FName> CheckedIDs;

    for (const FName& ChestID : OpenedPotionChestIDs)
    {
        // 1. 허용되지 않은 ID 검사
        if (!IsAllowedPotionChestID(ChestID))
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[A7 Potion] Invalid Saved Chest ID: %s"),
                *ChestID.ToString()
            );

            bAllValid = false;
            continue;
        }

        // 2. 같은 ID가 여러 번 기록됐는지 검사
        if (CheckedIDs.Contains(ChestID))
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[A7 Potion] Duplicate Saved Chest ID: %s"),
                *ChestID.ToString()
            );

            bAllValid = false;
            continue;
        }

        CheckedIDs.Add(ChestID);
    }

    // 3. 전체 검사 결과 출력
    if (bAllValid)
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[A7 Potion] Saved Chest IDs Valid: %d"),
            OpenedPotionChestIDs.Num()
        );
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Saved Chest ID Validation Failed")
        );
    }

    return bAllValid;
}

bool UA7GameInstance::RestoreSavedPlayerHealth()
{
    // 체력 복원이 필요하지 않은 경우
    if (!bPendingHealthRestore)
    {
        return true;
    }

    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(PlayerPawn))
    {
        return false;
    }

    UPlayerHealthComponent* Health =
        PlayerPawn->FindComponentByClass<UPlayerHealthComponent>();

    if (!IsValid(Health))
    {
        return false;
    }

    // 저장 데이터가 정상인지 확인
    if (!FMath::IsFinite(SavedCurrentHP) ||
        !FMath::IsFinite(SavedMaxHP) ||
        SavedMaxHP <= 0.0f ||
        SavedCurrentHP <= 0.0f)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7 Health] Invalid Saved Health"));

        return false;
    }

    // 현재 적용된 최대 체력을 기준으로 복원
    // 최대 체력 보너스가 달라질 수 있으므로 저장 당시 수치를
    // 현재 최대 체력 범위 안으로 제한한다.
    const float TargetHP =
        FMath::Clamp(SavedCurrentHP, 1.0f, Health->GetMaxHP());

    const float CurrentMaxHP = Health->GetMaxHP();

    if (CurrentMaxHP <= 0.0f)
    {
        return false;
    }

    // 기존 지속 회복 취소
    Health->CancelHealOverTime();

    // 실제 체력 변경 + OnHealthChanged 이벤트 발생
    Health->Revive(TargetHP / CurrentMaxHP);

    // 실제 적용 여부 확인
    if (!FMath::IsNearlyEqual(Health->GetCurrentHP(), TargetHP))
    {
        UE_LOG(LogTemp, Error, TEXT("[A7 Health] Restore Mismatch"));

        return false;
    }

    bPendingHealthRestore = false;

    UE_LOG(LogTemp, Warning,
        TEXT("[A7 Health] Restored: %.1f / %.1f"),
        Health->GetCurrentHP(),
        Health->GetMaxHP());

    return true;
}

bool UA7GameInstance::CalculateSavedGuideStatBonuses(
    const UA7FieldGuideComponent* FieldGuide,
    float& OutBonusMaxHP,
    float& OutBonusAttack,
    float& OutBonusDefense
) const
{
    // 계산 결과 초기화
    OutBonusMaxHP = 0.0f;
    OutBonusAttack = 0.0f;
    OutBonusDefense = 0.0f;

    if (!IsValid(FieldGuide))
    {
        return false;
    }

    // 같은 도감 ID를 중복 계산하지 않도록 관리
    TSet<FName> ProcessedIDs;

    // GameInstance가 기억하고 있는 도감 ID 확인
    for (const FName& EntryID : SavedGuideEntries)
    {
        if (EntryID.IsNone() || ProcessedIDs.Contains(EntryID))
        {
            continue;
        }

        ProcessedIDs.Add(EntryID);

        // 해당 도감 항목 정보 조회
        FA7GuideEntry Entry;

        if (!FieldGuide->GetGuideEntry(EntryID, Entry))
        {
            continue;
        }

        // 몬스터는 스탯 보너스 없음
        if (Entry.Category == EA7GuideCategory::Monster)
        {
            continue;
        }

        const float Amount =
            FMath::Max(Entry.BonusStatAmount, 0.0f);

        // 지정된 스탯 한 종류만 합산
        switch (Entry.BonusStatType)
        {
        case ECodexBonusStatType::Health:
            OutBonusMaxHP += Amount;
            break;

        case ECodexBonusStatType::Attack:
            OutBonusAttack += Amount;
            break;

        case ECodexBonusStatType::Defense:
            OutBonusDefense += Amount;
            break;

        case ECodexBonusStatType::None:
        default:
            break;
        }
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[A7 GuideBonus] Calculated HP=%.1f Attack=%.1f Defense=%.1f"),
        OutBonusMaxHP,
        OutBonusAttack,
        OutBonusDefense
    );

    return true;
}

bool UA7GameInstance::RestoreSavedGuideStatBonuses()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    APawn* CurrentPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(CurrentPawn))
    {
        return false;
    }

    UA7FieldGuideComponent* FieldGuide =
        CurrentPawn->FindComponentByClass<UA7FieldGuideComponent>();

    UStatComponent* Stats =
        CurrentPawn->FindComponentByClass<UStatComponent>();

    if (!IsValid(FieldGuide) || !IsValid(Stats))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 GuideBonus] Required Component Missing")
        );

        return false;
    }

    // 같은 플레이어에게 이미 보너스 지급 기록이 있다면
    // 무조건 다시 더하지 않는다.
    if (GuideBonusTrackedPawn.Get() == CurrentPawn)
    {
        for (const FName& EntryID : SavedGuideEntries)
        {
            FA7GuideEntry Entry;

            if (!FieldGuide->GetGuideEntry(EntryID, Entry))
            {
                // 알 수 없는 항목은 여기서 판정하지 않는다.
                continue;
            }

            if (Entry.Category == EA7GuideCategory::Monster ||
                Entry.BonusStatType == ECodexBonusStatType::None ||
                Entry.BonusStatAmount <= 0.0f)
            {
                continue;
            }

            if (!GuideBonusAppliedEntryIDs.Contains(EntryID))
            {
                UE_LOG(
                    LogTemp,
                    Warning,
                    TEXT("[A7 GuideBonus] Existing Pawn Has Untracked Bonus: %s"),
                    *EntryID.ToString()
                );

                // 현재 플레이어의 보너스 지급 여부가 불확실하므로
                // 중복 지급 위험을 피하기 위해 중단한다.
                return false;
            }
        }

        return true;
    }

    // 새 플레이어의 저장된 보너스 합계 계산
    float BonusHP = 0.0f;
    float BonusAttack = 0.0f;
    float BonusDefense = 0.0f;

    if (!CalculateSavedGuideStatBonuses(
        FieldGuide,
        BonusHP,
        BonusAttack,
        BonusDefense))
    {
        return false;
    }

    // 실제 스탯 보너스 적용
    if (BonusHP > 0.0f ||
        BonusAttack > 0.0f ||
        BonusDefense > 0.0f)
    {
        Stats->AddExtraBonus(
            BonusHP,
            BonusAttack,
            BonusDefense
        );
    }

    // 복원한 플레이어와 도감 항목 기록
    GuideBonusTrackedPawn = CurrentPawn;
    GuideBonusAppliedEntryIDs.Empty();

    for (const FName& EntryID : SavedGuideEntries)
    {
        FA7GuideEntry Entry;

        if (!FieldGuide->GetGuideEntry(EntryID, Entry))
        {
            continue;
        }

        if (Entry.Category != EA7GuideCategory::Monster &&
            Entry.BonusStatType != ECodexBonusStatType::None &&
            Entry.BonusStatAmount > 0.0f)
        {
            GuideBonusAppliedEntryIDs.Add(EntryID);
        }
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 GuideBonus] Restored HP=%.1f Attack=%.1f Defense=%.1f"),
        BonusHP,
        BonusAttack,
        BonusDefense
    );

    return true;
}