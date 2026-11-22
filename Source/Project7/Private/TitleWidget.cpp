#include "TitleWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Animation/WidgetAnimation.h"

// 위젯 인스턴스당 한 번, 버튼과 애니메이션 이벤트를 연결한다.
void UTitleWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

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

    if (FadeOut_BlackBackground)
    {
        // 타이틀 등장 연출이 끝나면 버튼을 활성화한다.
        FWidgetAnimationDynamicEvent IntroFinishedEvent;
        IntroFinishedEvent.BindDynamic(
            this, &UTitleWidget::HandleIntroFinished);

        BindToAnimationFinished(
            FadeOut_BlackBackground, IntroFinishedEvent);
    }

    if (Click_StartButton)
    {
        FWidgetAnimationDynamicEvent StartFinishedEvent;
        StartFinishedEvent.BindDynamic(
            this, &UTitleWidget::OnStartAnimationFinished);

        BindToAnimationFinished(
            Click_StartButton, StartFinishedEvent);
    }

    if (Click_QuitButton)
    {
        FWidgetAnimationDynamicEvent QuitFinishedEvent;
        QuitFinishedEvent.BindDynamic(
            this, &UTitleWidget::OnQuitAnimationFinished);

        BindToAnimationFinished(
            Click_QuitButton, QuitFinishedEvent);
    }
}

// 위젯이 화면에 구성될 때 등장 연출을 시작한다.
void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bIntroFinished = false;
    bIsTransitioning = false;

    // 등장 연출 중에는 두 버튼 모두 입력을 받지 않는다.
    if (StartButton)
    {
        StartButton->SetIsEnabled(false);
    }

    if (QuitButton)
    {
        QuitButton->SetIsEnabled(false);
    }

    if (IM_BlackBackGround)
    {
        // 처음에는 검은 배경으로 화면을 완전히 덮는다.
        IM_BlackBackGround->SetVisibility(
            ESlateVisibility::HitTestInvisible);
        IM_BlackBackGround->SetRenderOpacity(1.0f);
    }

    if (FadeOut_BlackBackground)
    {
        // 검은 배경이 사라지는 애니메이션을 한 번 재생한다.
        PlayAnimation(FadeOut_BlackBackground, 0.0f, 1);
    }
    else
    {
        // 애니메이션이 없으면 입력이 영구적으로 잠기지 않도록 한다.
        HandleIntroFinished();
    }
}

// 등장 연출 완료 후 버튼 조작을 허용한다.
void UTitleWidget::HandleIntroFinished()
{
    bIntroFinished = true;

    if (IM_BlackBackGround)
    {
        // 연출이 끝난 검은 배경을 숨긴다.
        IM_BlackBackGround->SetVisibility(
            ESlateVisibility::Collapsed);
    }

    if (!bIsTransitioning)
    {
        if (StartButton)
        {
            StartButton->SetIsEnabled(true);
        }

        if (QuitButton)
        {
            QuitButton->SetIsEnabled(true);
        }
    }
}

// 시작 버튼 클릭 시 클릭 애니메이션을 재생한다.
void UTitleWidget::OnStartClicked()
{
    // 등장 연출 중이거나 다른 전환이 진행 중이면 무시한다.
    if (!bIntroFinished || bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    // 전환 중에는 추가 버튼 입력도 막는다.
    if (StartButton)
    {
        StartButton->SetIsEnabled(false);
    }

    if (QuitButton)
    {
        QuitButton->SetIsEnabled(false);
    }

    if (Click_StartButton)
    {
        PlayAnimation(Click_StartButton, 0.0f, 1);
    }
    else
    {
        OnStartAnimationFinished();
    }
}

// 종료 버튼 클릭 시 클릭 애니메이션을 재생한다.
void UTitleWidget::OnQuitClicked()
{
    if (!bIntroFinished || bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    if (StartButton)
    {
        StartButton->SetIsEnabled(false);
    }

    if (QuitButton)
    {
        QuitButton->SetIsEnabled(false);
    }

    if (Click_QuitButton)
    {
        PlayAnimation(Click_QuitButton, 0.0f, 1);
    }
    else
    {
        OnQuitAnimationFinished();
    }
}

// 시작 클릭 연출 완료 후 컨트롤러에 요청을 전달한다.
void UTitleWidget::OnStartAnimationFinished()
{
    OnStartRequested.Broadcast();
}

// 종료 클릭 연출 완료 후 컨트롤러에 요청을 전달한다.
void UTitleWidget::OnQuitAnimationFinished()
{
    OnQuitRequested.Broadcast();
}