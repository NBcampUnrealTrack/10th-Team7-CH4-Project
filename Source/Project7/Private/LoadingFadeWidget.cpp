#include "LoadingFadeWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Widget.h"

void ULoadingFadeWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // UI Only 입력 모드에서 키보드 포커스를 받을 수 있게 한다.
    SetIsFocusable(true);
}

void ULoadingFadeWidget::NativeDestruct()
{
    // 제거되는 도중 완료 이벤트가 발생하지 않게 정리한다.
    StopCurrentAnimations();

    Super::NativeDestruct();
}

bool ULoadingFadeWidget::HasRequiredWidgets() const
{
    return IsValid(IM_Black_Background.Get()) &&
        IsValid(IM_Character.Get()) &&
        IsValid(T_Loading.Get());
}

void ULoadingFadeWidget::StopCurrentAnimations()
{
    // 먼저 상태와 대기 목록을 해제해야
    // 중단된 애니메이션이 정상 완료로 처리되지 않는다.
    CurrentPhase = EFadePhase::None;
    PendingAnimations.Empty();

    StopAllAnimations();
}

void ULoadingFadeWidget::PrepareVisibleWidgets()
{
    SetVisibility(ESlateVisibility::Visible);
    SetRenderOpacity(1.0f);

    // 배경은 화면 전체를 덮고 마우스 입력도 받도록 한다.
    IM_Black_Background->SetVisibility(
        ESlateVisibility::Visible
    );

    // 캐릭터와 글자는 화면에 보이되 입력을 가로막지 않는다.
    IM_Character->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    T_Loading->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );
}

void ULoadingFadeWidget::ApplyCoveredAppearance()
{
    PrepareVisibleWidgets();

    // 맵 로딩 대기 중에는 완전히 가려진 상태를 유지한다.
    IM_Black_Background->SetRenderOpacity(1.0f);
    IM_Character->SetRenderOpacity(1.0f);
    T_Loading->SetRenderOpacity(1.0f);
}

void ULoadingFadeWidget::PlayOnce(
    UWidgetAnimation* Animation)
{
    PlayAnimation(
        Animation,
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );
}

void ULoadingFadeWidget::PlayCover()
{
    // 이미 시작·대기·종료 연출 중이면 중복 시작하지 않는다.
    if (CurrentPhase == EFadePhase::Cover ||
        CurrentPhase == EFadePhase::Waiting ||
        CurrentPhase == EFadePhase::Reveal)
    {
        return;
    }

    if (!HasRequiredWidgets() ||
        !IsValid(AN_Black_OP.Get()) ||
        !IsValid(AN_Character_OP.Get()) ||
        !IsValid(AN_T_Loading_OP.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Cover Widgets Or Animations Missing")
        );

        return;
    }

    StopCurrentAnimations();
    PrepareVisibleWidgets();

    // OP의 0초 키가 적용되기 전 초기 표시 상태.
    IM_Black_Background->SetRenderOpacity(0.0f);
    IM_Character->SetRenderOpacity(0.0f);
    T_Loading->SetRenderOpacity(0.0f);

    CurrentPhase = EFadePhase::Cover;

    // 재생 전에 세 개 모두 등록한다.
    // 짧은 애니메이션이 먼저 끝나도 전체 완료로 오인하지 않는다.
    PendingAnimations.Add(AN_Black_OP.Get());
    PendingAnimations.Add(AN_Character_OP.Get());
    PendingAnimations.Add(AN_T_Loading_OP.Get());

    // 같은 프레임에 시작하므로 동시에 재생된다.
    PlayOnce(AN_Black_OP.Get());
    PlayOnce(AN_Character_OP.Get());
    PlayOnce(AN_T_Loading_OP.Get());
}

void ULoadingFadeWidget::ShowCovered()
{
    if (!HasRequiredWidgets())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Covered Widgets Missing")
        );

        return;
    }

    StopCurrentAnimations();

    // 도착 맵에서는 OP를 다시 재생하지 않고
    // 처음부터 완전히 검은 화면으로 표시한다.
    ApplyCoveredAppearance();

    CurrentPhase = EFadePhase::Waiting;
}

void ULoadingFadeWidget::PlayReveal()
{
    // OP가 끝났거나 ShowCovered가 호출된 뒤에만 실행한다.
    // 실제 맵 준비 완료 여부는 외부 담당 코드가 판단한다.
    if (CurrentPhase != EFadePhase::Waiting)
    {
        return;
    }

    if (!HasRequiredWidgets() ||
        !IsValid(AN_Black_ED.Get()) ||
        !IsValid(AN_Character_ED.Get()) ||
        !IsValid(AN_T_Loading_ED.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Loading] Reveal Widgets Or Animations Missing")
        );

        return;
    }

    StopCurrentAnimations();
    ApplyCoveredAppearance();

    CurrentPhase = EFadePhase::Reveal;

    PendingAnimations.Add(AN_Black_ED.Get());
    PendingAnimations.Add(AN_Character_ED.Get());
    PendingAnimations.Add(AN_T_Loading_ED.Get());

    PlayOnce(AN_Black_ED.Get());
    PlayOnce(AN_Character_ED.Get());
    PlayOnce(AN_T_Loading_ED.Get());
}

void ULoadingFadeWidget::OnAnimationFinished_Implementation(
    const UWidgetAnimation* Animation)
{
    Super::OnAnimationFinished_Implementation(Animation);

    if (CurrentPhase != EFadePhase::Cover &&
        CurrentPhase != EFadePhase::Reveal)
    {
        return;
    }

    // 현재 단계의 애니메이션이 아니라면 무시한다.
    if (PendingAnimations.Remove(Animation) == 0)
    {
        return;
    }

    // 아직 하나라도 재생 중이면 기다린다.
    if (PendingAnimations.Num() > 0)
    {
        return;
    }

    if (CurrentPhase == EFadePhase::Cover)
    {
        // OP가 모두 끝나면 검은 화면을 유지한다.
        ApplyCoveredAppearance();

        CurrentPhase = EFadePhase::Waiting;

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[Loading] All OP Animations Finished")
        );

        // 외부에서는 이 알림을 받은 뒤 맵 이동을 시작한다.
        OnCoverFinished.Broadcast();
        return;
    }

    CurrentPhase = EFadePhase::Finished;

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Loading] All ED Animations Finished")
    );

    // 위젯 제거와 게임 입력 복원은 외부에서 처리한다.
    OnRevealFinished.Broadcast();
}

bool ULoadingFadeWidget::IsTransitionReady() const
{
    return HasRequiredWidgets() &&
        IsValid(AN_Black_OP.Get()) &&
        IsValid(AN_Character_OP.Get()) &&
        IsValid(AN_T_Loading_OP.Get()) &&
        IsValid(AN_Black_ED.Get()) &&
        IsValid(AN_Character_ED.Get()) &&
        IsValid(AN_T_Loading_ED.Get());
}