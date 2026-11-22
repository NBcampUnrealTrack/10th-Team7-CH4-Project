#include "StageSelectWidget.h"

#include "A7GameInstance.h"
#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

void UStageSelectWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (BTN_ButtonA)
    {
        BTN_ButtonA->OnClicked.AddUniqueDynamic(
            this,
            &UStageSelectWidget::HandleStageAClicked
        );
    }

    if (BTN_ButtonB)
    {
        BTN_ButtonB->OnClicked.AddUniqueDynamic(
            this,
            &UStageSelectWidget::HandleStageBClicked
        );
    }

    if (BTN_ButtonBoss)
    {
        BTN_ButtonBoss->OnClicked.AddUniqueDynamic(
            this,
            &UStageSelectWidget::HandleBossClicked
        );
    }

    if (BTN_ESC)
    {
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this,
            &UStageSelectWidget::RequestClose
        );
    }
}

void UStageSelectWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bClosing = false;
    bTravelRequested = false;
    PendingLevelName = NAME_None;

    SetIsEnabled(true);
    SetVisibility(ESlateVisibility::Visible);

    // 메시지는 처음에는 숨기고 클릭을 가로막지 않는다.
    if (IM_Message_Denied)
    {
        IM_Message_Denied->SetRenderOpacity(0.0f);

        IM_Message_Denied->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );
    }

    RefreshBossButton();
    FocusScreen(this);
}

void UStageSelectWidget::NativeDestruct()
{
    bClosing = true;

    ClearConfirmPopup();
    StopAllAnimations();

    Super::NativeDestruct();
}

FReply UStageSelectWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        if (!InKeyEvent.IsRepeat())
        {
            // 팝업이 있으면 팝업만 닫는다.
            if (IsValid(ConfirmPopup.Get()))
            {
                HandleCancelled();
            }
            else
            {
                RequestClose();
            }
        }

        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry,
        InKeyEvent
    );
}

void UStageSelectWidget::FocusScreen(UUserWidget* Screen)
{
    APlayerController* PC = GetOwningPlayer();

    if (!IsValid(PC) || !IsValid(Screen))
    {
        return;
    }

    FInputModeUIOnly InputMode;

    InputMode.SetWidgetToFocus(Screen->TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    PC->SetInputMode(InputMode);
    PC->bShowMouseCursor = true;
}

bool UStageSelectWidget::IsBossUnlocked() const
{
    const UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    // GameInstance가 없으면 잠긴 것으로 처리한다.
    return IsValid(Instance) && Instance->IsBossUnlocked();
}

void UStageSelectWidget::RefreshBossButton()
{
    if (!IsValid(BTN_ButtonBoss.Get()))
    {
        return;
    }

    const bool bUnlocked = IsBossUnlocked();

    UTexture2D* NormalImage = bUnlocked
        ? BossNormalImage.Get()
        : BossLockedImage.Get();

    UTexture2D* HoveredImage = bUnlocked
        ? BossHoveredImage.Get()
        : BossLockedImage.Get();

    // 클릭 안내가 필요하므로 잠겨 있어도 활성화한다.
    BTN_ButtonBoss->SetIsEnabled(true);

    if (!IsValid(NormalImage) || !IsValid(HoveredImage))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[StageSelect] Boss Button Images Missing")
        );

        return;
    }

    FButtonStyle Style = BTN_ButtonBoss->GetStyle();

    Style.Normal.SetResourceObject(NormalImage);
    Style.Hovered.SetResourceObject(HoveredImage);
    Style.Pressed.SetResourceObject(HoveredImage);
    Style.Disabled.SetResourceObject(NormalImage);

    Style.Normal.TintColor = FSlateColor(FLinearColor::White);
    Style.Hovered.TintColor = FSlateColor(FLinearColor::White);
    Style.Pressed.TintColor = FSlateColor(FLinearColor::White);
    Style.Disabled.TintColor = FSlateColor(FLinearColor::White);

    BTN_ButtonBoss->SetStyle(Style);
}

void UStageSelectWidget::ShowDeniedMessage()
{
    if (!IsValid(IM_Message_Denied.Get()) ||
        !IsValid(AN_Message_Denied.Get()))
    {
        return;
    }

    // 다시 클릭하면 처음부터 2초 전체를 재생한다.
    StopAnimation(AN_Message_Denied.Get());

    IM_Message_Denied->SetRenderOpacity(0.0f);

    PlayAnimation(
        AN_Message_Denied.Get(),
        0.0f,
        1,
        EUMGSequencePlayMode::Forward,
        1.0f,
        false
    );
}

void UStageSelectWidget::HandleStageAClicked()
{
    OpenTravelConfirmation(StageALevelName);
}

void UStageSelectWidget::HandleStageBClicked()
{
    OpenTravelConfirmation(StageBLevelName);
}

void UStageSelectWidget::HandleBossClicked()
{
    if (bClosing ||
        bTravelRequested ||
        IsValid(ConfirmPopup.Get()))
    {
        return;
    }

    RefreshBossButton();

    if (!IsBossUnlocked())
    {
        ShowDeniedMessage();
        return;
    }

    OpenTravelConfirmation(BossLevelName);
}

void UStageSelectWidget::OpenTravelConfirmation(
    FName LevelName)
{
    if (bClosing ||
        bTravelRequested ||
        IsValid(ConfirmPopup.Get()) ||
        LevelName.IsNone())
    {
        return;
    }

    APlayerController* PC = GetOwningPlayer();

    if (!IsValid(PC) || !ConfirmPopupClass)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[StageSelect] PlayerController Or Popup Class Missing")
        );

        return;
    }

    ConfirmPopup = CreateWidget<UConfirmPopupWidget>(
        PC,
        ConfirmPopupClass
    );

    if (!IsValid(ConfirmPopup.Get()))
    {
        return;
    }

    PendingLevelName = LevelName;

    ConfirmPopup->SetConfirmationAction(
        EMenuConfirmAction::StageTravel
    );

    ConfirmPopup->OnConfirmed.AddUniqueDynamic(
        this,
        &UStageSelectWidget::HandleConfirmed
    );

    ConfirmPopup->OnCancelled.AddUniqueDynamic(
        this,
        &UStageSelectWidget::HandleCancelled
    );

    // 팝업은 별도의 Viewport 위젯이므로,
    // 선택 화면만 비활성화해도 팝업은 클릭할 수 있다.
    SetIsEnabled(false);

    ConfirmPopup->AddToViewport(100);
    FocusScreen(ConfirmPopup.Get());
}

void UStageSelectWidget::HandleCancelled()
{
    ClearConfirmPopup();

    PendingLevelName = NAME_None;

    if (bClosing)
    {
        return;
    }

    SetIsEnabled(true);

    RefreshBossButton();
    FocusScreen(this);
}

void UStageSelectWidget::HandleConfirmed(
    EMenuConfirmAction Action)
{
    if (Action != EMenuConfirmAction::StageTravel ||
        bClosing ||
        bTravelRequested)
    {
        return;
    }

    const FName SelectedLevel = PendingLevelName;

    ClearConfirmPopup();
    PendingLevelName = NAME_None;

    SetIsEnabled(true);
    FocusScreen(this);

    if (SelectedLevel.IsNone())
    {
        return;
    }

    // Yes를 누른 시점에도 보스 해금 여부를 확인한다.
    if (SelectedLevel == BossLevelName &&
        !IsBossUnlocked())
    {
        RefreshBossButton();
        ShowDeniedMessage();
        return;
    }

    // 다음 단계에서 실제 이동 담당 코드를 연결한다.
    // 연결되지 않았다면 창을 유지한다.
    if (!OnStageTravelRequested.IsBound())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[StageSelect] Travel Not Connected: %s"),
            *SelectedLevel.ToString()
        );

        return;
    }

    bTravelRequested = true;
    SetIsEnabled(false);

    OnStageTravelRequested.Broadcast(SelectedLevel);
}

void UStageSelectWidget::ClearConfirmPopup()
{
    if (!IsValid(ConfirmPopup.Get()))
    {
        ConfirmPopup = nullptr;
        return;
    }

    ConfirmPopup->OnConfirmed.RemoveDynamic(
        this,
        &UStageSelectWidget::HandleConfirmed
    );

    ConfirmPopup->OnCancelled.RemoveDynamic(
        this,
        &UStageSelectWidget::HandleCancelled
    );

    ConfirmPopup->RemoveFromParent();
    ConfirmPopup = nullptr;
}

void UStageSelectWidget::RequestClose()
{
    if (bClosing || bTravelRequested)
    {
        return;
    }

    // 팝업이 열려 있다면 선택 창까지 닫지 않는다.
    if (IsValid(ConfirmPopup.Get()))
    {
        HandleCancelled();
        return;
    }

    bClosing = true;

    StopAllAnimations();

    APlayerController* PC = GetOwningPlayer();

    RemoveFromParent();

    if (IsValid(PC))
    {
        FInputModeGameOnly InputMode;

        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }
}

void UStageSelectWidget::RestoreAfterTravelFailure()
{
    bTravelRequested = false;

    SetIsEnabled(true);
    SetVisibility(ESlateVisibility::Visible);

    RefreshBossButton();
    FocusScreen(this);
}