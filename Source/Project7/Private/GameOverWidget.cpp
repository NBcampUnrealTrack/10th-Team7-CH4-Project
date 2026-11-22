#include "GameOverWidget.h"

#include "Animation/WidgetAnimation.h"

void UGameOverWidget::PlayGameOver()
{
    // 중복 실행을 방지한다.
    if (CurrentStep != 0)
    {
        return;
    }

    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.0f);

    CurrentStep = 1;
    PlayCurrentStep();
}

void UGameOverWidget::PlayCurrentStep()
{
    UWidgetAnimation* Animation = nullptr;

    switch (CurrentStep)
    {
    case 1:
        Animation = AN_Character_OP.Get();
        break;

    case 2:
        Animation = AN_Coment1_OP.Get();
        break;

    case 3:
        Animation = AN_Coment2_OP.Get();
        break;

    default:
        // 화면을 유지한 상태에서 이동 담당자에게 완료를 알린다.
        OnSequenceFinished.Broadcast();
        return;
    }

    if (!IsValid(Animation))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[GameOver] Animation Missing: Step %d"),
            CurrentStep);

        // 누락된 애니메이션 때문에 영구 정지되지 않도록 한다.
        ++CurrentStep;
        PlayCurrentStep();
        return;
    }

    // 한 번 재생하고 최종 자세를 유지한다.
    PlayAnimation(
        Animation,
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false);
}

void UGameOverWidget::OnAnimationFinished_Implementation(
    const UWidgetAnimation* Animation)
{
    Super::OnAnimationFinished_Implementation(Animation);

    // 현재 단계의 애니메이션이 끝났을 때만 다음으로 넘어간다.
    const bool bExpectedAnimation =
        (CurrentStep == 1 && Animation == AN_Character_OP.Get()) ||
        (CurrentStep == 2 && Animation == AN_Coment1_OP.Get()) ||
        (CurrentStep == 3 && Animation == AN_Coment2_OP.Get());

    if (!bExpectedAnimation)
    {
        return;
    }

    ++CurrentStep;
    PlayCurrentStep();
}