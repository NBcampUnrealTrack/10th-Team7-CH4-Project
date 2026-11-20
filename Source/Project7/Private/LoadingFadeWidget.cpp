#include "LoadingFadeWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"

void ULoadingFadeWidget::PlayCover()
{
    if (bCoverPlaying || bRevealPlaying)
    {
        return;
    }

    if (!IsValid(AN_Black_OP.Get()) ||
        !IsValid(IM_Black_Background.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Cover Animation Or Image Missing")
        );

        return;
    }

    StopAllAnimations();

    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.0f);

    IM_Black_Background->SetRenderOpacity(0.0f);

    bCoverPlaying = true;

    PlayAnimation(
        AN_Black_OP.Get(),
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );
}

void ULoadingFadeWidget::ShowCovered()
{
    // 먼저 상태를 해제하여 중단된 애니메이션의
    // 종료 처리가 실행되지 않도록 한다.
    bCoverPlaying = false;
    bRevealPlaying = false;

    StopAllAnimations();

    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.0f);

    if (IM_Black_Background)
    {
        IM_Black_Background->SetRenderOpacity(1.0f);
    }
}

void ULoadingFadeWidget::PlayReveal()
{
    if (bCoverPlaying || bRevealPlaying)
    {
        return;
    }

    if (!IsValid(AN_Character_Idle_Ed.Get()) ||
        !IsValid(AN_Black_ED.Get()) ||
        !IsValid(AN_T_Loading_ED.Get()) ||
        !IsValid(IM_Black_Background.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Reveal Animation Or Image Missing")
        );

        return;
    }

    ShowCovered();

    bCharacterFinished = false;
    bBlackFinished = false;
    bTextFinished = false;

    bRevealPlaying = true;

    PlayAnimation(
        AN_Character_Idle_Ed.Get(),
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );

    PlayAnimation(
        AN_Black_ED.Get(),
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );

    PlayAnimation(
        AN_T_Loading_ED.Get(),
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );
}

void ULoadingFadeWidget::OnAnimationFinished_Implementation(
    const UWidgetAnimation* Animation)
{
    Super::OnAnimationFinished_Implementation(Animation);

    if (bCoverPlaying &&
        Animation == AN_Black_OP.Get())
    {
        bCoverPlaying = false;

        // 애니메이션 종료 후에도 검은 화면을 유지한다.
        if (IM_Black_Background)
        {
            IM_Black_Background->SetRenderOpacity(1.0f);
        }

        OnCoverFinished.Broadcast();
        return;
    }

    if (!bRevealPlaying)
    {
        return;
    }

    if (Animation == AN_Character_Idle_Ed.Get())
    {
        bCharacterFinished = true;
    }
    else if (Animation == AN_Black_ED.Get())
    {
        bBlackFinished = true;
    }
    else if (Animation == AN_T_Loading_ED.Get())
    {
        bTextFinished = true;
    }

    CheckRevealFinished();
}

void ULoadingFadeWidget::CheckRevealFinished()
{
    if (!bRevealPlaying ||
        !bCharacterFinished ||
        !bBlackFinished ||
        !bTextFinished)
    {
        return;
    }

    bRevealPlaying = false;

    OnRevealFinished.Broadcast();
}