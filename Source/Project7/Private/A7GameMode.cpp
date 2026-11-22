// A7GameMode.cpp


#include "A7GameMode.h"
#include "A7GameState.h"
#include "A7GameInstance.h"
#include "PotionComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "A7FieldGuideComponent.h"
#include "StatComponent.h"
#include "PlayerHealthComponent.h"

AA7GameMode::AA7GameMode()
{
    GameStateClass = AA7GameState::StaticClass();
}

void AA7GameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp,Warning,TEXT("[A7] GameMode BeginPlay"));

    AA7GameState* State = GetA7GameState();

    // GameState가 없으면 초기화할 수 없음
    if (!State)
    {
        UE_LOG(LogTemp,Error,TEXT("[A7] BeginPlay Failed: GameState Not Found"));
        return;
    }

    // 이미 스테이지가 시작되었거나 클리어되었다면
    // BeginPlay에서 진행 상태를 초기화하지 않음
    if (State->GetGamePhase() != EA7GamePhase::Waiting)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] BeginPlay Reset Skipped: Stage Already Started"));
        return;
    }

    // 아직 시작하지 않은 스테이지만 초기화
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
    AA7GameState* State = GetA7GameState();

    if (!State)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState Not Found"));
        return;
    }

    if (CurrentStage == EA7StageType::None)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Current Stage Is None"));
        return;
    }

    if (CurrentStage == EA7StageType::Boss)
    {
        StartBossStage();
        return;
    }

    // 이미 클리어한 스테이지 재시작 방지
    if (IsStageCompleted(CurrentStage))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Already Completed"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Already Cleared"));
        return;
    }

    // 현재 스테이지 시작
    State->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Started"));

    // 복원된 진행률이 이미 기준 이상인 경우 처리
    if (IsStageClearConditionMet())
    {
        ClearStage();
    }

    // 스킬 강화 조건 확인
    CheckSkillUpgradeAvailability();
}

void AA7GameMode::ClearStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState or GameInstance Not Found"));
        return;
    }

    // Playing 상태에서만 클리어 처리
    if (State->GetGamePhase() != EA7GamePhase::Playing)
    {
        return;
    }

    // 도감 80% 이상인지 확인
    if (!IsStageClearConditionMet())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Clear Progress Not Reached"));
        return;
    }

    switch (CurrentStage)
    {
    case EA7StageType::StageA:
        Instance->CompleteStageA();
        break;

    case EA7StageType::StageB:
        Instance->CompleteStageB();
        break;

    default:
        UE_LOG(LogTemp, Warning, TEXT("[A7] Invalid Stage"));
        return;
    }

    State->SetGamePhase(EA7GamePhase::Cleared);

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Cleared Successfully"));

    // 보스 해금 확인
    if (Instance->IsBossUnlocked())
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Boss Unlocked!"));
    }
}

void AA7GameMode::ResetStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] GameState Not Found"));
        return;
    }

    // 게임 상태를 Waiting으로 초기화
    State->ResetGamePhase();

    // 현재 표시 중인 진행률 초기화
    State->ResetStageProgress();

    // Stage A/B의 기존 도감 진행률 복원
    if (Instance)
    {
        switch (CurrentStage)
        {
        case EA7StageType::StageA:
            State->SetStageProgress(Instance->StageAProgress);
            break;

        case EA7StageType::StageB:
            State->SetStageProgress(Instance->StageBProgress);
            break;

        default:
            break;
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("[A7] Stage Reset"));
}

void AA7GameMode::UpdateStageProgress(float NewProgress)
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        return;
    }

    if (CurrentStage == EA7StageType::None ||
        CurrentStage == EA7StageType::Boss)
    {
        return;
    }

    // 잘못된 진행률 값 방지
    if (!FMath::IsFinite(NewProgress))
    {
        return;
    }

    const EA7GamePhase Phase = State->GetGamePhase();

    // Playing 또는 Cleared 상태에서만 진행률 갱신
    if (Phase != EA7GamePhase::Playing &&
        Phase != EA7GamePhase::Cleared)
    {
        return;
    }

    // 진행률을 0~100 범위로 제한
    const float ClampedProgress = FMath::Clamp(NewProgress, 0.0f, 100.0f);

    // 현재 스테이지에 맞는 GameInstance 진행률 기록
    float FinalProgress = 0.0f;

    switch (CurrentStage)
    {
    case EA7StageType::StageA:
        Instance->SetStageAProgress(ClampedProgress);
        FinalProgress = Instance->StageAProgress;
        break;

    case EA7StageType::StageB:
        Instance->SetStageBProgress(ClampedProgress);
        FinalProgress = Instance->StageBProgress;
        break;

    default:
        return;
    }

    // GameState에는 현재 스테이지 진행률만 표시
    State->SetStageProgress(FinalProgress);

    // 도감 80% 달성 시 스테이지 클리어
    if (Phase == EA7GamePhase::Playing && IsStageClearConditionMet())
    {
        ClearStage();
    }

    // 스킬 강화 가능 여부 확인
    CheckSkillUpgradeAvailability();
}

bool AA7GameMode::IsStageClearConditionMet() const
{
    const AA7GameState* State = GetA7GameState();

    return State && State->GetStageProgress() >= RequiredProgress;
}

bool AA7GameMode::IsSkillUpgradeConditionMet() const
{
    const AA7GameState* State = GetA7GameState();

    return State && State->GetStageProgress() >= SkillUpgradeRequiredProgress;
}

void AA7GameMode::CheckSkillUpgradeAvailability()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance || !IsSkillUpgradeConditionMet())
    {
        return;
    }

    switch (CurrentStage)
    {
    case EA7StageType::StageA:

        Instance->EnableStageASkillUpgrade();
        break;

    case EA7StageType::StageB:

        Instance->EnableStageBSkillUpgrade();
        break;

    default:
        break;
    }
}

bool AA7GameMode::CanEnterBossStage() const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    return Instance && Instance->IsBossUnlocked();
}

void AA7GameMode::StartBossStage()
{
    AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return;
    }

    if (CurrentStage != EA7StageType::Boss)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Not A Boss Stage"));
        return;
    }

    if (!CanEnterBossStage())
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Boss Stage Locked"));
        return;
    }

    // 이미 최종 보스를 클리어했다면 재시작 방지
    if (IsStageCompleted(EA7StageType::Boss))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Boss Stage Already Completed"));
        return;
    }

    if (State->GetGamePhase() == EA7GamePhase::Cleared)
    {
        return;
    }

    State->SetGamePhase(EA7GamePhase::Playing);

    UE_LOG(LogTemp,Warning,TEXT("[A7] Boss Stage Started"));
}

void AA7GameMode::ClearBossStage()
{
    AA7GameState* State = GetA7GameState();
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!State || !Instance)
    {
        return;
    }

    if (CurrentStage != EA7StageType::Boss)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Not Boss Stage"));
        return;
    }

    if (State->GetGamePhase() != EA7GamePhase::Playing)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Cannot Clear: Boss Not Playing"));
        return;
    }

    if (!CanEnterBossStage())
    {
        return;
    }

    // 이미 최종 보스를 클리어했다면 중복 처리 방지
    if (Instance->IsGameCompleted())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7] Final Boss Already Completed"));
        return;
    }

    Instance->CompleteFinalBoss();

    if (Instance->IsGameCompleted())
    {
        State->SetGamePhase(EA7GamePhase::Cleared);

        UE_LOG(LogTemp,Warning,TEXT("[A7] Final Game Completed"));
    }
}

// 도감 진행률 전달
void AA7GameMode::ReceiveEncyclopediaProgress(float ProgressPercent)
{
    // 잘못된 진행률 값 방지
    if (!FMath::IsFinite(ProgressPercent))
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Invalid Encyclopedia Progress"));
        return;
    }

    if (CurrentStage == EA7StageType::None)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Encyclopedia Progress Ignored: No Stage"));
        return;
    }

    if (CurrentStage == EA7StageType::Boss)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Encyclopedia Progress Ignored: Boss Stage"));
        return;
    }

    UpdateStageProgress(ProgressPercent);
}

// 보스 처치 결과 전달
void AA7GameMode::ReceiveBossDefeated()
{
    ClearBossStage();
}

// 스테이지 클리어 여부 확인
bool AA7GameMode::IsStageCompleted(EA7StageType StageType) const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return false;
    }

    switch (StageType)
    {
    case EA7StageType::StageA:
        return Instance->bStageACleared;

    case EA7StageType::StageB:
        return Instance->bStageBCleared;

    case EA7StageType::Boss:
        return Instance->IsGameCompleted();

    default:
        return false;
    }
}

// 현재 스테이지 플레이 중인지 확인
bool AA7GameMode::IsStagePlaying() const
{
    const AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return false;
    }

    return State->GetGamePhase() == EA7GamePhase::Playing;
}

// 현재 도감 진행률 확인
float AA7GameMode::GetCurrentStageProgress() const
{
    const AA7GameState* State = GetA7GameState();

    if (!State)
    {
        return 0.0f;
    }

    return State->GetStageProgress();
}

// 스테이지별 스킬 강화 가능 여부 확인
bool AA7GameMode::IsStageSkillUpgradeAvailable(EA7StageType StageType) const
{
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return false;
    }

    switch (StageType)
    {
    case EA7StageType::StageA:
        return Instance->IsStageASkillUpgradeAvailable();

    case EA7StageType::StageB:
        return Instance->IsStageBSkillUpgradeAvailable();

    default:
        return false;
    }
}

// 게임 진행 상태 정보 한 번에 조회
FA7GameProgressInfo AA7GameMode::GetGameProgressInfo() const
{
    FA7GameProgressInfo Info;

    // 현재 스테이지 정보
    Info.CurrentStage = CurrentStage;

    // GameState 정보
    const AA7GameState* State = GetA7GameState();

    if (State)
    {
        Info.StageProgress = State->GetStageProgress();
        Info.bIsPlaying =
            State->GetGamePhase() == EA7GamePhase::Playing;
    }

    // GameInstance 정보
    const UA7GameInstance* Instance = GetA7GameInstance();

    if (Instance)
    {
        Info.bStageACleared = Instance->bStageACleared;
        Info.bStageBCleared = Instance->bStageBCleared;

        Info.bBossUnlocked = Instance->IsBossUnlocked();
        Info.bGameCompleted = Instance->IsGameCompleted();

        Info.bStageASkillUpgradeAvailable =
            Instance->IsStageASkillUpgradeAvailable();

        Info.bStageBSkillUpgradeAvailable =
            Instance->IsStageBSkillUpgradeAvailable();
    }

    return Info;
}

bool AA7GameMode::CanPlayerRespawn(
    AController* PlayerController) const
{
    if (!IsValid(PlayerController))
    {
        return false;
    }

    // 이미 복귀 요청이 승인되어 있으면 중복 요청을 막는다.
    if (bRespawnRequested)
    {
        return false;
    }

    // 클리어한 스테이지에 다시 들어온 경우에도 복귀를 허용한다.
    // 기존의 IsStagePlaying() 검사 대신 스테이지 종류를 확인한다.
    const bool bCombatStage =
        CurrentStage == EA7StageType::StageA ||
        CurrentStage == EA7StageType::StageB ||
        CurrentStage == EA7StageType::Boss;

    if (!bCombatStage)
    {
        return false;
    }

    const UA7GameInstance* Instance = GetA7GameInstance();

    // 게임이 최종 완료된 경우의 기존 제한은 유지한다.
    if (!IsValid(Instance) || Instance->IsGameCompleted())
    {
        return false;
    }

    // 복귀를 요청한 플레이어 캐릭터를 확인한다.
    APawn* PlayerPawn = PlayerController->GetPawn();

    if (!IsValid(PlayerPawn))
    {
        return false;
    }

    // 실제로 사망한 경우에만 사망 복귀를 허용한다.
    const UPlayerHealthComponent* Health =
        PlayerPawn->FindComponentByClass<UPlayerHealthComponent>();

    if (!IsValid(Health) || !Health->IsDead())
    {
        return false;
    }

    return true;
}

// 플레이어 리스폰 요청
bool AA7GameMode::RequestPlayerRespawn(AController* PlayerController)
{
    // 리스폰 가능한 상태인지 확인
    if (!CanPlayerRespawn(PlayerController))
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Respawn Request Rejected"));

        return false;
    }

    // 중복 요청 방지
    bRespawnRequested = true;

    // 요청한 Controller 기록
    PendingRespawnController = PlayerController;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Accepted"));

    // 실제 캐릭터 부활은 팀원 시스템 연동 후 구현
    return true;
}

// 플레이어 리스폰 완료 처리
void AA7GameMode::FinishPlayerRespawn(AController* PlayerController)
{
    if (!bRespawnRequested)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] No Respawn Request To Finish"));
        return;
    }

    if (!IsValid(PlayerController) ||
        PendingRespawnController.Get() != PlayerController)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Finish Controller Mismatch"));
        return;
    }

    // 리스폰 요청 상태 초기화
    bRespawnRequested = false;
    PendingRespawnController = nullptr;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Finished"));
}

// 플레이어 리스폰 요청 취소
void AA7GameMode::CancelPlayerRespawn(AController* PlayerController)
{
    if (!bRespawnRequested)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] No Respawn Request To Cancel"));
        return;
    }

    if (!IsValid(PlayerController) ||
        PendingRespawnController.Get() != PlayerController)
    {
        UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Cancel Controller Mismatch"));
        return;
    }

    // 리스폰 요청 상태 초기화
    bRespawnRequested = false;
    PendingRespawnController = nullptr;

    UE_LOG(LogTemp, Warning,TEXT("[A7] Respawn Request Cancelled"));
}

void AA7GameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    // 언리얼 기본 플레이어 시작 처리
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);

    // 플레이어 생성 후 도감 데이터 복원 시작
    FieldGuideRestoreAttemptCount = 0;
    FieldGuideRestoredPawn.Reset();

    GetWorldTimerManager().ClearTimer(
        FieldGuideRestoreTimerHandle
    );

    GetWorldTimerManager().SetTimer(
        FieldGuideRestoreTimerHandle,
        this,
        &AA7GameMode::TryRestoreFieldGuide,
        0.1f,
        true
    );

    // 타이머를 기다리지 않고 즉시 한 번 시도
    TryRestoreFieldGuide();

    UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return;
    }

    // 포션 복원이 예약된 경우에만 자동 복원 시작
    if (Instance->bPendingPotionRestore)
    {
        // 기존 포션 복원 타이머가 있다면 정리
        GetWorldTimerManager().ClearTimer(
            PotionRestoreTimerHandle
        );

        // 복원 시도 횟수 초기화
        PotionRestoreAttemptCount = 0;

        // 0.1초마다 포션 복원 시도
        GetWorldTimerManager().SetTimer(
            PotionRestoreTimerHandle,
            this,
            &AA7GameMode::TryRestorePlayerPotion,
            0.1f,
            true
        );

        // 플레이어 초기화 완료 후 타이머에서 복원하도록 대기
        // TryRestorePlayerPotion();
    }

    // 1. 일반 이어하기 위치 복원
    if (Instance->bPendingContinueRestore)
    {
        GetWorldTimerManager().ClearTimer(
            ContinueRestoreTimerHandle
        );

        ContinueRestoreAttemptCount = 0;

        GetWorldTimerManager().SetTimer(
            ContinueRestoreTimerHandle,
            this,
            &AA7GameMode::TryRestoreContinuePlayer,
            0.1f,
            true
        );

        // 플레이어 초기화 완료 후 타이머에서 복원하도록 대기
        // TryRestoreContinuePlayer();
    }

    // 2. 사망 후 성소 자동 저장
    if (Instance->bPendingSanctuaryAutoSave)
    {
        GetWorldTimerManager().ClearTimer(
            SanctuaryAutoSaveTimerHandle
        );

        GetWorldTimerManager().SetTimer(
            SanctuaryAutoSaveTimerHandle,
            this,
            &AA7GameMode::TryAutoSaveAtSanctuary,
            0.1f,
            true
        );

        TryAutoSaveAtSanctuary();
    }
}

void AA7GameMode::TryRestorePlayerPotion()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    // 복원 대기 상태가 아니라면 타이머 종료
    if (!Instance || !Instance->bPendingPotionRestore)
    {
        GetWorldTimerManager().ClearTimer(
            PotionRestoreTimerHandle
        );
        return;
    }

    // 최대 재시도 횟수 확인
    ++PotionRestoreAttemptCount;

    if (PotionRestoreAttemptCount > MaxPotionRestoreAttempts)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Auto Restore Timed Out")
        );

        GetWorldTimerManager().ClearTimer(
            PotionRestoreTimerHandle
        );
        return;
    }

    // 현재 플레이어 확인
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    if (!IsValid(PC) || !IsValid(PC->GetPawn()))
    {
        return;
    }

    // 포션 컴포넌트가 준비되었는지 확인
    UPotionComponent* Potion =
        PC->GetPawn()->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        return;
    }

    // 저장된 포션 상태 복원
    if (Instance->RestorePotionStateToCurrentPlayer())
    {
        // 복원 성공 시 재시도 종료
        GetWorldTimerManager().ClearTimer(
            PotionRestoreTimerHandle
        );

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Auto Restore Completed: %d / %d"),
            Potion->GetRemaining(),
            Potion->GetCapacity()
        );
    }
}

bool AA7GameMode::TryRefillPotionAtSanctuary()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance)
    {
        return false;
    }

    // 현재 맵이 성소인지 확인
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(World, true);

    if (CurrentLevelName != SanctuaryLevelName.ToString())
    {
        return false;
    }

    // 현재 플레이어의 포션 복원이 완료되었는지 확인
    if (!Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        return false;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(PlayerPawn))
    {
        return false;
    }

    UPotionComponent* Potion =
        PlayerPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        return false;
    }

    // 최대 보유량까지 충전
    const int32 Capacity = Potion->GetCapacity();

    Potion->RestorePotionState(
        Capacity,
        Capacity
    );

    // 충전 성공 여부 확인
    if (Potion->GetRemaining() != Capacity)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Sanctuary Refill Failed")
        );

        return false;
    }

    // GameInstance에도 충전된 상태 기록
    Instance->CapturePotionData(Potion);

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Sanctuary Refill Completed: %d / %d"),
        Potion->GetRemaining(),
        Potion->GetCapacity()
    );

    return true;
}

void AA7GameMode::StartPendingContinueRestore()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!Instance || !Instance->bPendingContinueRestore)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] Continue Retry Skipped: No Pending Request")
        );
        return;
    }

    // 포션 복원이 아직 끝나지 않았다면
    // 기존 포션 복원 타이머도 시작한다.
    if (Instance->bPendingPotionRestore &&
        !GetWorldTimerManager().IsTimerActive(PotionRestoreTimerHandle))
    {
        PotionRestoreAttemptCount = 0;

        GetWorldTimerManager().SetTimer(
            PotionRestoreTimerHandle,
            this,
            &AA7GameMode::TryRestorePlayerPotion,
            0.1f,
            true
        );
    }

    // 이미 위치 복원 타이머가 실행 중이면 중복 시작 방지
    if (GetWorldTimerManager().IsTimerActive(ContinueRestoreTimerHandle))
    {
        return;
    }

    ContinueRestoreAttemptCount = 0;

    GetWorldTimerManager().SetTimer(
        ContinueRestoreTimerHandle,
        this,
        &AA7GameMode::TryRestoreContinuePlayer,
        0.1f,
        true
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7] Continue Restore Retry Started")
    );
}

void AA7GameMode::TryRestoreContinuePlayer()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    // 이어하기 요청이 없으면 타이머 종료
    if (!Instance || !Instance->bPendingContinueRestore)
    {
        GetWorldTimerManager().ClearTimer(
            ContinueRestoreTimerHandle
        );
        return;
    }

    // 최대 재시도 횟수 검사
    ++ContinueRestoreAttemptCount;

    if (ContinueRestoreAttemptCount > MaxContinueRestoreAttempts)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7] Continue Restore Timed Out")
        );

        // 타이머만 종료하고 실패 상태는 유지
        GetWorldTimerManager().ClearTimer(
            ContinueRestoreTimerHandle
        );
        return;
    }

    // 플레이어 확인
    APlayerController* PC =
        GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;

    if (!IsValid(PC) || !IsValid(PC->GetPawn()))
    {
        return;
    }

    // 포션 복원이 완료되기 전에는 위치를 복원하지 않는다.
    if (Instance->bPendingPotionRestore)
    {
        return;
    }

    if (!Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        return;
    }

    // 체력 복원이 완료될 때까지 이어하기 완료 처리하지 않음
    if (!Instance->RestoreSavedPlayerHealth())
    {
        return;
    }

    // 포션 복원이 완료되었으므로 위치 복원 시도
    if (Instance->RestoreSavedPlayerTransform())
    {
        Instance->bPendingContinueRestore = false;

        GetWorldTimerManager().ClearTimer(
            ContinueRestoreTimerHandle
        );

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7] Continue Restore Completed")
        );

        // 이어하기 완료 직후 상태 확인
        LogContinuePlayerStatus(TEXT("IMMEDIATELY AFTER RESTORE"));

        // 기존 진단 타이머 정리
        GetWorldTimerManager().ClearTimer(
            ContinueHealthPotionDebugTimer1
        );

        GetWorldTimerManager().ClearTimer(
            ContinueHealthPotionDebugTimer3
        );

        // 1초 후 확인
        GetWorldTimerManager().SetTimer(
            ContinueHealthPotionDebugTimer1,
            this,
            &AA7GameMode::CheckContinueStatusAfterOneSecond,
            1.0f,
            false
        );

        // 3초 후 확인
        GetWorldTimerManager().SetTimer(
            ContinueHealthPotionDebugTimer3,
            this,
            &AA7GameMode::CheckContinueStatusAfterThreeSeconds,
            3.0f,
            false
        );
    }
}

bool AA7GameMode::TravelToSanctuaryForRespawn(AController* PlayerController)
{
    // 리스폰 요청이 승인되었는지 확인
    if (!bRespawnRequested ||
        !IsValid(PlayerController) ||
        PendingRespawnController.Get() != PlayerController)
    {
        UE_LOG(LogTemp, Warning, TEXT("[A7] Sanctuary Travel Rejected: No Valid Respawn Request"));
        return false;
    }

    // 이동할 맵 이름 확인
    if (SanctuaryLevelName.IsNone())
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] Sanctuary Travel Failed: Level Name Is Empty"));
        return false;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] Sanctuary Travel Failed: World Not Found"));
        return false;
    }

    // 맵 이동 전에는 사망 위치를 저장하지 않음
    UE_LOG(LogTemp, Warning, TEXT("[A7] Respawn: Traveling To Sanctuary %s"),
        *SanctuaryLevelName.ToString());

    // GameInstance 가져오기
    UA7GameInstance* A7GI = Cast<UA7GameInstance>(
        UGameplayStatics::GetGameInstance(World)
    );

    if (!A7GI)
    {
        UE_LOG(LogTemp, Error, TEXT("[A7] Respawn Failed: GameInstance Not Found"));
        return false;
    }

    // 성소 이동 전 포션 상태를 안전하게 보존한다.
    // 1. 현재 플레이어의 포션 복원이 완료되었는지 확인
    if (!A7GI->IsPotionStateRestoredForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Sanctuary Travel Blocked: Potion State Not Ready")
        );

        return false;
    }

    // 2. 사망 요청을 보낸 플레이어 확인
    APawn* CurrentPawn = PlayerController->GetPawn();

    if (!IsValid(CurrentPawn))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Sanctuary Travel Blocked: Pawn Missing")
        );

        return false;
    }

    // 성소 이동 직전 도감과 몬스터 처치 기록 보존
    if (UA7FieldGuideComponent* FieldGuide =
        CurrentPawn->FindComponentByClass<UA7FieldGuideComponent>())
    {
        A7GI->CaptureFieldGuideData(FieldGuide);

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Respawn] FieldGuide Data Captured Before Travel")
        );
    }

    // 3. 포션 컴포넌트 확인
    UPotionComponent* Potion =
        CurrentPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Sanctuary Travel Blocked: PotionComponent Missing")
        );

        return false;
    }

    // 4. 현재 플레이어의 포션 데이터를 수집
    A7GI->CapturePotionData(Potion);

    // 5. 수집된 데이터가 실제 포션 상태와 같은지 확인
    if (A7GI->GetSavedPotionCapacity() != Potion->GetCapacity() ||
        A7GI->GetSavedPotionRemaining() != Potion->GetRemaining())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Potion] Sanctuary Travel Blocked: Capture Mismatch")
        );

        return false;
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Captured Before Sanctuary Travel: %d / %d"),
        Potion->GetRemaining(),
        Potion->GetCapacity()
    );

    // 성소에서 새로 생성되는 플레이어에게
    // 보관된 포션 데이터를 다시 적용하도록 예약
    A7GI->bPendingPotionRestore = true;

    // 이전 플레이어의 포션 복원 완료 상태 초기화
    A7GI->bPotionStateRestoredToPlayer = false;

    // 사망 후 성소 복귀라는 사실을 기록
    A7GI->PotionRestoreReason =
        EA7PotionRestoreReason::SanctuaryRespawn;

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Potion] Sanctuary Potion Restore Requested")
    );

    // 사망 후 성소 자동 저장 대기 상태 활성화
    A7GI->bPendingSanctuaryAutoSave = true;

    // 일반 이어하기 복원과 충돌하지 않도록 대기 상태 해제
    A7GI->bPendingContinueRestore = false;

    UE_LOG(LogTemp, Warning, TEXT("[A7] Sanctuary Auto Save Pending"));

    // 기존 리스폰 요청 상태 정리
    bRespawnRequested = false;
    PendingRespawnController = nullptr;

    // 임시 성소 맵으로 이동
    UGameplayStatics::OpenLevel(World, SanctuaryLevelName);

    return true;
}

void AA7GameMode::TryAutoSaveAtSanctuary()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    UA7GameInstance* A7GI = GetA7GameInstance();

    // 자동 저장 대기 상태가 아니라면 종료
    if (!A7GI || !A7GI->bPendingSanctuaryAutoSave)
    {
        World->GetTimerManager().ClearTimer(
            SanctuaryAutoSaveTimerHandle
        );
        return;
    }

    // 현재 맵이 성소인지 확인
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(World, true);

    if (CurrentLevelName != SanctuaryLevelName.ToString())
    {
        return;
    }

    // 플레이어가 정상 생성되었는지 확인
    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    if (!IsValid(PC) || !IsValid(PC->GetPawn()))
    {
        return;
    }

    // 포션 복원 또는 성소 충전이 완료되지 않았다면
    // 자동 저장을 진행하지 않는다.
    if (A7GI->bPendingPotionRestore ||
        !A7GI->IsPotionStateRestoredForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Sanctuary Auto Save Waiting: Potion Not Ready")
        );

        return;
    }

    // 성소 충전 여부도 확인한다.
    UPotionComponent* Potion =
        PC->GetPawn()->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Sanctuary Auto Save Waiting: PotionComponent Missing")
        );

        return;
    }

    // 성소 포션 충전 완료 후에만 자동 저장
    if (!TryRefillPotionAtSanctuary())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 Potion] Sanctuary Auto Save Waiting: Refill Failed")
        );

        return;
    }

    // 성소 자동 저장 전에 도감 보너스 복원 상태 확인
    APawn* PlayerPawn = PC->GetPawn();

    UA7FieldGuideComponent* FieldGuide =
        PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>();

    UStatComponent* Stats =
        PlayerPawn->FindComponentByClass<UStatComponent>();

    if (!IsValid(FieldGuide) || !IsValid(Stats))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 GuideBonus] Sanctuary AutoSave Waiting: Component Missing")
        );

        return;
    }

    // 저장된 도감 목록을 현재 플레이어에게 복원
    A7GI->ApplyFieldGuideData(FieldGuide);

    // 적용된 도감 목록을 기준으로 보너스가 일치하는지 확인
    float ExpectedHP = 0.0f;
    float ExpectedAttack = 0.0f;
    float ExpectedDefense = 0.0f;

    for (const FName& EntryID : A7GI->SavedGuideEntries)
    {
        FA7GuideEntry Entry;

        if (!FieldGuide->GetGuideEntry(EntryID, Entry) ||
            Entry.Category == EA7GuideCategory::Monster)
        {
            continue;
        }

        const float Amount =
            FMath::Max(Entry.BonusStatAmount, 0.0f);

        switch (Entry.BonusStatType)
        {
        case ECodexBonusStatType::Health:
            ExpectedHP += Amount;
            break;

        case ECodexBonusStatType::Attack:
            ExpectedAttack += Amount;
            break;

        case ECodexBonusStatType::Defense:
            ExpectedDefense += Amount;
            break;

        default:
            break;
        }
    }

    if (!FMath::IsNearlyEqual(
        Stats->GetFieldGuideBonusMaxHP(), ExpectedHP) ||
        !FMath::IsNearlyEqual(
            Stats->GetFieldGuideBonusAttack(), ExpectedAttack) ||
        !FMath::IsNearlyEqual(
            Stats->GetFieldGuideBonusDefense(), ExpectedDefense))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[A7 GuideBonus] Sanctuary AutoSave Waiting: Bonus Mismatch")
        );

        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[A7 GuideBonus] Sanctuary Bonus Verified")
    );

    // 성소 자동 저장에서는 이전 스테이지의
    // 몬스터 사망 상태를 유지하지 않는다.
    // 도감 등록 기록, 몬스터 누적 처치 횟수,
    // 포션 상자 개봉 기록은 초기화하지 않는다.

    A7GI->ClearDeadMonsterRecords();

    UE_LOG(LogTemp, Warning,
        TEXT("[A7 Monster] Sanctuary Monster Records Reset"));

    // 성소 위치 및 기존 게임 진행 데이터 저장
    const bool bSaveSuccess = A7GI->SaveGameData();

    // 저장 실패 시 요청 종류를 유지하고 재시도
    if (!bSaveSuccess)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7] Sanctuary Auto Save Failed - Will Retry")
        );

        return;
    }

    // 저장 성공한 경우에만 대기 상태 해제
    A7GI->bPendingSanctuaryAutoSave = false;

    // 사망 후 성소 복귀 요청 종류 정리
    if (A7GI->PotionRestoreReason ==
        EA7PotionRestoreReason::SanctuaryRespawn)
    {
        A7GI->PotionRestoreReason =
            EA7PotionRestoreReason::None;

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[A7 Potion] Sanctuary Respawn Restore Reason Cleared")
        );
    }

    World->GetTimerManager().ClearTimer(
        SanctuaryAutoSaveTimerHandle
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7] Sanctuary Auto Save Completed")
    );
}

void AA7GameMode::TryRestoreFieldGuide()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!IsValid(Instance))
    {
        return;
    }

    ++FieldGuideRestoreAttemptCount;

    if (FieldGuideRestoreAttemptCount >
        MaxFieldGuideRestoreAttempts)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[A7 Guide] Restore Timed Out")
        );

        GetWorldTimerManager().ClearTimer(
            FieldGuideRestoreTimerHandle
        );

        return;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    // 같은 Pawn에 반복해서 도감 데이터를 복원하지 않는다.
    if (FieldGuideRestoredPawn.Get() == PlayerPawn)
    {
        GetWorldTimerManager().ClearTimer(
            FieldGuideRestoreTimerHandle
        );

        return;
    }

    UA7FieldGuideComponent* FieldGuide =
        PlayerPawn->FindComponentByClass<
        UA7FieldGuideComponent>();

    UStatComponent* Stats =
        PlayerPawn->FindComponentByClass<
        UStatComponent>();

    if (!IsValid(FieldGuide) || !IsValid(Stats))
    {
        return;
    }

    // 도감 데이터가 준비되었는지 확인한다.
    // 저장된 ID가 있다면 최소한 하나는 조회 가능해야 한다.
    if (Instance->SavedGuideEntries.Num() > 0)
    {
        bool bHasKnownEntry = false;

        for (const FName& EntryID :
            Instance->SavedGuideEntries)
        {
            FA7GuideEntry Entry;

            if (FieldGuide->GetGuideEntry(EntryID, Entry))
            {
                bHasKnownEntry = true;
                break;
            }
        }

        if (!bHasKnownEntry)
        {
            return;
        }
    }

    // 기존 등록 목록 및 몬스터 처치 기록 복원
    Instance->ApplyFieldGuideData(FieldGuide);

    // 도감 스탯 보너스 복원
    if (!Instance->RestoreSavedGuideStatBonuses())
    {
        return;
    }

    FieldGuideRestoredPawn = PlayerPawn;

    GetWorldTimerManager().ClearTimer(
        FieldGuideRestoreTimerHandle
    );

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[A7 Guide] Restore Completed")
    );
}

void AA7GameMode::LogContinuePlayerStatus(const TCHAR* CheckPoint)
{
    UWorld* World = GetWorld();

    if (!World)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7 DEBUG] %s - World Missing"),
            CheckPoint);
        return;
    }

    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    APawn* PlayerPawn = IsValid(PC)
        ? PC->GetPawn()
        : nullptr;

    if (!IsValid(PlayerPawn))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7 DEBUG] %s - Player Missing"),
            CheckPoint);
        return;
    }

    UPlayerHealthComponent* Health =
        PlayerPawn->FindComponentByClass<UPlayerHealthComponent>();

    UPotionComponent* Potion =
        PlayerPawn->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Health) || !IsValid(Potion))
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[A7 DEBUG] %s - Health Or Potion Missing"),
            CheckPoint);
        return;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("[A7 DEBUG] %s | HP=%.1f/%.1f | Potion=%d/%d | Pawn=%s"),
        CheckPoint,
        Health->GetCurrentHP(),
        Health->GetMaxHP(),
        Potion->GetRemaining(),
        Potion->GetCapacity(),
        *PlayerPawn->GetName()
    );
}

void AA7GameMode::CheckContinueStatusAfterOneSecond()
{
    LogContinuePlayerStatus(TEXT("AFTER 1 SECOND"));
}

void AA7GameMode::CheckContinueStatusAfterThreeSeconds()
{
    LogContinuePlayerStatus(TEXT("AFTER 3 SECONDS"));
}