#include "BossEndingBridgeComponent.h"

#include "A7GameInstance.h"
#include "A7GameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HealthComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "MonsterBossMage.h"

#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"


UBossEndingBridgeComponent::UBossEndingBridgeComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UBossEndingBridgeComponent::BeginPlay()
{
    Super::BeginPlay();

    AA7GameMode* GM = Cast<AA7GameMode>(GetOwner());

    // 보스룸 GameMode에 붙였을 때만 실행한다.
    if (!IsValid(GM) ||
        GM->CurrentStage != EA7StageType::Boss)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[BossEnding] Owner Must Be Boss GameMode"));
        return;
    }

    // BeginPlay 순서와 불러오기 처리를 고려하여 준비를 기다린다.
    GetWorld()->GetTimerManager().SetTimer(
        ConnectTimer,
        this,
        &UBossEndingBridgeComponent::TryConnectBoss,
        0.1f,
        true);
}

void UBossEndingBridgeComponent::TryConnectBoss()
{
    UWorld* World = GetWorld();
    AA7GameMode* GM = Cast<AA7GameMode>(GetOwner());

    UA7GameInstance* GI = World
        ? Cast<UA7GameInstance>(World->GetGameInstance())
        : nullptr;

    if (!IsValid(World) || !IsValid(GM) || !IsValid(GI))
    {
        return;
    }

    if (!World->HasBegunPlay())
    {
        return;
    }

    // 플레이어와 저장 데이터 복원이 끝날 때까지 기다린다.
    APawn* Player = UGameplayStatics::GetPlayerPawn(World, 0);

    if (!IsValid(Player) ||
        !Player->HasActorBegunPlay() ||
        GI->bPendingContinueRestore ||
        GI->bPendingHealthRestore ||
        GI->bPendingPotionRestore ||
        !GI->IsPotionStateRestoredForCurrentPlayer())
    {
        return;
    }

    // A와 B의 클리어 조건을 기존 시스템으로 확인한다.
    if (!GM->CanEnterBossStage())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[BossEnding] Boss Stage Locked"));

        World->GetTimerManager().ClearTimer(ConnectTimer);
        return;
    }

    // 이미 최종 완료된 데이터에서는 중복 클리어를 실행하지 않는다.
    if (GI->IsGameCompleted())
    {
        World->GetTimerManager().ClearTimer(ConnectTimer);

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[BossEnding] Game Already Completed"));
        return;
    }

    // 배치된 MonsterBossMage 또는 자식 Blueprint를 찾는다.
    for (TActorIterator<AMonsterBossMage> It(World); It; ++It)
    {
        AMonsterBossMage* Boss = *It;

        if (!IsValid(Boss) ||
            Boss->IsActorBeingDestroyed() ||
            !Boss->HasActorBegunPlay())
        {
            continue;
        }

        UHealthComponent* Health =
            Boss->FindComponentByClass<UHealthComponent>();

        if (!IsValid(Health))
        {
            continue;
        }

        // 클리어 함수는 Playing 상태에서만 동작하므로 먼저 시작한다.
        if (!GM->IsStagePlaying())
        {
            GM->StartBossStage();
        }

        if (!GM->IsStagePlaying())
        {
            return;
        }

        BossHealth = Health;

        BossHealth->OnDeath.AddUniqueDynamic(
            this,
            &UBossEndingBridgeComponent::HandleBossDeath);

        World->GetTimerManager().ClearTimer(ConnectTimer);

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[BossEnding] Connected: %s"),
            *Boss->GetName());

        // 연결 전에 체력이 0이 된 경우도 처리한다.
        if (BossHealth->IsDead())
        {
            HandleBossDeath(nullptr);
        }

        return;
    }
}

void UBossEndingBridgeComponent::HandleBossDeath(
    AController* Killer)
{
    if (bEndingRequested)
    {
        return;
    }

    UWorld* World = GetWorld();
    AA7GameMode* GM = Cast<AA7GameMode>(GetOwner());

    UA7GameInstance* GI = World
        ? Cast<UA7GameInstance>(World->GetGameInstance())
        : nullptr;

    if (!IsValid(World) || !IsValid(GM) || !IsValid(GI))
    {
        return;
    }

    // 경로가 잘못되었다면 이동하지 않고 오류를 남긴다.
    if (EndingLevelName.IsNone() ||
        !FPackageName::DoesPackageExist(
            EndingLevelName.ToString()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[BossEnding] Ending Map Missing: %s"),
            *EndingLevelName.ToString());
        return;
    }

    // 팀원의 기존 클리어 함수를 사용한다.
    GM->ReceiveBossDefeated();

    if (!GI->IsGameCompleted())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[BossEnding] Final Clear Was Not Accepted"));
        return;
    }

    bEndingRequested = true;

    // 사망 연출 동안 플레이어의 추가 조작을 막는다.
    // 월드를 일시정지하지 않아 사망 애니메이션과 타이머는 진행된다.
    if (APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0))
    {
        PC->StopMovement();

        PC->StopMovement();

        // 엔딩까지 이동·시점 입력을 차단한다.
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);

        if (ACharacter* PlayerCharacter =
            Cast<ACharacter>(PC->GetPawn()))
        {
            // 진행 중인 공격·회피 몽타주를 중단한다.
            PlayerCharacter->StopAnimMontage();

            // 남아 있는 이동 입력을 제거한다.
            PlayerCharacter->ConsumeMovementInputVector();

            if (UCharacterMovementComponent* Movement =
                PlayerCharacter->GetCharacterMovement())
            {
                // 현재 속도를 제거하고 이동 기능 자체를 중단한다.
                Movement->StopMovementImmediately();
                Movement->DisableMovement();
            }
        }

        PC->SetInputMode(FInputModeUIOnly());
        PC->bShowMouseCursor = false;
    }

    World->GetTimerManager().SetTimer(
        EndingTimer,
        this,
        &UBossEndingBridgeComponent::OpenEnding,
        FMath::Max(EndingDelay, 0.1f),
        false);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[BossEnding] Boss Defeated - Ending In %.1f Seconds"),
        EndingDelay);
}

void UBossEndingBridgeComponent::OpenEnding()
{
    UE_LOG(
        LogTemp,
        Log,
        TEXT("[BossEnding] Opening Ending"));

    UGameplayStatics::OpenLevel(this, EndingLevelName);
}

void UBossEndingBridgeComponent::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(ConnectTimer);
        World->GetTimerManager().ClearTimer(EndingTimer);
    }

    if (IsValid(BossHealth.Get()))
    {
        BossHealth->OnDeath.RemoveDynamic(
            this,
            &UBossEndingBridgeComponent::HandleBossDeath);
    }

    BossHealth = nullptr;

    Super::EndPlay(EndPlayReason);
}