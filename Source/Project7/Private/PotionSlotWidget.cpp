#include "PotionSlotWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"

// 사용 애니메이션의 완료 이벤트를 연결한다.
void UPotionSlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (AN_PotionUse)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this,
            &UPotionSlotWidget::HandleUseFinished
        );

        BindToAnimationFinished(AN_PotionUse, FinishedEvent);
    }
}

// 획득 여부와 사용 가능 여부에 따라 포션 칸을 갱신한다.
void UPotionSlotWidget::SetSlotState(
    bool bUnlocked,
    bool bAvailable
)
{
    // 진행 중인 사용 연출보다 새로 전달받은 상태를 우선한다.
    bUsing = false;

    if (AN_PotionUse)
    {
        StopAnimation(AN_PotionUse);
    }

    // 미획득 칸은 숨기고, 획득한 칸은 클릭을 막지 않도록 표시한다.
    SetVisibility(
        bUnlocked
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed
    );

    ApplyTexture(bAvailable);
}

// 실제 포션 사용 성공 시 사용 애니메이션을 재생한다.
void UPotionSlotWidget::PlayUseFeedback()
{
    // 같은 칸의 사용 애니메이션이 중복 재생되는 것을 막는다.
    if (bUsing)
    {
        return;
    }

    bUsing = true;

    // 사용 연출 중에는 사용 가능한 포션 이미지를 유지한다.
    ApplyTexture(true);

    if (AN_PotionUse)
    {
        // 한 번 재생하고, 완료 후 위치와 투명도 등을 복구한다.
        PlayAnimation(
            AN_PotionUse,
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            true
        );
    }
    else
    {
        // 애니메이션이 없으면 바로 소진 상태로 변경한다.
        HandleUseFinished();
    }
}

// 사용 애니메이션 완료 후 소진 이미지로 변경한다.
void UPotionSlotWidget::HandleUseFinished()
{
    if (!bUsing)
    {
        return;
    }

    bUsing = false;

    ApplyTexture(false);
}

// 사용 가능 여부에 맞는 텍스처를 적용한다.
void UPotionSlotWidget::ApplyTexture(bool bAvailable)
{
    if (!IM_Potion)
    {
        return;
    }

    UTexture2D* PotionTexture = bAvailable
        ? AvailableTexture.Get()
        : EmptyTexture.Get();

    if (PotionTexture)
    {
        // 디자이너에서 지정한 이미지 크기를 유지한다.
        IM_Potion->SetBrushFromTexture(PotionTexture, false);
    }
}