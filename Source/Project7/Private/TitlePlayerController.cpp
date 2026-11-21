#include "TitlePlayerController.h"
#include "TitleWidget.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "LoadingFadeWidget.h"

// 타이틀 UI를 생성하고 요청 이벤트와 입력을 설정한다.
void ATitlePlayerController::BeginPlay()
{
    Super::BeginPlay();

    // 로컬 플레이어의 컨트롤러에서만 UI를 생성한다.
    if (!IsLocalController())
    {
        return;
    }

    if (TitleWidgetClass)
    {
        TitleWidget = CreateWidget<UTitleWidget>(
            this, TitleWidgetClass);

        if (TitleWidget)
        {
            // 화면에 표시하기 전에 시작·종료 요청을 연결한다.
            TitleWidget->OnStartRequested.AddDynamic(
                this,
                &ATitlePlayerController::HandleStartRequested);

            TitleWidget->OnQuitRequested.AddDynamic(
                this,
                &ATitlePlayerController::HandleQuitRequested);

            // 생성한 타이틀 UI를 화면에 표시한다.
            TitleWidget->AddToViewport();
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning,
            TEXT("TitleWidgetClass is not assigned."));
    }

    // 마우스 커서를 표시하고 UI 입력 모드를 적용한다.
    bShowMouseCursor = true;

    FInputModeUIOnly InputMode;

    if (TitleWidget)
    {
        InputMode.SetWidgetToFocus(TitleWidget->TakeWidget());
    }

    SetInputMode(InputMode);
}

void ATitlePlayerController::HandleStartRequested()
{
    if (bLoadingTransition)
    {
        return;
    }

    if (InGameLevel.IsNull())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Title] InGameLevel Missing")
        );

        return;
    }

    if (!LoadingFadeWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] LoadingFadeWidgetClass Missing")
        );

        return;
    }

    LoadingFadeWidget = CreateWidget<ULoadingFadeWidget>(
        this,
        LoadingFadeWidgetClass
    );

    if (!IsValid(LoadingFadeWidget.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] Failed To Create Loading Widget")
        );

        return;
    }

    bLoadingTransition = true;

    // 검은 화면이 완성된 뒤 실행할 함수를 연결한다.
    LoadingFadeWidget->OnCoverFinished.AddUniqueDynamic(
        this,
        &ATitlePlayerController::HandleLoadingCoverFinished
    );

    // 타이틀보다 위에 로딩 화면을 표시한다.
    LoadingFadeWidget->AddToViewport(1000);

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(
        LoadingFadeWidget->TakeWidget()
    );

    SetInputMode(InputMode);
    bShowMouseCursor = false;

    // 타이틀은 뒤에 둔 채 화면을 검게 가린다.
    LoadingFadeWidget->PlayCover();
}

// 종료 애니메이션이 완료된 뒤 호출된다.
void ATitlePlayerController::HandleQuitRequested()
{
    // 실제 종료는 위젯 대신 컨트롤러에서 처리한다.
    UKismetSystemLibrary::QuitGame(
        this,
        this,
        EQuitPreference::Quit,
        false
    );
}

void ATitlePlayerController::HandleLoadingCoverFinished()
{
    if (!bLoadingTransition)
    {
        return;
    }

    if (IsValid(LoadingFadeWidget.Get()))
    {
        LoadingFadeWidget->OnCoverFinished.RemoveDynamic(
            this,
            &ATitlePlayerController::HandleLoadingCoverFinished
        );
    }

    if (IsValid(TitleWidget.Get()))
    {
        TitleWidget->RemoveFromParent();
        TitleWidget = nullptr;
    }

    // 타이틀의 UI 전용 입력을 게임 입력으로 복원한다.
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);

    bShowMouseCursor = false;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Title] Cover Finished - Opening Game Level")
    );

    UGameplayStatics::OpenLevelBySoftObjectPtr(
        this,
        InGameLevel
    );
}