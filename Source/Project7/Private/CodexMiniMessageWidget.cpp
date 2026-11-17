#include "CodexMiniMessageWidget.h"

#include "A7FieldGuideComponent.h"
#include "Animation/WidgetAnimation.h"
#include "GameFramework/Pawn.h"

// 최초 생성 시 애니메이션 종료 이벤트를 연결한다.
void UCodexMiniMessageWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // 알림이 키보드 포커스를 가져가지 않도록 한다.
    SetIsFocusable(false);

    if (AN_Message_CodexMiniOP)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;

        FinishedEvent.BindDynamic(
            this,
            &UCodexMiniMessageWidget::HandleMessageFinished
        );

        BindToAnimationFinished(
            AN_Message_CodexMiniOP,
            FinishedEvent
        );
    }
}

// HUD에 배치되면 플레이어의 도감 컴포넌트를 연결한다.
void UCodexMiniMessageWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bWidgetReady = true;
    bMessagePlaying = false;
    PendingMessageCount = 0;

    // 등록 이벤트가 발생하기 전에는 표시하지 않는다.
    SetVisibility(ESlateVisibility::Hidden);

    UA7FieldGuideComponent* ComponentToBind =
        FieldGuideComponent.Get();

    if (APawn* Pawn = GetOwningPlayerPawn())
    {
        ComponentToBind =
            Pawn->FindComponentByClass<UA7FieldGuideComponent>();
    }

    SetFieldGuideComponent(ComponentToBind);
}

// HUD가 제거되면 이벤트 연결과 남은 재생을 정리한다.
void UCodexMiniMessageWidget::NativeDestruct()
{
    bWidgetReady = false;
    bMessagePlaying = false;
    PendingMessageCount = 0;

    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this,
            &UCodexMiniMessageWidget::HandleGuideEntryRegistered
        );
    }

    if (AN_Message_CodexMiniOP)
    {
        StopAnimation(AN_Message_CodexMiniOP);
    }

    SetVisibility(ESlateVisibility::Hidden);

    Super::NativeDestruct();
}

// 이전 연결을 해제하고 새 도감 컴포넌트를 연결한다.
void UCodexMiniMessageWidget::SetFieldGuideComponent(
    UA7FieldGuideComponent* NewComponent
)
{
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this,
            &UCodexMiniMessageWidget::HandleGuideEntryRegistered
        );
    }

    FieldGuideComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    if (bWidgetReady && IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.AddUniqueDynamic(
            this,
            &UCodexMiniMessageWidget::HandleGuideEntryRegistered
        );
    }
}

// 등록된 항목의 종류를 확인한다.
void UCodexMiniMessageWidget::HandleGuideEntryRegistered(
    FName EntryID
)
{
    if (!bWidgetReady || !IsValid(FieldGuideComponent))
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!FieldGuideComponent->GetGuideEntry(
        EntryID,
        EntryData))
    {
        return;
    }

    // 오브젝트는 별도의 도감 자동 열기 기능에서 처리한다.
    // 여기서는 수집품·몬스터 최초 등록만 알림으로 표시한다.
    if (EntryData.Category != EA7GuideCategory::Collectible &&
        EntryData.Category != EA7GuideCategory::Monster)
    {
        return;
    }

    ShowMessage();
}

// 재생 중인 알림을 끊지 않고 다음 알림으로 예약한다.
void UCodexMiniMessageWidget::ShowMessage()
{
    if (!bWidgetReady || !AN_Message_CodexMiniOP)
    {
        return;
    }

    ++PendingMessageCount;

    PlayNextMessage();
}

// 대기 중인 알림을 한 회 재생한다.
void UCodexMiniMessageWidget::PlayNextMessage()
{
    if (!bWidgetReady ||
        bMessagePlaying ||
        PendingMessageCount <= 0 ||
        !AN_Message_CodexMiniOP)
    {
        return;
    }

    --PendingMessageCount;
    bMessagePlaying = true;

    // 알림과 자식 이미지 모두 마우스 입력을 가로막지 않는다.
    SetVisibility(ESlateVisibility::HitTestInvisible);

    // 한 애니메이션 안에 등장과 사라짐이 모두 포함되어 있다.
    PlayAnimation(
        AN_Message_CodexMiniOP,
        0.0f,                           // 처음부터 재생
        1,                              // 한 번만 재생
        EUMGSequencePlayMode::Forward,
        1.0f,                           // 제작한 속도 그대로
        false                           // 마지막 상태 유지
    );
}

// 한 회 종료 후 숨기고, 다음 등록 알림이 있으면 이어서 재생한다.
void UCodexMiniMessageWidget::HandleMessageFinished()
{
    if (!bWidgetReady || !bMessagePlaying)
    {
        return;
    }

    bMessagePlaying = false;

    SetVisibility(ESlateVisibility::Hidden);

    PlayNextMessage();
}