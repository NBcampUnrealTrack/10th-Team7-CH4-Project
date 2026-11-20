#include "MenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"

void UMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (BTN_ESC)
    {
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this,
            &UMenuWidget::RequestCloseMenu
        );
    }

    if (AN_Menu_Bot_ED)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this,
            &UMenuWidget::HandleCloseAnimationFinished
        );

        BindToAnimationFinished(
            AN_Menu_Bot_ED.Get(),
            FinishedEvent
        );
    }
}

void UMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bClosing = false;
    bCloseCompleted = false;

    if (BTN_ESC)
    {
        BTN_ESC->SetIsEnabled(true);
    }

    if (AN_Menu_Bot_OP)
    {
        PlayAnimation(
            AN_Menu_Bot_OP.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
}

void UMenuWidget::NativeDestruct()
{
    // 외부에서 제거된 경우 애니메이션 종료 콜백이
    // 다시 닫기 처리를 실행하지 않도록 막는다.
    bCloseCompleted = true;

    Super::NativeDestruct();
}

FReply UMenuWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        if (!InKeyEvent.IsRepeat())
        {
            RequestCloseMenu();
        }

        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry,
        InKeyEvent
    );
}

void UMenuWidget::RequestCloseMenu()
{
    if (bClosing || bCloseCompleted)
    {
        return;
    }

    bClosing = true;

    if (BTN_ESC)
    {
        BTN_ESC->SetIsEnabled(false);
    }

    // 등장 애니메이션과 퇴장 애니메이션이
    // 같은 속성을 동시에 변경하지 않도록 한다.
    if (AN_Menu_Bot_OP)
    {
        StopAnimation(AN_Menu_Bot_OP.Get());
    }

    if (AN_Menu_Bot_ED &&
        AN_Menu_Bot_ED->GetEndTime() >
        AN_Menu_Bot_ED->GetStartTime())
    {
        PlayAnimation(
            AN_Menu_Bot_ED.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
    else
    {
        FinishCloseMenu();
    }
}

void UMenuWidget::HandleCloseAnimationFinished()
{
    if (!bClosing || bCloseCompleted)
    {
        return;
    }

    FinishCloseMenu();
}

void UMenuWidget::FinishCloseMenu()
{
    if (bCloseCompleted)
    {
        return;
    }

    bCloseCompleted = true;

    // 위젯 제거 전에 플레이어 참조를 확보한다.
    APlayerController* PlayerController = GetOwningPlayer();

    RemoveFromParent();

    UGameplayStatics::SetGamePaused(this, false);

    if (IsValid(PlayerController))
    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }
}