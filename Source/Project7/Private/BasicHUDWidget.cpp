#include "BasicHUDWidget.h"

#include "PotionSlotWidget.h"
#include "GuideInteractionComponent.h"
#include "Components/Image.h"

// 포션 칸을 왼쪽부터 순서대로 배열에 등록한다.
void UBasicHUDWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    PotionSlots =
    {
        PotionSlot_01,
        PotionSlot_02,
        PotionSlot_03,
        PotionSlot_04,
        PotionSlot_05,
        PotionSlot_06
    };

    // 최초 데이터를 받기 전에는 포션 칸을 숨긴다.
    for (UPotionSlotWidget* PotionSlot : PotionSlots)
    {
        if (PotionSlot)
        {
            PotionSlot->SetSlotState(false, false);
        }
    }
}

// 게임 시작, 충전, 최대 횟수 변경 시 포션 상태를 갱신한다.
void UBasicHUDWidget::SetPotionState(
    int32 Remaining,
    int32 Capacity
)
{
    // 최대 횟수는 배치된 포션 칸 수를 넘지 않도록 제한한다.
    LastCapacity = FMath::Clamp(Capacity, 0, PotionSlots.Num());

    // 남은 횟수는 획득한 최대 횟수 안으로 제한한다.
    LastRemaining = FMath::Clamp(Remaining, 0, LastCapacity);

    bPotionStateInitialized = true;

    for (int32 Index = 0; Index < PotionSlots.Num(); ++Index)
    {
        UPotionSlotWidget* PotionSlot = PotionSlots[Index];

        if (!PotionSlot)
        {
            continue;
        }

        // 최대 횟수 안의 칸만 표시한다.
        const bool bUnlocked = Index < LastCapacity;

        // 남은 횟수만큼 왼쪽부터 사용 가능한 상태로 표시한다.
        const bool bAvailable = Index < LastRemaining;

        PotionSlot->SetSlotState(bUnlocked, bAvailable);
    }
}

// 사용 성공 후 남은 횟수를 받아 해당 칸의 사용 연출을 재생한다.
void UBasicHUDWidget::NotifyPotionUsed(int32 RemainingAfterUse)
{
    // 최대 횟수를 알 수 없으므로 최초 상태 설정 전에는 처리하지 않는다.
    if (!bPotionStateInitialized)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Call SetPotionState before NotifyPotionUsed.")
        );

        return;
    }

    RemainingAfterUse = FMath::Clamp(
        RemainingAfterUse,
        0,
        LastCapacity
    );

    // 같은 사용 결과가 중복 전달되면 무시한다.
    if (RemainingAfterUse == LastRemaining)
    {
        return;
    }

    // 한 칸 소모가 아닌 변경은 연출 없이 전달받은 상태로 맞춘다.
    if (RemainingAfterUse != LastRemaining - 1)
    {
        SetPotionState(RemainingAfterUse, LastCapacity);
        return;
    }

    // 사용 후 남은 횟수가 이번에 소진한 칸의 배열 번호가 된다.
    const int32 UsedSlotIndex = RemainingAfterUse;

    LastRemaining = RemainingAfterUse;

    if (PotionSlots.IsValidIndex(UsedSlotIndex))
    {
        UPotionSlotWidget* UsedSlot = PotionSlots[UsedSlotIndex];

        if (UsedSlot)
        {
            UsedSlot->PlayUseFeedback();
        }
    }
}

void UBasicHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 화면에 다시 추가된 경우에도 이벤트를 중복 없이 연결한다.
    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged
        );
    }

    RefreshInteractionPrompt();
}

void UBasicHUDWidget::NativeDestruct()
{
    // 화면에서 제거된 HUD가 대상 변경 이벤트를 받지 않도록 해제한다.
    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged
        );
    }

    Super::NativeDestruct();
}

void UBasicHUDWidget::SetGuideInteractionComponent(
    UGuideInteractionComponent* NewComponent)
{
    // 이전 플레이어의 컴포넌트에 연결되어 있던 이벤트를 해제한다.
    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged
        );
    }

    GuideInteractionComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged
        );
    }

    // 연결 전에 이미 대상이 선택되어 있었다면 바로 표시한다.
    RefreshInteractionPrompt();
}

void UBasicHUDWidget::HandleInteractionTargetChanged(
    AA7GuideInteractable* NewTarget)
{
    // 이벤트로 전달된 대상 대신 컴포넌트의 현재 상태를 기준으로 갱신한다.
    RefreshInteractionPrompt();
}

void UBasicHUDWidget::RefreshInteractionPrompt()
{
    if (!IsValid(IM_Interaction))
    {
        return;
    }

    const bool bShowInteractionPrompt =
        IsValid(GuideInteractionComponent)
        && GuideInteractionComponent->CanInteract();

    // 안내 이미지는 마우스 입력을 가로채지 않도록 표시한다.
    IM_Interaction->SetVisibility(
        bShowInteractionPrompt
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed
    );
}