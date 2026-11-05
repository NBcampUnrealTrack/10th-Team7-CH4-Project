#include "TitlePlayerController.h"
#include "TitleWidget.h"
#include "Kismet/KismetSystemLibrary.h"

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

// 시작 애니메이션이 완료된 뒤 호출된다.
void ATitlePlayerController::HandleStartRequested()
{
    // 현재는 요청 수신 확인용 로그만 출력한다.
    // 이후 이곳에서 카메라 연출과 레벨 이동 흐름을 시작한다.
    UE_LOG(LogTemp, Log,
        TEXT("Title: Start request received by controller."));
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