#include "StageProgressBridgeComponent.h"

#include "A7FieldGuideComponent.h"
#include "A7GameInstance.h"
#include "A7GameMode.h"
#include "A7GameState.h"

#include "FieldGuideData.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

UStageProgressBridgeComponent::UStageProgressBridgeComponent()
{
    // 매 프레임 실행하지 않고 초기 준비 확인용 타이머만 사용한다.
    PrimaryComponentTick.bCanEverTick = false;
}

void UStageProgressBridgeComponent::BeginPlay()
{
    Super::BeginPlay();

    AA7GameMode* GameMode = Cast<AA7GameMode>(GetOwner());

    if (!IsValid(GameMode))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[StageBridge] Attach This Component To A7GameMode")
        );

        return;
    }

    // 일반 스테이지 A/B만 처리한다.
    // 성소와 보스룸은 각각 별도의 흐름을 사용한다.
    if (GameMode->CurrentStage != EA7StageType::StageA &&
        GameMode->CurrentStage != EA7StageType::StageB)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[StageBridge] Skipped: Current Stage Is Not A Or B")
        );

        return;
    }

    ReadyCheckCount = 0;

    // GameMode의 BeginPlay와 플레이어 초기화가 끝난 다음 확인한다.
    // 0.1초는 준비 완료를 가정하는 지연 시간이 아니라 확인 간격이다.
    GetWorld()->GetTimerManager().SetTimer(
        StageReadyTimerHandle,
        this,
        &UStageProgressBridgeComponent::TryStartAndSyncStage,
        0.1f,
        true
    );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[StageBridge] Waiting For Player And Save Restore")
    );
}

void UStageProgressBridgeComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    // 맵을 떠날 때 이전 맵의 확인 타이머를 정리한다.
    StopChecking();

    Super::EndPlay(EndPlayReason);
}

void UStageProgressBridgeComponent::TryStartAndSyncStage()
{
    UWorld* World = GetWorld();

    if (!IsValid(World))
    {
        return;
    }

    AA7GameMode* GameMode = Cast<AA7GameMode>(GetOwner());

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(World->GetGameInstance());

    if (!IsValid(GameMode) || !IsValid(Instance))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[StageBridge] GameMode Or GameInstance Missing")
        );

        StopChecking();
        return;
    }

    ++ReadyCheckCount;

    if (ReadyCheckCount > MaxReadyChecks)
    {
        // 어떤 복원 상태에서 기다리고 있었는지 함께 출력한다.
        UE_LOG(
            LogTemp,
            Error,
            TEXT(
                "[StageBridge] Ready Check Timed Out "
                "| Continue=%d Health=%d Potion=%d Monster=%d"
            ),
            Instance->bPendingContinueRestore,
            Instance->bPendingHealthRestore,
            Instance->bPendingPotionRestore,
            Instance->bPendingMonsterRestore
        );

        StopChecking();
        return;
    }

    if (!World->HasBegunPlay())
    {
        return;
    }

    AA7GameState* State = World->GetGameState<AA7GameState>();

    APawn* PlayerPawn =
        UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(State) ||
        !IsValid(PlayerPawn) ||
        !PlayerPawn->HasActorBegunPlay())
    {
        return;
    }

    UA7FieldGuideComponent* FieldGuide =
        PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>();

    if (!IsValid(FieldGuide) ||
        !IsValid(FieldGuide->FieldGuideData.Get()))
    {
        return;
    }

    // 불러오기 중에는 복원이 끝나기 전의 도감 상태를 전달하지 않는다.
    // 기존 시스템의 복원 변수를 직접 변경하지 않고 완료를 기다린다.
    if (Instance->bPendingContinueRestore ||
        Instance->bPendingHealthRestore ||
        Instance->bPendingPotionRestore ||
        !Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        return;
    }

    // 저장된 도감 항목이 현재 플레이어에게 실제로 반영됐는지 확인한다.
    // 일반 맵 이동과 저장 불러오기 모두 같은 방식으로 처리한다.
    for (const FName& EntryID : Instance->SavedGuideEntries)
    {
        if (!FieldGuide->IsEntryRegistered(EntryID))
        {
            return;
        }
    }

    // 이미 클리어 기록이 있는 스테이지는 다시 시작하지 않는다.
    if (GameMode->IsStageCompleted(GameMode->CurrentStage))
    {
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[StageBridge] Stage Already Completed")
        );

        StopChecking();
        return;
    }

    // 아직 시작되지 않은 경우에만 기존 시스템의 시작 함수를 호출한다.
    if (State->GetGamePhase() == EA7GamePhase::Waiting)
    {
        GameMode->StartStage();
    }

    // 다른 곳에서 이미 시작했다면 시작 호출을 중복하지 않는다.
    // 시작할 수 없는 상태라면 다음 확인 시점까지 기다린다.
    if (State->GetGamePhase() != EA7GamePhase::Playing &&
        State->GetGamePhase() != EA7GamePhase::Cleared)
    {
        return;
    }

    // 복원된 현재 도감 진행도를 전달한다.
    // 80% 이상일 때의 클리어 판정은 기존 GameMode가 담당한다.
    if (!FieldGuide->SyncCurrentStageProgress())
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[StageBridge] Stage Start And Guide Sync Completed")
    );

    // 이후 새 도감 수집은 기존 FieldGuideComponent가 자동으로 전달한다.
    StopChecking();
}

void UStageProgressBridgeComponent::StopChecking()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(
            StageReadyTimerHandle
        );
    }
}