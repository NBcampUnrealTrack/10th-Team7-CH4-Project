#include "EndingWidget.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Animation/WidgetAnimation.h"

// 초기 화면 상태를 설정하고 이벤트를 연결한다.
void UEndingWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (SkipButton)
    {
        // 시작 전에는 버튼을 숨기고 클릭을 막는다.
        SkipButton->SetVisibility(ESlateVisibility::Collapsed);
        SkipButton->SetIsEnabled(false);
        SkipButton->SetRenderOpacity(0.0f);

        SkipButton->OnClicked.AddDynamic(
            this, &UEndingWidget::HandleSkipClicked);
    }

    if (IM_BlackBackground)
    {
        // 검은 배경은 크레딧이 끝난 뒤 표시한다.
        IM_BlackBackground->SetRenderOpacity(0.0f);
        IM_BlackBackground->SetVisibility(
            ESlateVisibility::HitTestInvisible);
    }

    if (T_ThankYou)
    {
        // 감사 문구도 처음에는 투명하게 한다.
        T_ThankYou->SetRenderOpacity(0.0f);
        T_ThankYou->SetVisibility(
            ESlateVisibility::HitTestInvisible);
    }

    if (FadeIn_SkipButton)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UEndingWidget::HandleSkipFadeInFinished);

        BindToAnimationFinished(
            FadeIn_SkipButton, FinishedEvent);
    }

    if (CreditsScroll)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UEndingWidget::HandleCreditsFinished);

        BindToAnimationFinished(CreditsScroll, FinishedEvent);
    }

    if (FadeIn_Background)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UEndingWidget::HandleBackgroundFinished);

        BindToAnimationFinished(
            FadeIn_Background, FinishedEvent);
    }

    if (FadeInOut_ThankYou)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UEndingWidget::HandleThankYouFinished);

        BindToAnimationFinished(
            FadeInOut_ThankYou, FinishedEvent);
    }
}

// 컨트롤러가 호출하여 크레딧과 버튼 등장 연출을 시작한다.
void UEndingWidget::StartCredits()
{
    if (bCreditsStarted || bCompletionRequested)
    {
        return;
    }

    bCreditsStarted = true;

    if (SkipButton)
    {
        // 보이게 하되 페이드 인 완료 전에는 클릭할 수 없다.
        SkipButton->SetVisibility(ESlateVisibility::Visible);
        SkipButton->SetIsEnabled(false);
        SkipButton->SetRenderOpacity(0.0f);

        if (FadeIn_SkipButton)
        {
            PlayAnimation(FadeIn_SkipButton, 0.0f, 1);
        }
        else
        {
            // 등장 애니메이션이 없으면 바로 표시한다.
            HandleSkipFadeInFinished();
        }
    }

    if (CreditsScroll)
    {
        // 같은 호출 안에서 시작하므로 버튼 등장과 함께 진행된다.
        PlayAnimation(CreditsScroll, 0.0f, 1);
    }
    else
    {
        UE_LOG(LogTemp, Warning,
            TEXT("Ending: CreditsScroll is not assigned."));

        // 크레딧이 없으면 마무리 연출로 넘어간다.
        HandleCreditsFinished();
    }
}

// 등장 애니메이션 완료 후 스킵 버튼을 활성화한다.
void UEndingWidget::HandleSkipFadeInFinished()
{
    // 이미 크레딧이 끝났거나 복귀 요청을 보냈다면 활성화하지 않는다.
    if (!bCreditsStarted || bOutroStarted ||
        bCompletionRequested || !SkipButton)
    {
        return;
    }

    SkipButton->SetRenderOpacity(1.0f);
    SkipButton->SetIsEnabled(true);
}

// 크레딧 진행 중 스킵을 누르면 즉시 복귀를 요청한다.
void UEndingWidget::HandleSkipClicked()
{
    if (!bCreditsStarted || bOutroStarted ||
        bCompletionRequested || !SkipButton ||
        !SkipButton->GetIsEnabled())
    {
        return;
    }

    // 애니메이션 정리 전에 중복 요청을 차단한다.
    bCompletionRequested = true;

    SkipButton->SetIsEnabled(false);
    SkipButton->SetVisibility(ESlateVisibility::Collapsed);

    // 클릭 애니메이션을 기다리지 않고 UI 연출을 정리한다.
    StopAllAnimations();

    // 실제 컷신 정리와 타이틀 이동은 컨트롤러가 담당한다.
    OnSkipRequested.Broadcast();
}

// 크레딧 완료 시 스킵을 막고 마무리 연출을 시작한다.
void UEndingWidget::HandleCreditsFinished()
{
    if (!bCreditsStarted || bOutroStarted ||
        bCompletionRequested)
    {
        return;
    }

    // 먼저 상태를 변경하여 버튼이 다시 활성화되지 않게 한다.
    bOutroStarted = true;

    if (SkipButton)
    {
        SkipButton->SetIsEnabled(false);
        SkipButton->SetVisibility(ESlateVisibility::Collapsed);
    }

    // 버튼 등장 중 크레딧이 끝난 경우에도 페이드 인을 중단한다.
    if (FadeIn_SkipButton)
    {
        StopAnimation(FadeIn_SkipButton);
    }

    // 없는 애니메이션은 완료된 것으로 취급한다.
    bBackgroundFinished = !FadeIn_Background;
    bThankYouFinished = !FadeInOut_ThankYou;

    if (IM_BlackBackground)
    {
        IM_BlackBackground->SetVisibility(
            ESlateVisibility::HitTestInvisible);

        IM_BlackBackground->SetRenderOpacity(
            FadeIn_Background ? 0.0f : 1.0f);
    }

    if (T_ThankYou)
    {
        T_ThankYou->SetVisibility(
            ESlateVisibility::HitTestInvisible);
        T_ThankYou->SetRenderOpacity(0.0f);
    }

    /// 두 마무리 연출을 같은 시점에 시작한다.
    if (FadeIn_Background)
    {
        PlayAnimation(FadeIn_Background, 0.0f, 1);
    }

    if (FadeInOut_ThankYou)
    {
        PlayAnimation(FadeInOut_ThankYou, 0.0f, 1);
    }

    // 애니메이션이 모두 없는 경우에도 완료 처리한다.
    TryFinishEnding();
}

// 검은 배경의 완료 상태를 기록한다.
void UEndingWidget::HandleBackgroundFinished()
{
    if (!bOutroStarted || bCompletionRequested)
    {
        return;
    }

    bBackgroundFinished = true;

    // 감사 문구 연출이 끝날 때까지 검은 화면을 유지한다.
    if (IM_BlackBackground)
    {
        IM_BlackBackground->SetRenderOpacity(1.0f);
    }

    TryFinishEnding();
}

// 감사 문구 연출의 완료 상태를 기록한다.
void UEndingWidget::HandleThankYouFinished()
{
    if (!bOutroStarted || bCompletionRequested)
    {
        return;
    }

    bThankYouFinished = true;
    TryFinishEnding();
}

// 두 마무리 연출이 모두 끝났을 때 한 번만 완료를 알린다.
void UEndingWidget::TryFinishEnding()
{
    if (!bOutroStarted || bCompletionRequested ||
        !bBackgroundFinished || !bThankYouFinished)
    {
        return;
    }

    bCompletionRequested = true;
    OnCreditsFinished.Broadcast();
}