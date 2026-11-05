#include "TitlePlayerController.h"
#include "TitleWidget.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"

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

// 시작 애니메이션 완료 후 게임 입력으로 전환하고 레벨을 연다.
void ATitlePlayerController::HandleStartRequested()
{
    // 이동할 레벨이 지정되어 있는지 확인한다.
    if (InGameLevel.IsNull())
    {
        UE_LOG(LogTemp, Warning,
            TEXT("Title: InGameLevel is not assigned."));
        return;
    }

    // 타이틀의 UI 전용 입력 모드를 게임 입력 모드로 전환한다.
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);

    // 게임에서는 마우스로 카메라를 조작하므로 커서를 숨긴다.
    bShowMouseCursor = false;

    // 타이틀 UI를 화면에서 제거한다.
    if (TitleWidget)
    {
        TitleWidget->RemoveFromParent();
    }

    // 지정된 인게임 레벨을 연다.
    UGameplayStatics::OpenLevelBySoftObjectPtr(
        this,
        InGameLevel
    );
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