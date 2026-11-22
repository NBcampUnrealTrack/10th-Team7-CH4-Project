#include "LoadingTransitionSubsystem.h"

#include "A7FieldGuideComponent.h"
#include "A7GameInstance.h"
#include "LoadingFadeWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"

#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

void ULoadingTransitionSubsystem::Initialize(
    FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 맵 이동이 완료됐을 때 새 World를 전달받는다.
    PostLoadMapHandle =
        FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
            this,
            &ULoadingTransitionSubsystem::HandlePostLoadMap
        );
}

void ULoadingTransitionSubsystem::Deinitialize()
{
    FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(
        PostLoadMapHandle
    );

    FinishTransition();

    Super::Deinitialize();
}

bool ULoadingTransitionSubsystem::BeginStageTravel(
    FName LevelName,
    TSubclassOf<ULoadingFadeWidget> WidgetClass)
{
    // 이미 이동 중이거나 로딩 위젯이 없으면 시작하지 않는다.
    if (bTransitionActive || !WidgetClass)
    {
        return false;
    }

    // 성소에서 선택할 수 있는 목적지만 허용한다.
    if (LevelName != FName(TEXT("MainLevel")) &&
        LevelName != FName(TEXT("DesertLevel")) &&
        LevelName != FName(TEXT("boss")))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Unsupported Stage: %s"),
            *LevelName.ToString()
        );

        return false;
    }

    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;

    UA7GameInstance* Instance = Cast<UA7GameInstance>(GI);

    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;

    APawn* Pawn = IsValid(PC) ? PC->GetPawn() : nullptr;

    if (!IsValid(World) ||
        !IsValid(Instance) ||
        !IsValid(PC) ||
        !IsValid(Pawn) ||
        !GI->GetGameViewportClient())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] GameInstance, Player Or Viewport Missing")
        );

        return false;
    }

    // 이 함수는 성소에서 스테이지로 출발할 때만 사용한다.
    if (UGameplayStatics::GetCurrentLevelName(World, true)
        != TEXT("holyplace"))
    {
        return false;
    }

    // UI 표시와 별개로 실제 이동 시에도 보스 해금을 검사한다.
    if (LevelName == FName(TEXT("boss")) &&
        !Instance->IsBossUnlocked())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Boss Locked")
        );

        return false;
    }

    TargetPackageName = FString::Printf(
        TEXT("/Game/Maps/%s"),
        *LevelName.ToString()
    );

    if (!FPackageName::DoesPackageExist(TargetPackageName))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Map Not Found: %s"),
            *TargetPackageName
        );

        return false;
    }

    // 성소에서 불러오면 처리할 몬스터가 없어도
    // 몬스터 복원 대기 상태가 남을 수 있다.
    //
    // 플레이어 복원이 끝났고 처치 기록도 비어 있는 경우에만
    // 기존 시스템의 완료 함수를 호출한다.
    //
    // 처치 기록을 삭제하거나 포션 수량을 변경하지 않는다.
    const bool bCanFinishSanctuaryMonsterRestore =
        Instance->bPendingMonsterRestore &&
        !Instance->bPendingContinueRestore &&
        !Instance->bPendingHealthRestore &&
        !Instance->bPendingPotionRestore &&
        !Instance->bPendingSanctuaryAutoSave &&
        Instance->IsPotionStateRestoredForCurrentPlayer() &&
        Instance->CurrentDeadMonsterIDs.IsEmpty();

    if (bCanFinishSanctuaryMonsterRestore)
    {
        if (Instance->CompleteMonsterRestore())
        {
            UE_LOG(
                LogTemp,
                Log,
                TEXT("[Loading] Sanctuary Monster Restore Finalized")
            );
        }
    }

    // 아직 복원이나 자동 저장이 진행 중이면 이동하지 않는다.
    if (Instance->bPendingContinueRestore ||
        Instance->bPendingMonsterRestore ||
        Instance->bPendingSanctuaryAutoSave)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[Loading] Stage Travel Blocked: System Busy "
                "| Continue=%d Monster=%d AutoSave=%d"
            ),
            Instance->bPendingContinueRestore,
            Instance->bPendingMonsterRestore,
            Instance->bPendingSanctuaryAutoSave
        );

        return false;
    }

    FadeWidgetClass = WidgetClass;

    FadeWidget = CreateWidget<ULoadingFadeWidget>(
        PC,
        FadeWidgetClass
    );

    if (!IsValid(FadeWidget.Get()) ||
        !FadeWidget->IsTransitionReady())
    {
        ClearFadeWidget();

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Loading Widget Bindings Missing")
        );

        return false;
    }

    // 현재 포션 상태를 기존 시스템의 맵 이동 절차로 전달한다.
    if (!Instance->PreparePotionForLevelTravel())
    {
        ClearFadeWidget();

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Potion Travel Preparation Failed")
        );

        return false;
    }

    // 일반 스테이지 재진입에 필요한 몬스터 상태를 준비한다.
    if (!Instance->PrepareMonstersForNormalStageEntry())
    {
        // 이동을 시작하지 못했으므로 포션 이동 예약도 취소한다.
        Instance->CancelPotionLevelTravel();
        ClearFadeWidget();

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Monster Travel Preparation Failed")
        );

        return false;
    }

    // 현재 도감 정보를 다음 맵에서도 사용할 수 있게 보관한다.
    if (UA7FieldGuideComponent* FieldGuide =
        Pawn->FindComponentByClass<UA7FieldGuideComponent>())
    {
        Instance->CaptureFieldGuideData(FieldGuide);
    }

    bTransitionActive = true;
    bWaitingForMap = false;

    FadeWidget->OnCoverFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleCoverFinished
    );

    FadeWidget->AddToViewport(1000);

    // 로딩 중 캐릭터 입력과 이동을 막는다.
    BlockCurrentInput();

    // OP 애니메이션이 끝나면 실제 맵 이동을 실행한다.
    FadeWidget->PlayCover();

    return true;
}

void ULoadingTransitionSubsystem::BlockCurrentInput()
{
    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;

    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;

    if (!IsValid(PC))
    {
        return;
    }

    // 같은 Controller에 입력 잠금이 중복 누적되지 않게 한다.
    if (BlockedController.Get() != PC)
    {
        PC->SetIgnoreMoveInput(true);
        PC->SetIgnoreLookInput(true);

        BlockedController = PC;
    }

    if (APawn* Pawn = PC->GetPawn())
    {
        if (UPawnMovementComponent* Movement =
            Pawn->GetMovementComponent())
        {
            Movement->StopMovementImmediately();
        }
    }

    FInputModeUIOnly InputMode;

    if (IsValid(FadeWidget.Get()))
    {
        InputMode.SetWidgetToFocus(FadeWidget->TakeWidget());
    }

    PC->SetInputMode(InputMode);
    PC->bShowMouseCursor = false;
}

void ULoadingTransitionSubsystem::RestoreCurrentInput()
{
    // 이 서브시스템에서 추가한 입력 잠금을 해제한다.
    if (APlayerController* PC = BlockedController.Get())
    {
        PC->SetIgnoreMoveInput(false);
        PC->SetIgnoreLookInput(false);
    }

    BlockedController.Reset();

    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;

    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;

    if (IsValid(PC))
    {
        FInputModeGameOnly InputMode;

        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }
}

void ULoadingTransitionSubsystem::ShowStaticCover()
{
    UGameInstance* GI = GetGameInstance();

    UGameViewportClient* Viewport = GI
        ? GI->GetGameViewportClient()
        : nullptr;

    if (!Viewport || !IsValid(FadeWidget.Get()))
    {
        return;
    }

    // 로딩 위젯에 설정된 캐릭터 이미지와 텍스트를 가져온다.
    CharacterBrush = FSlateBrush();
    LoadingText = FText::FromString(TEXT("Now Loading..."));

    if (UImage* CharacterImage = Cast<UImage>(
        FadeWidget->GetWidgetFromName(TEXT("IM_Character"))))
    {
        CharacterBrush = CharacterImage->GetBrush();
    }

    if (UTextBlock* Text = Cast<UTextBlock>(
        FadeWidget->GetWidgetFromName(TEXT("T_Loading"))))
    {
        LoadingText = Text->GetText();
    }

    // 맵 이동 중 기존 World의 UMG가 제거되어도
    // 검은 화면이 유지되도록 Viewport에 Slate 화면을 표시한다.
    StaticCover =
        SNew(SOverlay)

        + SOverlay::Slot()
        [
            SNew(SBorder)
                .BorderImage(
                    FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))
                )
                .BorderBackgroundColor(FLinearColor::Black)
        ]

        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Bottom)
        .Padding(FMargin(40.0f))
        [
            SNew(SHorizontalBox)

                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(VAlign_Center)
                .Padding(FMargin(0.0f, 0.0f, 16.0f, 0.0f))
                [
                    SNew(STextBlock)
                        .Text(LoadingText)
                        .ColorAndOpacity(FLinearColor::White)
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                [
                    SNew(SImage)
                        .Image(&CharacterBrush)
                ]
        ];

    Viewport->AddViewportWidgetContent(
        StaticCover.ToSharedRef(),
        10000
    );

    CoverViewport = Viewport;
}

void ULoadingTransitionSubsystem::RemoveStaticCover()
{
    if (StaticCover.IsValid())
    {
        if (UGameViewportClient* Viewport = CoverViewport.Get())
        {
            Viewport->RemoveViewportWidgetContent(
                StaticCover.ToSharedRef()
            );
        }

        StaticCover.Reset();
    }

    CoverViewport.Reset();
}

void ULoadingTransitionSubsystem::HandleCoverFinished()
{
    if (!bTransitionActive || bWaitingForMap)
    {
        return;
    }

    // 기존 로딩 위젯을 제거하기 전에 검은 덮개부터 표시한다.
    ShowStaticCover();

    ClearFadeWidget();
    RestoreCurrentInput();

    bWaitingForMap = true;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Opening Stage: %s"),
        *TargetPackageName
    );

    UGameplayStatics::OpenLevel(
        GetGameInstance(),
        FName(*TargetPackageName)
    );
}

void ULoadingTransitionSubsystem::HandlePostLoadMap(
    UWorld* LoadedWorld)
{
    if (!bTransitionActive ||
        !bWaitingForMap ||
        !IsValid(LoadedWorld) ||
        LoadedWorld->GetGameInstance() != GetGameInstance())
    {
        return;
    }

    // 다른 맵의 로딩 완료 알림은 처리하지 않는다.
    if (LoadedWorld->GetOutermost()->GetName()
        != TargetPackageName)
    {
        // PIE에서는 맵 이름에 접두사가 붙으므로
        // 접두사를 제거한 짧은 이름으로도 비교한다.
        const FString ExpectedName =
            FPackageName::GetShortName(TargetPackageName);

        if (UGameplayStatics::GetCurrentLevelName(
            LoadedWorld, true) != ExpectedName)
        {
            return;
        }
    }

    bWaitingForMap = false;
    DestinationWorld = LoadedWorld;
    ReadyAttemptCount = 0;

    // 새 맵의 Controller 입력도 잠근다.
    BlockCurrentInput();

    // 맵이 열린 뒤 플레이어와 포션 복원이 끝났는지 확인한다.
    LoadedWorld->GetTimerManager().SetTimer(
        ReadyTimerHandle,
        this,
        &ULoadingTransitionSubsystem::CheckDestinationReady,
        0.1f,
        true
    );
}

void ULoadingTransitionSubsystem::CheckDestinationReady()
{
    UWorld* World = DestinationWorld.Get();

    if (!bTransitionActive || !IsValid(World))
    {
        return;
    }

    BlockCurrentInput();

    // 준비 상태가 끝나지 않을 경우 무한 대기를 방지한다.
    ++ReadyAttemptCount;

    if (ReadyAttemptCount > 300)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Destination Readiness Timed Out")
        );

        FinishTransition();
        return;
    }

    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    if (!World->HasBegunPlay() ||
        !IsValid(PC) ||
        !IsValid(PC->GetPawn()) ||
        !IsValid(Instance))
    {
        return;
    }

    // 기존 시스템이 새 플레이어의 포션 복원을 끝낼 때까지 기다린다.
    if (Instance->bPendingPotionRestore ||
        !Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        return;
    }

    // 일반 Level Streaming의 상태 변경이 끝날 때까지 기다린다.
    for (ULevelStreaming* Streaming : World->GetStreamingLevels())
    {
        if (IsValid(Streaming) &&
            Streaming->IsStreamingStatePending())
        {
            return;
        }
    }

    World->GetTimerManager().ClearTimer(ReadyTimerHandle);

    // 목적지의 새 Controller를 소유자로 로딩 위젯을 다시 만든다.
    FadeWidget = CreateWidget<ULoadingFadeWidget>(
        PC,
        FadeWidgetClass
    );

    if (!IsValid(FadeWidget.Get()) ||
        !FadeWidget->IsTransitionReady())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Destination Fade Widget Failed")
        );

        FinishTransition();
        return;
    }

    FadeWidget->AddToViewport(1000);
    FadeWidget->ShowCovered();

    FadeWidget->OnRevealFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleRevealFinished
    );

    // 새 UMG가 검은 화면을 덮은 다음 임시 Slate 덮개를 제거한다.
    RemoveStaticCover();

    BlockCurrentInput();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Destination Ready - Playing ED")
    );

    FadeWidget->PlayReveal();
}

void ULoadingTransitionSubsystem::HandleRevealFinished()
{
    FinishTransition();
}

void ULoadingTransitionSubsystem::ClearFadeWidget()
{
    if (IsValid(FadeWidget.Get()))
    {
        FadeWidget->OnCoverFinished.RemoveDynamic(
            this,
            &ULoadingTransitionSubsystem::HandleCoverFinished
        );

        FadeWidget->OnRevealFinished.RemoveDynamic(
            this,
            &ULoadingTransitionSubsystem::HandleRevealFinished
        );

        FadeWidget->StopAllAnimations();
        FadeWidget->RemoveFromParent();
    }

    FadeWidget = nullptr;
}

void ULoadingTransitionSubsystem::FinishTransition()
{
    bTransitionActive = false;
    bWaitingForMap = false;

    if (UWorld* World = DestinationWorld.Get())
    {
        World->GetTimerManager().ClearTimer(ReadyTimerHandle);
    }

    ClearFadeWidget();
    RemoveStaticCover();
    RestoreCurrentInput();

    DestinationWorld.Reset();
    FadeWidgetClass = nullptr;
    TargetPackageName.Empty();
}