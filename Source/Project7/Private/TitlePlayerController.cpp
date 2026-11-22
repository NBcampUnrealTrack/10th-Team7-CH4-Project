#include "TitlePlayerController.h"

#include "LoadingFadeWidget.h"
#include "LoadingTransitionSubsystem.h"
#include "TitleWidget.h"

#include "Engine/GameInstance.h"

#include "Kismet/KismetSystemLibrary.h"

void ATitlePlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalController())
    {
        return;
    }

    bLoadingTransition = false;

    if (TitleWidgetClass)
    {
        TitleWidget = CreateWidget<UTitleWidget>(
            this,
            TitleWidgetClass
        );

        if (IsValid(TitleWidget.Get()))
        {
            TitleWidget->OnStartRequested.AddUniqueDynamic(
                this,
                &ATitlePlayerController::HandleStartRequested
            );

            TitleWidget->OnContinueRequested.AddUniqueDynamic(
                this,
                &ATitlePlayerController::HandleContinueRequested
            );

            TitleWidget->OnQuitRequested.AddUniqueDynamic(
                this,
                &ATitlePlayerController::HandleQuitRequested
            );

            TitleWidget->AddToViewport();
        }
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Title] TitleWidgetClass Missing")
        );
    }

    bShowMouseCursor = true;

    FInputModeUIOnly InputMode;

    if (IsValid(TitleWidget.Get()))
    {
        InputMode.SetWidgetToFocus(
            TitleWidget->TakeWidget()
        );
    }

    SetInputMode(InputMode);
}

void ATitlePlayerController::HandleStartRequested()
{
    if (bLoadingTransition)
    {
        return;
    }

    UGameInstance* GI = GetGameInstance();

    ULoadingTransitionSubsystem* Loading = GI
        ? GI->GetSubsystem<ULoadingTransitionSubsystem>()
        : nullptr;

    if (!IsValid(Loading))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] Loading Subsystem Missing")
        );

        FinishTitleRequest(false);
        return;
    }

    bLoadingTransition = true;

    // 새 게임 초기화는 로딩 시스템이 실행한다.
    const bool bStarted = Loading->BeginNewGame(
        InGameLevel,
        LoadingFadeWidgetClass
    );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Title] New Game Transition Accepted: %d"),
        bStarted
    );

    FinishTitleRequest(bStarted);
}

void ATitlePlayerController::HandleContinueRequested()
{
    if (bLoadingTransition)
    {
        return;
    }

    UGameInstance* GI = GetGameInstance();

    ULoadingTransitionSubsystem* Loading = GI
        ? GI->GetSubsystem<ULoadingTransitionSubsystem>()
        : nullptr;

    if (!IsValid(Loading))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] Loading Subsystem Missing")
        );

        FinishTitleRequest(false);
        return;
    }

    bLoadingTransition = true;

    // Continue는 StartNewGame을 호출하지 않는다.
    // 저장된 맵과 위치로 복원한다.
    const bool bStarted = Loading->BeginSavedGameLoad(
        LoadingFadeWidgetClass
    );

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Title] Continue Transition Accepted: %d"),
        bStarted
    );

    FinishTitleRequest(bStarted);
}

void ATitlePlayerController::FinishTitleRequest(bool bStarted)
{
    if (!bStarted)
    {
        bLoadingTransition = false;

        if (IsValid(TitleWidget.Get()))
        {
            TitleWidget->RestoreAfterTransitionFailure();

            FInputModeUIOnly InputMode;

            InputMode.SetWidgetToFocus(
                TitleWidget->TakeWidget()
            );

            SetInputMode(InputMode);
        }

        bShowMouseCursor = true;

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Title] Transition Failed - Title Input Restored")
        );

        return;
    }

    // 로딩 화면이 준비된 다음 타이틀 UI를 제거한다.
    if (IsValid(TitleWidget.Get()))
    {
        TitleWidget->OnStartRequested.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleStartRequested
        );

        TitleWidget->OnContinueRequested.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleContinueRequested
        );

        TitleWidget->OnQuitRequested.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleQuitRequested
        );

        TitleWidget->RemoveFromParent();
        TitleWidget = nullptr;
    }

    // 로딩 서브시스템이 지정한 입력 모드를 유지한다.
    bShowMouseCursor = false;
}

void ATitlePlayerController::HandleQuitRequested()
{
    if (bLoadingTransition)
    {
        return;
    }

    UKismetSystemLibrary::QuitGame(
        this,
        this,
        EQuitPreference::Quit,
        false
    );
}