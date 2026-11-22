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

        return;
    }

    bLoadingTransition = true;

    // 타이틀에서도 다른 이동과 같은 로딩 시스템을 사용한다.
    // 새 게임 초기화와 맵 이동을 여기서 직접 실행하지 않는다.
    const bool bStarted = Loading->BeginNewGame(
        InGameLevel,
        LoadingFadeWidgetClass
    );

    if (!bStarted)
    {
        bLoadingTransition = false;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] Could Not Start New Game Transition")
        );

        // 시작 클릭 연출로 비활성화된 타이틀 버튼을 복구한다.
        // NativeConstruct를 다시 실행해 타이틀 등장 연출부터 재시작한다.
        if (IsValid(TitleWidget.Get()))
        {
            TitleWidget->RemoveFromParent();
            TitleWidget->AddToViewport();

            FInputModeUIOnly InputMode;

            InputMode.SetWidgetToFocus(
                TitleWidget->TakeWidget()
            );

            SetInputMode(InputMode);
            bShowMouseCursor = true;
        }

        return;
    }

    // 공통 로딩 화면이 표시된 뒤 타이틀 UI를 제거한다.
    if (IsValid(TitleWidget.Get()))
    {
        TitleWidget->OnStartRequested.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleStartRequested
        );

        TitleWidget->OnQuitRequested.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleQuitRequested
        );

        TitleWidget->RemoveFromParent();
        TitleWidget = nullptr;
    }

    // 입력 모드는 로딩 서브시스템이 이미 설정했다.
    // 여기서 GameOnly로 변경하지 않는다.
    bShowMouseCursor = false;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Title] New Game Requested Through Loading Subsystem")
    );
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