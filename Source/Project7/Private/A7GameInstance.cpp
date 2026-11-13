// A7GameInstance.cpp


#include "A7GameInstance.h"
#include "A7SaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "A7FieldGuideComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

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

    // 플레이어 위치와 방향 저장
    UWorld* World = GetWorld();

    if (World)
    {
        APlayerController* PC =
            UGameplayStatics::GetPlayerController(World, 0);

        APawn* PlayerPawn = PC ? PC->GetPawn() : nullptr;

        if (IsValid(PlayerPawn))
        {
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

    // 기존 기록은 유지하고 새로운 ID만 추가
    SavedGuideEntries.AddUnique(EntryID);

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
    LoadGameData();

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
        UE_LOG(LogTemp, Warning, TEXT("[A7] Continue: Already In Saved Level"));

        // 같은 맵이므로 레벨 이동 없이 위치 복원
        if (RestoreSavedPlayerTransform())
        {
            bPendingContinueRestore = false;

            UE_LOG(LogTemp, Warning, TEXT("[A7] Continue: Same Level Restore Completed"));

            return true;
        }

        // 캐릭터가 준비되지 않았거나 복원에 실패한 경우
        UE_LOG(LogTemp, Warning, TEXT("[A7] Continue: Same Level Restore Failed"));

        bPendingContinueRestore = false;
        return false;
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