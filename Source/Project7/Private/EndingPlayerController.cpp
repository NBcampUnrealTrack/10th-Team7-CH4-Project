#include "EndingPlayerController.h"
#include "EndingWidget.h"
#include "Kismet/GameplayStatics.h"

// 엔딩 UI를 생성하고 이벤트와 입력을 설정한다.
void AEndingPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // 로컬 플레이어의 컨트롤러에서만 UI를 생성한다.
    if (!IsLocalController())
    {
        return;
    }

    if (!EndingWidgetClass)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Ending: EndingWidgetClass is not assigned."));
        return;
    }

    // 지정된 클래스로 엔딩 위젯을 생성한다.
    EndingWidget = CreateWidget<UEndingWidget>(
        this, EndingWidgetClass);

    if (!EndingWidget)
    {
        UE_LOG(LogTemp, Error,
            TEXT("Ending: Failed to create ending widget."));
        return;
    }

    // UI 연출을 시작하기 전에 완료·스킵 요청을 연결한다.
    EndingWidget->OnCreditsFinished.AddDynamic(
        this, &AEndingPlayerController::HandleEndingFinished);

    EndingWidget->OnSkipRequested.AddDynamic(
        this, &AEndingPlayerController::HandleSkipRequested);

    // 위젯을 화면에 표시한다.
    EndingWidget->AddToViewport();

    // 스킵 버튼을 사용할 수 있도록 UI 입력을 설정한다.
    bShowMouseCursor = true;

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(EndingWidget->TakeWidget());
    SetInputMode(InputMode);

    // 크레딧과 스킵 버튼 등장 애니메이션을 함께 시작한다.
    EndingWidget->StartCredits();
}

// 크레딧과 두 마무리 애니메이션이 모두 끝나면 호출된다.
void AEndingPlayerController::HandleEndingFinished()
{
    ReturnToTitle();
}

// 사용자가 스킵 버튼을 클릭하면 호출된다.
void AEndingPlayerController::HandleSkipRequested()
{
    ReturnToTitle();
}

// 엔딩 UI를 정리하고 지정한 타이틀 레벨로 이동한다.
void AEndingPlayerController::ReturnToTitle()
{
    // 정상 완료와 스킵이 겹쳐도 이동은 한 번만 실행한다.
    if (bIsReturningToTitle)
    {
        return;
    }

    // 타이틀 레벨이 없으면 원인을 로그로 알린다.
    if (TitleLevel.IsNull())
    {
        UE_LOG(LogTemp, Error,
            TEXT("Ending: TitleLevel is not assigned."));
        return;
    }

    bIsReturningToTitle = true;

    // 이후 배경 컷신을 추가하면 이곳에서 정지·정리한다.

    // UI 전용 입력 상태를 정리한다.
    FInputModeGameOnly InputMode;
    SetInputMode(InputMode);
    bShowMouseCursor = false;

    if (EndingWidget)
    {
        // 진행 중인 UI 애니메이션을 멈추고 화면에서 제거한다.
        EndingWidget->StopAllAnimations();
        EndingWidget->RemoveFromParent();
    }

    // 타이틀 레벨을 연다.
    // 타이틀 컨트롤러가 자신의 UI와 입력 모드를 다시 설정한다.
    UGameplayStatics::OpenLevelBySoftObjectPtr(
        this,
        TitleLevel
    );
}