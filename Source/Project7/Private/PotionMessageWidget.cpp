#include "PotionMessageWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Input/Events.h"
#include "Input/Reply.h"


// 위젯 인스턴스 초기화 시 애니메이션 완료 이벤트를 연결한다.
void UPotionMessageWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // 이 위젯이 키보드 포커스를 받을 수 있도록 허용한다.
    // 실제 포커스 지정은 ShowMessage에서 수행한다.
    SetIsFocusable(true);

    FWidgetAnimationDynamicEvent FinishedEvent;

    // 메시지 등장 완료 시 Dot 등장 연출을 시작한다.
    if (AN_Message_PotionOP)
    {
        FinishedEvent.BindDynamic(
            this,
            &UPotionMessageWidget::HandlePotionIntroFinished
        );

        BindToAnimationFinished(
            AN_Message_PotionOP,
            FinishedEvent
        );
    }

    // Dot 등장 완료 시 반복 연출과 닫기 입력을 허용한다.
    if (AN_Message_DotOP)
    {
        FinishedEvent.BindDynamic(
            this,
            &UPotionMessageWidget::HandleDotIntroFinished
        );

        BindToAnimationFinished(
            AN_Message_DotOP,
            FinishedEvent
        );
    }

    // 메시지 퇴장 완료 여부를 확인할 이벤트를 연결한다.
    if (AN_Message_PotionED)
    {
        FinishedEvent.BindDynamic(
            this,
            &UPotionMessageWidget::HandlePotionOutroFinished
        );

        BindToAnimationFinished(
            AN_Message_PotionED,
            FinishedEvent
        );
    }

    // Dot 퇴장 완료 여부를 확인할 이벤트를 연결한다.
    if (AN_Message_DotED)
    {
        FinishedEvent.BindDynamic(
            this,
            &UPotionMessageWidget::HandleDotOutroFinished
        );

        BindToAnimationFinished(
            AN_Message_DotED,
            FinishedEvent
        );
    }
}


// 증가 전후 최대 횟수를 표시하고 메시지 등장 연출을 시작한다.
void UPotionMessageWidget::ShowMessage(
    int32 PreviousCapacity,
    int32 NewCapacity
)
{
    // 이미 표시 중이면 기존 연출을 새 호출로 덮어쓰지 않는다.
    if (bMessageActive)
    {
        return;
    }

    // 이전 재생이 남아 있다면 정지한 뒤 새 상태를 설정한다.
    StopAllAnimations();

    bMessageActive = true;
    bCanClose = false;
    bClosing = false;

    bPotionOutroFinished = false;
    bDotOutroFinished = false;

    // 획득 전의 최대 사용 횟수를 표시한다.
    if (TXT_PotionMaxBefore)
    {
        TXT_PotionMaxBefore->SetText(
            FText::AsNumber(PreviousCapacity)
        );
    }

    // 획득 후의 최대 사용 횟수를 표시한다.
    if (TXT_PotionMaxAfter)
    {
        TXT_PotionMaxAfter->SetText(
            FText::AsNumber(NewCapacity)
        );
    }

    // Dot은 메시지 등장 연출이 끝난 뒤 별도로 표시한다.
    // Hidden은 배치 공간을 유지하면서 화면에서만 숨긴다.
    if (IM_Message_Dot)
    {
        IM_Message_Dot->SetVisibility(
            ESlateVisibility::Hidden
        );
    }

    // 메시지를 표시하고 위젯 영역에서 마우스 입력을 받는다.
    SetVisibility(ESlateVisibility::Visible);

    // 소유 플레이어의 키보드 포커스를 이 위젯으로 요청한다.
    // 실제 입력 모드 설정은 외부 연결 담당에서 처리한다.
    if (APlayerController* PlayerController = GetOwningPlayer())
    {
        SetUserFocus(PlayerController);
    }

    // 메시지 등장 애니메이션은 기본값으로 한 번 재생한다.
    if (AN_Message_PotionOP)
    {
        PlayAnimation(AN_Message_PotionOP);
    }
    else
    {
        // 애니메이션이 없더라도 다음 단계로 진행한다.
        HandlePotionIntroFinished();
    }
}


// 메시지 등장 완료 후 Dot 등장 연출을 시작한다.
void UPotionMessageWidget::HandlePotionIntroFinished()
{
    // 비활성 상태이거나 이미 다음 단계로 넘어갔다면 처리하지 않는다.
    if (!bMessageActive || bClosing || bCanClose)
    {
        return;
    }

    // Dot을 표시하되 Dot 이미지 자체는 클릭을 가로채지 않는다.
    // 클릭 처리는 메시지 위젯에서 수행한다.
    if (IM_Message_Dot)
    {
        IM_Message_Dot->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );
    }

    if (AN_Message_DotOP)
    {
        PlayAnimation(AN_Message_DotOP);
    }
    else
    {
        HandleDotIntroFinished();
    }
}


// Dot 등장 완료 후 닫기 입력을 허용하고 Idle을 반복한다.
void UPotionMessageWidget::HandleDotIntroFinished()
{
    if (!bMessageActive || bClosing || bCanClose)
    {
        return;
    }

    // 이 시점부터 새 키 입력이나 클릭으로 닫을 수 있다.
    bCanClose = true;

    if (AN_Message_DotID)
    {
        // 시작 시간 0초, 반복 횟수 0으로 무한 반복한다.
        // 닫기 요청이 들어오면 RequestClose에서 중지한다.
        PlayAnimation(
            AN_Message_DotID,
            0.0f,
            0,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
}


// 닫기 입력이 허용된 상태에서 두 퇴장 연출을 시작한다.
void UPotionMessageWidget::RequestClose()
{
    // 등장 중이거나 이미 닫히는 중이면 입력을 무시한다.
    if (!bMessageActive || !bCanClose || bClosing)
    {
        return;
    }

    // 추가 입력으로 퇴장 연출이 중복 실행되지 않도록 막는다.
    bCanClose = false;
    bClosing = true;

    // 없는 애니메이션은 기다릴 필요가 없으므로 완료로 기록한다.
    // 두 상태를 먼저 설정한 뒤 퇴장 재생을 시작한다.
    bPotionOutroFinished = AN_Message_PotionED == nullptr;
    bDotOutroFinished = AN_Message_DotED == nullptr;

    // Dot의 반복 연출과 퇴장 연출이 동시에 동작하지 않도록 한다.
    if (AN_Message_DotID)
    {
        StopAnimation(AN_Message_DotID);
    }

    // 두 퇴장 애니메이션을 같은 호출 안에서 시작한다.
    // 한쪽의 완료를 기다렸다가 다른 쪽을 재생하는 방식이 아니다.
    if (AN_Message_PotionED)
    {
        PlayAnimation(AN_Message_PotionED);
    }

    if (AN_Message_DotED)
    {
        PlayAnimation(AN_Message_DotED);
    }

    // 두 애니메이션이 모두 없는 경우에도 닫기를 완료한다.
    TryFinishClosing();
}


// 위젯에 전달된 키보드 입력을 처리한다.
FReply UPotionMessageWidget::NativeOnKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent
)
{
    // 키 입력이 실제로 이 함수까지 도착하는지 확인하는 임시 로그.
    // Output Log에서 PotionKey로 검색하면 확인할 수 있다.
    UE_LOG(
        LogTemp,
        Warning,
        TEXT("PotionKey: %s / Active=%d / CanClose=%d / Closing=%d / Repeat=%d"),
        *InKeyEvent.GetKey().ToString(),
        bMessageActive,
        bCanClose,
        bClosing,
        InKeyEvent.IsRepeat()
    );

    // 메시지가 비활성 상태라면 부모 클래스의 기본 처리를 사용한다.
    if (!bMessageActive)
    {
        return Super::NativeOnKeyDown(
            InGeometry,
            InKeyEvent
        );
    }

    // 키를 계속 누를 때 발생하는 자동 반복 입력은 무시한다.
    // 등장 중부터 누르고 있던 키로 메시지가 닫히는 것을 방지한다.
    if (!InKeyEvent.IsRepeat())
    {
        RequestClose();
    }

    // 이 위젯에 도착한 입력은 처리한 것으로 반환한다.
    // 실제 게임 입력 차단은 외부의 입력 모드 설정과 함께 적용한다.
    return FReply::Handled();
}


// 전체 화면 입력 영역의 클릭을 처리한다.
FReply UPotionMessageWidget::NativeOnMouseButtonDown(
    const FGeometry& InGeometry,
    const FPointerEvent& InMouseEvent
)
{
    if (!bMessageActive)
    {
        return Super::NativeOnMouseButtonDown(
            InGeometry,
            InMouseEvent
        );
    }

    // 등장 중 클릭하더라도 키보드 포커스를 메시지에 유지한다.
    if (APlayerController* PlayerController = GetOwningPlayer())
    {
        SetUserFocus(PlayerController);
    }

    // Dot 등장 완료 전에는 닫지 않고, 입력 대기 중에만 닫는다.
    RequestClose();

    // 클릭을 처리하고 이 위젯에 마우스 사용자의 포커스를 지정한다.
    return FReply::Handled().SetUserFocus(
        TakeWidget(),
        EFocusCause::Mouse
    );
}




// 메시지 퇴장 완료를 기록하고 전체 완료 여부를 확인한다.
void UPotionMessageWidget::HandlePotionOutroFinished()
{
    // 닫기 진행 중이 아니라면 완료 이벤트를 무시한다.
    if (!bClosing)
    {
        return;
    }

    bPotionOutroFinished = true;

    TryFinishClosing();
}


// Dot 퇴장 완료를 기록하고 전체 완료 여부를 확인한다.
void UPotionMessageWidget::HandleDotOutroFinished()
{
    if (!bClosing)
    {
        return;
    }

    bDotOutroFinished = true;

    TryFinishClosing();
}


// 두 퇴장이 모두 끝났을 때 메시지를 숨기고 완료를 알린다.
void UPotionMessageWidget::TryFinishClosing()
{
    // 이미 닫혔거나 닫기를 시작하지 않았다면 처리하지 않는다.
    if (!bClosing)
    {
        return;
    }

    // 한쪽이라도 재생 중이면 다른 쪽의 완료를 기다린다.
    if (!bPotionOutroFinished || !bDotOutroFinished)
    {
        return;
    }

    // 먼저 상태를 초기화하여 완료 알림의 중복 전달을 막는다.
    bMessageActive = false;
    bCanClose = false;
    bClosing = false;

    // 메시지 전체를 화면과 배치에서 제외한다.
    SetVisibility(ESlateVisibility::Collapsed);

    // 외부에서 입력 복원과 게임 재개를 처리하도록 알린다.
    // 이 위젯은 직접 게임 일시정지를 해제하지 않는다.
    OnMessageClosed.Broadcast();
}