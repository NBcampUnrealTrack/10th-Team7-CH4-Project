#include "LoadingTransitionSubsystem.h"

#include "A7FieldGuideComponent.h"
#include "A7GameInstance.h"
#include "A7GameMode.h"
#include "LoadingFadeWidget.h"

#include "Blueprint/WidgetLayoutLibrary.h"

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

#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"

#include "WorldPartition/WorldPartitionSubsystem.h"

#include "MonsterBase.h"
#include "EngineUtils.h"

void ULoadingTransitionSubsystem::Initialize(
    FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 맵 이동 완료 알림을 받는다.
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

    // 일반 스테이지 선택 이동은 성소에서만 허용한다.
    if (UGameplayStatics::GetCurrentLevelName(World, true)
        != TEXT("holyplace"))
    {
        return false;
    }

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

    // 성소에서 불러온 뒤 처리할 몬스터 기록이 없다면
    // 남아 있는 몬스터 복원 대기를 완료한다.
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
        FadeWidgetClass = nullptr;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Loading Widget Bindings Missing")
        );

        return false;
    }

    // 기존 시스템의 포션 이동 준비를 사용한다.
    if (!Instance->PreparePotionForLevelTravel())
    {
        ClearFadeWidget();
        FadeWidgetClass = nullptr;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Potion Travel Preparation Failed")
        );

        return false;
    }

    // 성소에서 일반 스테이지로 다시 들어갈 몬스터 상태를 준비한다.
    if (!Instance->PrepareMonstersForNormalStageEntry())
    {
        Instance->CancelPotionLevelTravel();

        ClearFadeWidget();
        FadeWidgetClass = nullptr;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Monster Travel Preparation Failed")
        );

        return false;
    }

    if (UA7FieldGuideComponent* FieldGuide =
        Pawn->FindComponentByClass<UA7FieldGuideComponent>())
    {
        Instance->CaptureFieldGuideData(FieldGuide);
    }

    // 이전 메뉴 이동 종류가 남지 않게 초기화한다.
    bReturningToSanctuary = false;
    bLoadingSavedGame = false;

    bTransitionActive = true;
    bWaitingForMap = false;

    DestinationReadySince = -1.0;

    FadeWidget->OnCoverFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleCoverFinished
    );

    FadeWidget->AddToViewport(1000);

    BlockCurrentInput();

    FadeWidget->PlayCover();

    return true;
}

bool ULoadingTransitionSubsystem::BeginSanctuaryReturn(
    TSubclassOf<ULoadingFadeWidget> WidgetClass)
{
    return BeginMenuTransition(WidgetClass, false);
}

bool ULoadingTransitionSubsystem::BeginSavedGameLoad(
    TSubclassOf<ULoadingFadeWidget> WidgetClass)
{
    return BeginMenuTransition(WidgetClass, true);
}

bool ULoadingTransitionSubsystem::BeginMenuTransition(
    TSubclassOf<ULoadingFadeWidget> WidgetClass,
    bool bLoadSave)
{
    if (bTransitionActive || !WidgetClass)
    {
        return false;
    }

    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;

    UA7GameInstance* Instance = Cast<UA7GameInstance>(GI);

    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;

    APawn* Pawn = IsValid(PC) ? PC->GetPawn() : nullptr;

    // 타이틀에서 불러올 때는 Pawn이 없어도 된다.
    if (!IsValid(World) ||
        !IsValid(Instance) ||
        !IsValid(PC) ||
        !GI->GetGameViewportClient())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Menu Transition: Required Object Missing")
        );

        return false;
    }

    // 성소 복귀는 현재 플레이어가 있어야 한다.
    if (!bLoadSave && !IsValid(Pawn))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Sanctuary Return: Player Missing")
        );

        return false;
    }

    // 기존 복원이나 자동 저장이 진행 중이면 기다린다.
    if (Instance->bPendingContinueRestore ||
        Instance->bPendingHealthRestore ||
        Instance->bPendingPotionRestore ||
        Instance->bPendingSanctuaryAutoSave)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Menu Transition Blocked: Restore Or Save Pending")
        );

        return false;
    }

    // Pawn이 있는 인게임에서만 현재 포션 복원 상태를 검사한다.
    // Pawn이 없는 타이틀에서는 이 검사를 건너뛴다.
    if (IsValid(Pawn) &&
        !Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Menu Transition Blocked: Player Potion Not Ready")
        );

        return false;
    }

    UA7FieldGuideComponent* FieldGuide = nullptr;

    if (bLoadSave)
    {
        // 저장 데이터 적용은 OP 종료 이후에 실행한다.
        if (!Instance->DoesSaveExist())
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Loading] Load Failed: No Save Data")
            );

            return false;
        }
    }
    else
    {
        AA7GameMode* GameMode =
            World->GetAuthGameMode<AA7GameMode>();

        if (!IsValid(GameMode) ||
            GameMode->SanctuaryLevelName != FName(TEXT("holyplace")) ||
            !FPackageName::DoesPackageExist(
                TEXT("/Game/Maps/holyplace")))
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Loading] Sanctuary Map Or GameMode Setting Invalid")
            );

            return false;
        }

        FieldGuide =
            Pawn->FindComponentByClass<UA7FieldGuideComponent>();

        if (!IsValid(FieldGuide))
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Loading] Sanctuary Return: FieldGuide Missing")
            );

            return false;
        }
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
        FadeWidgetClass = nullptr;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Menu Loading Widget Bindings Missing")
        );

        return false;
    }

    if (!bLoadSave)
    {
        // 성소로 가져갈 포션·도감 데이터를 보관한다.
        // 재충전과 자동 저장은 성소 GameMode가 처리한다.
        if (!Instance->PreparePotionForLevelTravel())
        {
            ClearFadeWidget();
            FadeWidgetClass = nullptr;

            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Loading] Sanctuary Return: Potion Preparation Failed")
            );

            return false;
        }

        Instance->CaptureFieldGuideData(FieldGuide);
    }

    bReturningToSanctuary = !bLoadSave;
    bLoadingSavedGame = bLoadSave;

    bTransitionActive = true;
    bWaitingForMap = false;

    DestinationReadySince = -1.0;

    // 불러오기의 목적지는 기존 ContinueSavedGame이 결정한다.
    TargetPackageName = bLoadSave
        ? FString()
        : FString(TEXT("/Game/Maps/holyplace"));

    FadeWidget->OnCoverFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleCoverFinished
    );

    FadeWidget->AddToViewport(1000);

    // 메뉴의 일시정지를 해제해도 캐릭터는 움직이지 않도록 잠근다.
    BlockCurrentInput();

    UGameplayStatics::SetGamePaused(World, false);

    FadeWidget->PlayCover();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Menu Transition Started: %s"),
        bLoadSave ? TEXT("Load Save") : TEXT("Return To Sanctuary")
    );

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
        InputMode.SetWidgetToFocus(
            FadeWidget->TakeWidget()
        );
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

    RemoveStaticCover();

    // WBP의 실제 표시 좌표를 임시 Slate 화면의 좌표로 변환한다.
    const FGeometry ViewportGeometry =
        UWidgetLayoutLibrary::GetViewportWidgetGeometry(
            FadeWidget.Get()
        );

    const auto ReadDisplayGeometry =
        [&ViewportGeometry](
            UWidget* Widget,
            FVector2D& Position,
            FVector2D& LocalSize,
            FVector2D& DisplaySize
            ) -> bool
    {
        if (!IsValid(Widget) ||
            Widget->GetVisibility() == ESlateVisibility::Hidden ||
            Widget->GetVisibility() == ESlateVisibility::Collapsed)
        {
            return false;
        }

        const FGeometry Geometry =
            Widget->GetCachedGeometry();

        LocalSize = Geometry.GetLocalSize();

        if (LocalSize.X <= KINDA_SMALL_NUMBER ||
            LocalSize.Y <= KINDA_SMALL_NUMBER)
        {
            return false;
        }

        Position = ViewportGeometry.AbsoluteToLocal(
            Geometry.LocalToAbsolute(
                FVector2D::ZeroVector
            )
        );

        const FVector2D Right =
            ViewportGeometry.AbsoluteToLocal(
                Geometry.LocalToAbsolute(
                    FVector2D(LocalSize.X, 0.0f)
                )
            );

        const FVector2D Bottom =
            ViewportGeometry.AbsoluteToLocal(
                Geometry.LocalToAbsolute(
                    FVector2D(0.0f, LocalSize.Y)
                )
            );

        DisplaySize = FVector2D(
            (Right - Position).Size(),
            (Bottom - Position).Size()
        );

        return
            DisplaySize.X > KINDA_SMALL_NUMBER &&
            DisplaySize.Y > KINDA_SMALL_NUMBER;
    };

    TSharedRef<SConstraintCanvas> ContentCanvas =
        SNew(SConstraintCanvas);

    UImage* CharacterImage = Cast<UImage>(
        FadeWidget->GetWidgetFromName(TEXT("IM_Character"))
    );

    FVector2D ImagePosition = FVector2D::ZeroVector;
    FVector2D ImageLocalSize = FVector2D::ZeroVector;
    FVector2D ImageDisplaySize = FVector2D::ZeroVector;

    const bool bImageReady = ReadDisplayGeometry(
        CharacterImage,
        ImagePosition,
        ImageLocalSize,
        ImageDisplaySize
    );

    if (bImageReady)
    {
        CharacterBrush = CharacterImage->GetBrush();

        // 이미지 원본 크기 대신 WBP의 실제 표시 크기를 사용한다.
        ContentCanvas->AddSlot()
            .Anchors(FAnchors(0.0f, 0.0f))
            .Alignment(FVector2D::ZeroVector)
            .Offset(
                FMargin(
                    ImagePosition.X,
                    ImagePosition.Y,
                    ImageDisplaySize.X,
                    ImageDisplaySize.Y
                )
            )
            .AutoSize(false)
            .ZOrder(0.0f)
            [
                SNew(SImage)
                    .Image(&CharacterBrush)
                    .ColorAndOpacity(
                        CharacterImage->GetColorAndOpacity()
                    )
                    .RenderOpacity(
                        CharacterImage->GetRenderOpacity()
                    )
            ];
    }

    UTextBlock* Text = Cast<UTextBlock>(
        FadeWidget->GetWidgetFromName(TEXT("T_Loading"))
    );

    FVector2D TextPosition = FVector2D::ZeroVector;
    FVector2D TextLocalSize = FVector2D::ZeroVector;
    FVector2D TextDisplaySize = FVector2D::ZeroVector;

    const bool bTextReady = ReadDisplayGeometry(
        Text,
        TextPosition,
        TextLocalSize,
        TextDisplaySize
    );

    if (bTextReady)
    {
        LoadingText = Text->GetText();

        // 폰트 크기·서체·외곽선 설정을 복사한다.
        LoadingFont = Text->GetFont();

        ContentCanvas->AddSlot()
            .Anchors(FAnchors(0.0f, 0.0f))
            .Alignment(FVector2D::ZeroVector)
            .Offset(
                FMargin(
                    TextPosition.X,
                    TextPosition.Y,
                    TextDisplaySize.X,
                    TextDisplaySize.Y
                )
            )
            .AutoSize(false)
            .ZOrder(1.0f)
            [
                // 원래 텍스트 영역에 실제 표시 배율을 적용한다.
                SNew(SScaleBox)
                    .Stretch(EStretch::Fill)
                    [
                        SNew(SBox)
                            .WidthOverride(TextLocalSize.X)
                            .HeightOverride(TextLocalSize.Y)
                            [
                                SNew(STextBlock)
                                    .Text(LoadingText)
                                    .Font(LoadingFont)
                                    .ColorAndOpacity(
                                        Text->GetColorAndOpacity()
                                    )
                                    .ShadowOffset(
                                        Text->GetShadowOffset()
                                    )
                                    .ShadowColorAndOpacity(
                                        Text->GetShadowColorAndOpacity()
                                    )
                                    .RenderOpacity(
                                        Text->GetRenderOpacity()
                                    )
                            ]
                    ]
            ];
    }

    if (!bImageReady || !bTextReady)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[Loading] Cover Geometry Missing "
                "| Image=%d Text=%d"
            ),
            bImageReady,
            bTextReady
        );
    }

    // 맵이 바뀌어도 유지할 검은 배경과 고정 이미지·텍스트.
    StaticCover =
        SNew(SOverlay)

        + SOverlay::Slot()
        [
            SNew(SBorder)
                .Padding(FMargin(0.0f))
                .BorderImage(
                    FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"))
                )
                .BorderBackgroundColor(FLinearColor::Black)
        ]

        + SOverlay::Slot()
        [
            ContentCanvas
        ];

    Viewport->AddViewportWidgetContent(
        StaticCover.ToSharedRef(),
        10000
    );

    CoverViewport = Viewport;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Static Cover Layout Copied From WBP")
    );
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

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    if (!IsValid(Instance))
    {
        FinishTransition();
        return;
    }

    // 기존 UMG가 맵 이동으로 제거되기 전에
    // 크기와 폰트를 복사한 임시 화면을 표시한다.
    ShowStaticCover();

    ClearFadeWidget();

    // 이전 Controller에 추가했던 입력 잠금을 정리한다.
    RestoreCurrentInput();

    if (APlayerController* PC =
        UGameplayStatics::GetPlayerController(GetGameInstance(), 0))
    {
        FInputModeUIOnly InputMode;

        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }

    bWaitingForMap = true;

    // 화면을 완전히 가린 뒤 기존 사망 복귀 처리를 실행한다.
    if (bRespawningToSanctuary)
    {
        UWorld* World = GetGameInstance()->GetWorld();
        APlayerController* PC = World
            ? UGameplayStatics::GetPlayerController(World, 0)
            : nullptr;
        AA7GameMode* GM = World
            ? World->GetAuthGameMode<AA7GameMode>()
            : nullptr;

        // 기존 함수가 포션·도감 보존과 성소 자동저장을 준비한다.
        if (!IsValid(GM) || !IsValid(PC) ||
            !GM->TravelToSanctuaryForRespawn(PC))
        {
            if (IsValid(GM) && IsValid(PC))
            {
                GM->CancelPlayerRespawn(PC);
            }

            UE_LOG(LogTemp, Error,
                TEXT("[Loading] Respawn Travel Failed"));

            FinishTransition();

            // 이동 실패 시 사망한 캐릭터의 월드를 정지한다.
            if (IsValid(World))
            {
                UGameplayStatics::SetGamePaused(World, true);
            }
        }

        // 아래의 일반 OpenLevel이 중복 실행되지 않도록 한다.
        return;
    }

    if (bLoadingSavedGame)
    {
        // 불러오기 목적지는 기존 시스템이 결정한다.
        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Loading] Covered - Requesting Saved Game")
        );

        if (!Instance->ContinueSavedGame())
        {
            UE_LOG(
                LogTemp,
                Error,
                TEXT("[Loading] ContinueSavedGame Failed")
            );

            FinishTransition();
        }

        return;
    }

    if (bStartingNewGame)
    {
        // 새 게임 초기화도 화면이 검게 덮인 뒤 실행한다.
        // 실제 데이터 초기화는 기존 GameInstance가 담당한다.
        Instance->StartNewGame();

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Loading] Covered - New Game Initialized")
        );
    }
    else if (bReturningToSanctuary)
    {
        // 성소 복귀 후 기존 GameMode가 재충전·자동 저장을 실행한다.
        Instance->bPendingSanctuaryAutoSave = true;

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Loading] Covered - Returning To Sanctuary")
        );
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Opening Map: %s"),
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

    FString ExpectedName;

    if (bLoadingSavedGame)
    {
        UA7GameInstance* Instance =
            Cast<UA7GameInstance>(GetGameInstance());

        if (!IsValid(Instance) ||
            Instance->SavedLevelName.IsEmpty())
        {
            return;
        }

        ExpectedName = FPackageName::GetShortName(
            Instance->SavedLevelName
        );
    }
    else
    {
        ExpectedName = FPackageName::GetShortName(
            TargetPackageName
        );
    }

    const FString LoadedName =
        UGameplayStatics::GetCurrentLevelName(
            LoadedWorld,
            true
        );

    if (LoadedName != ExpectedName)
    {
        return;
    }

    bWaitingForMap = false;

    DestinationWorld = LoadedWorld;
    DestinationReadySince = -1.0;
    ReadyAttemptCount = 0;

    BlockCurrentInput();

    LoadedWorld->GetTimerManager().SetTimer(
        ReadyTimerHandle,
        this,
        &ULoadingTransitionSubsystem::CheckDestinationReady,
        0.1f,
        true
    );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Destination Loaded: %s - Waiting For Restore"),
        *LoadedName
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

    ++ReadyAttemptCount;

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    APlayerController* PC =
        UGameplayStatics::GetPlayerController(World, 0);

    APawn* Pawn = IsValid(PC) ? PC->GetPawn() : nullptr;

    // 조건이 깨지면 연속 준비 시간도 초기화한다.
    const auto WaitForNextCheck = [this]()
    {
        DestinationReadySince = -1.0;
    };

    // 준비가 오래 걸려도 화면을 강제로 걷지 않는다.
    // 대기 상태만 주기적으로 로그에 남긴다.
    if (ReadyAttemptCount % 300 == 0 && IsValid(Instance))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT(
                "[Loading] Still Waiting "
                "| Continue=%d Health=%d Potion=%d "
                "Monster=%d AutoSave=%d"
            ),
            Instance->bPendingContinueRestore,
            Instance->bPendingHealthRestore,
            Instance->bPendingPotionRestore,
            Instance->bPendingMonsterRestore,
            Instance->bPendingSanctuaryAutoSave
        );
    }

    if (!World->HasBegunPlay() ||
        !IsValid(Instance) ||
        !IsValid(PC) ||
        !IsValid(Pawn) ||
        !Pawn->HasActorBegunPlay())
    {
        WaitForNextCheck();
        return;
    }

    // 플레이어 위치·체력·포션과 성소 자동 저장 완료를 기다린다.
    if (Instance->bPendingContinueRestore ||
        Instance->bPendingHealthRestore ||
        Instance->bPendingPotionRestore ||
        Instance->bPendingSanctuaryAutoSave ||
        !Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        WaitForNextCheck();
        return;
    }

    UA7FieldGuideComponent* FieldGuide =
        Pawn->FindComponentByClass<UA7FieldGuideComponent>();

    if (!IsValid(FieldGuide) || !FieldGuide->FieldGuideData)
    {
        WaitForNextCheck();
        return;
    }

    // 저장된 도감 정보가 실제 플레이어에 반영됐는지 확인한다.
    for (const FName& EntryID : Instance->SavedGuideEntries)
    {
        if (!FieldGuide->IsEntryRegistered(EntryID))
        {
            WaitForNextCheck();
            return;
        }
    }


    // 일반 서브레벨의 로딩·표시 변경 완료를 확인한다.
    for (ULevelStreaming* Streaming : World->GetStreamingLevels())
    {
        if (IsValid(Streaming) &&
            Streaming->IsStreamingStatePending())
        {
            WaitForNextCheck();
            return;
        }
    }

    // World Partition을 사용하는 맵도 확인한다.
    if (UWorldPartitionSubsystem* Partition =
        World->GetSubsystem<UWorldPartitionSubsystem>())
    {
        if (!Partition->IsAllStreamingCompleted())
        {
            WaitForNextCheck();
            return;
        }
    }

    // 맵 스트리밍이 끝난 뒤 몬스터 사망 상태 복원을 확인한다.
    if (bLoadingSavedGame && Instance->bPendingMonsterRestore)
    {
        const FName StageID(
            *UGameplayStatics::GetCurrentLevelName(World, true));

        for (TActorIterator<AMonsterBase> It(World); It; ++It)
        {
            AMonsterBase* Monster = *It;

            // 이미 제거 중인 몬스터는 복원이 적용된 것으로 본다.
            if (!IsValid(Monster) ||
                Monster->IsActorBeingDestroyed())
            {
                continue;
            }

            const FName InstanceID =
                Monster->GetMonsterInstanceID();

            if (InstanceID.IsNone())
            {
                continue;
            }

            // MonsterBase가 사용하는 것과 같은 저장용 ID를 만든다.
            const FName RecordID =
                Instance->MakeStageMonsterID(StageID, InstanceID);

            // 저장상 죽은 몬스터가 아직 월드에 남아 있으면 기다린다.
            if (Instance->IsMonsterDead(RecordID))
            {
                WaitForNextCheck();
                return;
            }
        }

        // 저장상 죽은 몬스터가 현재 로드된 월드에서 제거되었다.
        // 살아 있어야 하는 몬스터는 그대로 유지한다.
        if (!Instance->CompleteMonsterRestore())
        {
            WaitForNextCheck();
            return;
        }

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Loading] Monster Restore Verified"));
    }

    // 이 아래의 기존 준비 시간 검사와 ED 재생 코드는 유지한다.

    // 모든 조건이 0.5초 동안 유지된 뒤 ED를 실행한다.
    const double Now = World->GetRealTimeSeconds();

    if (DestinationReadySince < 0.0)
    {
        DestinationReadySince = Now;
        return;
    }

    if (Now - DestinationReadySince < 0.5)
    {
        return;
    }

    World->GetTimerManager().ClearTimer(
        ReadyTimerHandle
    );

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
            TEXT("[Loading] Reveal Widget Failed - Keeping Cover")
        );

        return;
    }

    FadeWidget->AddToViewport(1000);
    FadeWidget->ShowCovered();

    FadeWidget->OnRevealFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleRevealFinished
    );

    // 새 로딩 UMG가 덮은 다음 임시 화면을 제거한다.
    RemoveStaticCover();

    BlockCurrentInput();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Restore And Streaming Ready - Playing ED")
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

    // 이동 종류가 다음 요청에 남지 않게 초기화한다.
    bReturningToSanctuary = false;
    bLoadingSavedGame = false;
    bStartingNewGame = false;
    bRespawningToSanctuary = false;

    DestinationReadySince = -1.0;
    ReadyAttemptCount = 0;

    if (UWorld* World = DestinationWorld.Get())
    {
        World->GetTimerManager().ClearTimer(
            ReadyTimerHandle
        );
    }

    ClearFadeWidget();
    RemoveStaticCover();
    RestoreCurrentInput();

    DestinationWorld.Reset();

    FadeWidgetClass = nullptr;
    TargetPackageName.Empty();
}

bool ULoadingTransitionSubsystem::BeginNewGame(
    TSoftObjectPtr<UWorld> DestinationLevel,
    TSubclassOf<ULoadingFadeWidget> WidgetClass)
{
    if (bTransitionActive)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] New Game Blocked: Transition Active")
        );

        return false;
    }

    if (DestinationLevel.IsNull() || !WidgetClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] New Game: Map Or Loading Widget Missing")
        );

        return false;
    }

    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;

    UA7GameInstance* Instance = Cast<UA7GameInstance>(GI);

    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;

    // 타이틀에는 플레이어 Pawn이 없어도 된다.
    if (!IsValid(World) ||
        !IsValid(Instance) ||
        !IsValid(PC) ||
        !GI->GetGameViewportClient())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] New Game: Required Object Missing")
        );

        return false;
    }

    const FString DestinationPackage =
        DestinationLevel.ToSoftObjectPath().GetLongPackageName();

    if (!FPackageName::DoesPackageExist(DestinationPackage))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] New Game Map Missing: %s"),
            *DestinationPackage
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
        FadeWidgetClass = nullptr;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] New Game Loading Widget Bindings Missing")
        );

        return false;
    }

    TargetPackageName = DestinationPackage;

    bReturningToSanctuary = false;
    bLoadingSavedGame = false;
    bStartingNewGame = true;

    bTransitionActive = true;
    bWaitingForMap = false;

    DestinationReadySince = -1.0;
    ReadyAttemptCount = 0;

    FadeWidget->OnCoverFinished.AddUniqueDynamic(
        this,
        &ULoadingTransitionSubsystem::HandleCoverFinished
    );

    FadeWidget->AddToViewport(1000);

    BlockCurrentInput();

    UGameplayStatics::SetGamePaused(World, false);

    // 새 게임 초기화와 실제 맵 이동은 OP가 끝난 뒤 실행한다.
    FadeWidget->PlayCover();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] New Game Transition Started: %s"),
        *TargetPackageName
    );

    return true;
}
// 게임오버 연출 완료 후 사망 복귀 전용 로딩을 시작한다.
bool ULoadingTransitionSubsystem::BeginRespawnTravel(
    TSubclassOf<ULoadingFadeWidget> WidgetClass)
{
    // 다른 맵 이동과 중복 실행되지 않도록 한다.
    if (bTransitionActive || !WidgetClass)
    {
        return false;
    }

    UGameInstance* GI = GetGameInstance();
    UWorld* World = GI ? GI->GetWorld() : nullptr;
    APlayerController* PC = World
        ? UGameplayStatics::GetPlayerController(World, 0)
        : nullptr;
    AA7GameMode* GM = World
        ? World->GetAuthGameMode<AA7GameMode>()
        : nullptr;

    if (!IsValid(World) || !IsValid(PC) || !IsValid(GM) ||
        !GI->GetGameViewportClient())
    {
        UE_LOG(LogTemp, Error,
            TEXT("[Loading] Respawn Required Object Missing"));
        return false;
    }

    // 성소 이름과 실제 맵 패키지를 확인한다.
    if (GM->SanctuaryLevelName != FName(TEXT("holyplace")) ||
        !FPackageName::DoesPackageExist(TEXT("/Game/Maps/holyplace")))
    {
        UE_LOG(LogTemp, Error,
            TEXT("[Loading] Respawn Sanctuary Map Invalid"));
        return false;
    }

    FadeWidgetClass = WidgetClass;
    FadeWidget = CreateWidget<ULoadingFadeWidget>(PC, FadeWidgetClass);

    if (!IsValid(FadeWidget.Get()) || !FadeWidget->IsTransitionReady())
    {
        ClearFadeWidget();
        FadeWidgetClass = nullptr;
        UE_LOG(LogTemp, Error,
            TEXT("[Loading] Respawn Loading Widget Bindings Missing"));
        return false;
    }

    TargetPackageName = TEXT("/Game/Maps/holyplace");
    bReturningToSanctuary = false;
    bLoadingSavedGame = false;
    bStartingNewGame = false;
    bRespawningToSanctuary = true;
    bTransitionActive = true;
    bWaitingForMap = false;
    DestinationReadySince = -1.0;
    ReadyAttemptCount = 0;

    FadeWidget->OnCoverFinished.AddUniqueDynamic(
        this, &ULoadingTransitionSubsystem::HandleCoverFinished);
    FadeWidget->AddToViewport(1000);

    // 성소 준비와 종료 애니메이션이 끝날 때까지 입력을 차단한다.
    BlockCurrentInput();

    // 게임오버에서 걸었던 일시정지를 해제하고 로딩 OP를 재생한다.
    UGameplayStatics::SetGamePaused(World, false);
    FadeWidget->PlayCover();

    UE_LOG(LogTemp, Log,
        TEXT("[Loading] Respawn Transition Started"));
    return true;
}



