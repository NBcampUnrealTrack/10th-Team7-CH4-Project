// Fill out your copyright notice in the Description page of Project Settings.


#include "LoadingTransitionSubsystem.h"

#include "LoadingTransitionSubsystem.h"

#include "A7GameInstance.h"
#include "A7FieldGuideComponent.h"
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

#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

void ULoadingTransitionSubsystem::Initialize(
    FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    // 기존 GameInstance를 수정하지 않고
    // 엔진의 맵 로딩 완료 알림을 구독한다.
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

    // 이번 기능은 성소의 세 목적지만 허용한다.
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

    if (!IsValid(Instance) ||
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

    // 성소에서 선택하는 정상 입장에만 사용한다.
    if (UGameplayStatics::GetCurrentLevelName(World, true)
        != TEXT("holyplace"))
    {
        return false;
    }

    // UI 외부에서도 요청할 수 있으므로 해금 여부를 재검사한다.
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

    // 저장 복원·성소 자동 저장과 일반 입장이 겹치지 않게 한다.
    // 상태를 임의로 false로 바꾸지 않고 요청을 거절한다.
    if (Instance->bPendingContinueRestore ||
        Instance->bPendingMonsterRestore ||
        Instance->bPendingSanctuaryAutoSave)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Stage Travel Blocked: System Busy")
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

    // 기존 시스템의 공개 함수로 포션 이동 준비를 한다.
    // 준비 실패 시 맵을 열지 않는다.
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

    // 정상 입장에서는 기존 시스템 규칙에 따라
    // 이전 몬스터 사망 기록을 정리한다.
    if (!Instance->PrepareMonstersForNormalStageEntry())
    {
        // 아직 맵을 이동하지 않았으므로 포션 이동 준비를 취소한다.
        Instance->CancelPotionLevelTravel();
        ClearFadeWidget();

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Loading] Monster Travel Preparation Failed")
        );

        return false;
    }

    // 현재 도감 데이터를 기존 GameInstance에 전달한다.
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

    // 게임 전체를 Pause하지 않는다.
    // 도착 후 기존 복원 타이머가 실행되어야 하기 때문이다.
    BlockCurrentInput();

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

    // 반복 확인 중 같은 Controller에 입력 차단을 누적하지 않는다.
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
    // 이 시스템이 추가한 입력 차단 한 번만 해제한다.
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
    UGameViewportClient* Viewport =
        GetGameInstance()->GetGameViewportClient();

    if (!Viewport)
    {
        return;
    }

    // OP 완료 시 표시 중인 이미지와 문구를 복사한다.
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

    // 실제 맵 로딩 구간은 움직이지 않는 고정 화면으로 표시한다.
    // 일반 UMG 위젯을 출발 맵째로 유지하지 않으므로
    // 이전 World가 남는 문제를 피한다.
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

    // 맵을 열기 전에 고정 검은 화면을 먼저 올린다.
    ShowStaticCover();

    // 출발 맵을 참조하는 UMG와 입력 참조를 정리한다.
    ClearFadeWidget();
    RestoreCurrentInput();

    bWaitingForMap = true;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] Opening Stage: %s"),
        *TargetPackageName
    );

    // 맵 이동은 이 한 곳에서만 실행한다.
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

    // 다른 PIE 세션이나 다른 맵의 완료 알림은 무시한다.
    if (LoadedWorld->GetOutermost()->GetName()
        != TargetPackageName)
    {
        // PIE에서는 패키지 이름에 접두사가 붙으므로
        // 접두사를 제거한 짧은 맵 이름도 비교한다.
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

    // 새 Controller가 생겼다면 즉시 입력을 막는다.
    BlockCurrentInput();

    // 기존 GameMode의 복원 타이머가 동작하도록 기다린다.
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

    // 무한 검은 화면을 막는 오류 처리.
    // 시스템 상태나 저장 데이터를 임의로 초기화하지 않는다.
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

    // 기존 시스템이 실제로 포션을 현재 Pawn에 복원했는지 확인한다.
    if (Instance->bPendingPotionRestore ||
        !Instance->IsPotionStateRestoredForCurrentPlayer())
    {
        return;
    }

    // 현재 요청된 일반 Level Streaming 작업도 기다린다.
    for (ULevelStreaming* Streaming : World->GetStreamingLevels())
    {
        if (IsValid(Streaming) &&
            Streaming->IsStreamingStatePending())
        {
            return;
        }
    }

    World->GetTimerManager().ClearTimer(ReadyTimerHandle);

    // 출발 맵의 위젯을 재사용하지 않고 새 맵에서 새로 만든다.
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

    // 새 위젯이 완전히 검은 상태로 준비된 다음 고정 화면을 제거한다.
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