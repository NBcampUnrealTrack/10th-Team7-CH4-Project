#include "ConfirmPopupWidget.h"

#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "ConfirmPopup"

UConfirmPopupWidget::UConfirmPopupWidget(
    const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SaveContent.Title =
        LOCTEXT("SaveTitle", "저장하시겠습니까?");

    SaveContent.Contents =
        LOCTEXT(
            "SaveContents",
            "현재 진행 상황을 저장합니다.\n기존 저장 기록은 덮어씁니다."
        );

    LoadContent.Title =
        LOCTEXT("LoadTitle", "저장 기록을 불러오시겠습니까?");

    LoadContent.Contents =
        LOCTEXT(
            "LoadContents",
            "마지막 저장 시점으로 돌아갑니다.\n저장하지 않은 진행 상황은 사라집니다."
        );

    SanctuaryContent.Title =
        LOCTEXT("SanctuaryTitle", "성소로 돌아가시겠습니까?");

    SanctuaryContent.Contents =
        LOCTEXT(
            "SanctuaryContents",
            "성소로 복귀하면 진행 상황이 자동 저장됩니다."
        );

    TitleContent.Title =
        LOCTEXT("TitleTitle", "타이틀로 돌아가시겠습니까?");

    TitleContent.Contents =
        LOCTEXT(
            "TitleContents",
            "저장하지 않은 진행 상황은 모두 사라집니다."
        );

    QuitContent.Title =
        LOCTEXT("QuitTitle", "게임을 종료하시겠습니까?");

    QuitContent.Contents =
        LOCTEXT(
            "QuitContents",
            "저장하지 않은 진행 상황은 모두 사라집니다."
        );

    StageTravelContent.Title =
        LOCTEXT(
            "StageTravelTitle",
            "선택한 탐험지로 이동하시겠습니까?"
        );

    StageTravelContent.Contents =
        LOCTEXT(
            "StageTravelContents",
            "선택한 탐험지로 이동합니다."
        );
}

void UConfirmPopupWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (BTW_Yes)
    {
        BTW_Yes->OnClicked.AddUniqueDynamic(
            this,
            &UConfirmPopupWidget::HandleYesClicked
        );
    }

    if (BTW_No)
    {
        BTW_No->OnClicked.AddUniqueDynamic(
            this,
            &UConfirmPopupWidget::HandleNoClicked
        );
    }
}

void UConfirmPopupWidget::NativePreConstruct()
{
    Super::NativePreConstruct();

    RefreshContent();
}

void UConfirmPopupWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bResponseSent = false;

    if (BTW_Yes)
    {
        BTW_Yes->SetIsEnabled(true);
    }

    if (BTW_No)
    {
        BTW_No->SetIsEnabled(true);
    }

    RefreshContent();
}

void UConfirmPopupWidget::SetConfirmationAction(
    EMenuConfirmAction NewAction)
{
    CurrentAction = NewAction;
    RefreshContent();
}

const FMenuConfirmContent& UConfirmPopupWidget::GetContent(
    EMenuConfirmAction Action) const
{
    switch (Action)
    {
    case EMenuConfirmAction::Save:
        return SaveContent;

    case EMenuConfirmAction::Load:
        return LoadContent;

    case EMenuConfirmAction::Sanctuary:
        return SanctuaryContent;

    case EMenuConfirmAction::Title:
        return TitleContent;

    case EMenuConfirmAction::Quit:
        return QuitContent;

    case EMenuConfirmAction::StageTravel:
        return StageTravelContent;

    default:
        return SaveContent;
    }
}

void UConfirmPopupWidget::RefreshContent()
{
    const EMenuConfirmAction DisplayAction =
        IsDesignTime() ? PreviewAction : CurrentAction;

    const FMenuConfirmContent& Content = GetContent(DisplayAction);

    if (T_Title)
    {
        T_Title->SetText(Content.Title);
    }

    if (T_Contents)
    {
        T_Contents->SetText(Content.Contents);
    }

    if (IM_Icon)
    {
        if (IsValid(Content.Icon.Get()))
        {
            IM_Icon->SetBrushFromTexture(Content.Icon.Get(), false);
            IM_Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        }
        else
        {
            IM_Icon->SetVisibility(ESlateVisibility::Hidden);
        }
    }
}

void UConfirmPopupWidget::HandleYesClicked()
{
    if (bResponseSent)
    {
        return;
    }

    bResponseSent = true;

    if (BTW_Yes)
    {
        BTW_Yes->SetIsEnabled(false);
    }

    if (BTW_No)
    {
        BTW_No->SetIsEnabled(false);
    }

    // 메뉴가 팝업을 정리하고 실제 작업을 실행한다.
    OnConfirmed.Broadcast(CurrentAction);
}

void UConfirmPopupWidget::HandleNoClicked()
{
    if (bResponseSent)
    {
        return;
    }

    bResponseSent = true;

    // 메뉴가 팝업을 정리하고 메뉴 입력으로 복귀한다.
    OnCancelled.Broadcast();
}

FReply UConfirmPopupWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        if (!InKeyEvent.IsRepeat())
        {
            HandleNoClicked();
        }

        // ESC가 뒤쪽 메뉴로 전달되지 않도록 처리한다.
        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry,
        InKeyEvent
    );
}

#undef LOCTEXT_NAMESPACE