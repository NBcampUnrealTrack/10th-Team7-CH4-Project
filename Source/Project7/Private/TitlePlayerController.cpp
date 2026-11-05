#include "TitlePlayerController.h"
#include "TitleWidget.h"

// 플레이 시작 시 타이틀 UI를 표시하고 입력을 설정한다.
void ATitlePlayerController::BeginPlay()
{
    // 부모 컨트롤러의 기본 시작 처리를 실행한다.
    Super::BeginPlay();

    // 이 컴퓨터에서 입력을 받는 컨트롤러만 UI를 생성한다.
    if (!IsLocalController())
    {
        return;
    }

    // 생성할 위젯 클래스가 지정되어 있는지 확인한다.
    if (TitleWidgetClass)
    {
        // 지정된 클래스로 위젯을 생성하고 보관한다.
        // this는 이 위젯을 소유할 PlayerController다.
        TitleWidget = CreateWidget<UTitleWidget>(
            this, TitleWidgetClass);

        if (TitleWidget)
        {
            // 생성한 위젯을 게임 화면에 표시한다.
            TitleWidget->AddToViewport();
        }
    }
    else
    {
        // 클래스 설정이 빠졌을 때 원인을 확인할 수 있도록 기록한다.
        UE_LOG(LogTemp, Warning,
            TEXT("TitleWidgetClass is not assigned."));
    }

    // 버튼을 클릭할 수 있도록 마우스 커서를 표시한다.
    bShowMouseCursor = true;

    // 입력을 UI에서 처리하도록 설정한다.
    FInputModeUIOnly InputMode;

    if (TitleWidget)
    {
        // 생성한 타이틀 UI를 입력 포커스 대상으로 지정한다.
        InputMode.SetWidgetToFocus(TitleWidget->TakeWidget());
    }

    SetInputMode(InputMode);
}