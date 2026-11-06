#include "EndingWidget.h"
#include "Components/Button.h"
#include "Animation/WidgetAnimation.h"

// 버튼과 애니메이션 이벤트를 연결하고 초기 상태를 설정한다.
void UEndingWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (SkipButton)
    {
        // 처음에는 스킵 버튼을 숨기고 클릭도 막는다.
        SkipButton->SetVisibility(ESlateVisibility::Collapsed);
        SkipButton->SetIsEnabled(false);

        // 버튼 클릭 시 스킵 요청 함수를 실행한다.
        SkipButton->OnClicked.AddDynamic(
            this, &UEndingWidget::HandleSkipClicked);
    }

    if (CreditsScroll)
    {
        // 스크롤 애니메이션이 끝나면 완료 함수를 실행한다.
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UEndingWidget::HandleCreditsFinished);

        BindToAnimationFinished(CreditsScroll, FinishedEvent);
    }
}

// 컨트롤러의 지시에 따라 스태프 롤을 시작한다.
void UEndingWidget::StartCredits()
{
    // 이미 실행 중이거나 완료를 요청했다면 중복 실행하지 않는다.
    if (bCompletionRequested)
    {
        return;
    }

    if (CreditsScroll)
    {
        if (!IsAnimationPlaying(CreditsScroll))
        {
            // 처음부터 한 번, 정방향으로 재생한다.
            // 위에서 아래로 움직이는 방향은 애니메이션에서 설정한다.
            PlayAnimation(CreditsScroll, 0.0f, 1);
        }
    }
    else
    {
        // 애니메이션이 빠졌다면 자동 완료로 처리하지 않는다.
        // 이후 표시되는 스킵 버튼으로 나갈 수 있게 한다.
        UE_LOG(LogTemp, Warning,
            TEXT("Ending: CreditsScroll is not assigned."));
    }
}

// 컨트롤러가 3초 뒤 호출하여 스킵 버튼을 표시한다.
void UEndingWidget::ShowSkipButton()
{
    if (bCompletionRequested || !SkipButton)
    {
        return;
    }

    SkipButton->SetVisibility(ESlateVisibility::Visible);
    SkipButton->SetIsEnabled(true);
}

// 스킵 버튼 클릭 시 컨트롤러에 요청을 전달한다.
void UEndingWidget::HandleSkipClicked()
{
    if (bCompletionRequested || !SkipButton ||
        !SkipButton->GetIsEnabled())
    {
        return;
    }

    bCompletionRequested = true;

    // 추가 클릭을 막는다.
    SkipButton->SetIsEnabled(false);

    OnSkipRequested.Broadcast();
}

// 스태프 롤이 끝나면 컨트롤러에 완료를 알린다.
void UEndingWidget::HandleCreditsFinished()
{
    if (bCompletionRequested)
    {
        return;
    }

    bCompletionRequested = true;

    if (SkipButton)
    {
        SkipButton->SetIsEnabled(false);
    }

    OnCreditsFinished.Broadcast();
}