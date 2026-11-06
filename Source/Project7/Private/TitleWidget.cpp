#include "TitleWidget.h"
#include "Components/Button.h"
#include "Animation/WidgetAnimation.h"

// 버튼 클릭과 애니메이션 완료 이벤트를 연결한다.
void UTitleWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (StartButton)
    {
        StartButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnStartClicked);
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnQuitClicked);
    }

    if (Click_StartButton)
    {
        // 시작 애니메이션이 끝나면 시작 요청을 전달한다.
        FWidgetAnimationDynamicEvent StartFinishedEvent;
        StartFinishedEvent.BindDynamic(
            this, &UTitleWidget::OnStartAnimationFinished);

        BindToAnimationFinished(
            Click_StartButton, StartFinishedEvent);
    }

    if (Click_QuitButton)
    {
        // 종료 애니메이션이 끝나면 종료 요청을 전달한다.
        FWidgetAnimationDynamicEvent QuitFinishedEvent;
        QuitFinishedEvent.BindDynamic(
            this, &UTitleWidget::OnQuitAnimationFinished);

        BindToAnimationFinished(
            Click_QuitButton, QuitFinishedEvent);
    }
}

// 시작 버튼 클릭 시 애니메이션을 재생한다.
void UTitleWidget::OnStartClicked()
{
    // 시작 또는 종료 처리 중에는 추가 클릭을 무시한다.
    if (bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    if (Click_StartButton)
    {
        PlayAnimation(Click_StartButton, 0.0f, 1);
    }
    else
    {
        // 애니메이션이 없으면 바로 시작 요청을 전달한다.
        OnStartAnimationFinished();
    }
}

// 종료 버튼 클릭 시 애니메이션을 재생한다.
void UTitleWidget::OnQuitClicked()
{
    if (bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    if (Click_QuitButton)
    {
        PlayAnimation(Click_QuitButton, 0.0f, 1);
    }
    else
    {
        // 애니메이션이 없으면 바로 종료 요청을 전달한다.
        OnQuitAnimationFinished();
    }
}

// 시작 애니메이션 완료 후 연결된 객체에 요청을 알린다.
void UTitleWidget::OnStartAnimationFinished()
{
    OnStartRequested.Broadcast();
}

// 종료 애니메이션 완료 후 연결된 객체에 요청을 알린다.
void UTitleWidget::OnQuitAnimationFinished()
{
    OnQuitRequested.Broadcast();
}