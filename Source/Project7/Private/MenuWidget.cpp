#include "MenuWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "CodexWidget.h"
#include "StatWidget.h"
#include "A7FieldGuideComponent.h"
#include "GameFramework/Pawn.h"
#include "A7GameInstance.h"

void UMenuWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (BTN_ESC)
    {
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this,
            &UMenuWidget::RequestCloseMenu
        );
    }

    if (BTN_Icon_Codex)
    {
        BTN_Icon_Codex->OnClicked.AddUniqueDynamic(
            this,
            &UMenuWidget::HandleCodexClicked
        );
    }

    if (BTN_Icon_Stat)
    {
        BTN_Icon_Stat->OnClicked.AddUniqueDynamic(
            this,
            &UMenuWidget::HandleStatClicked
        );
    }

    if (AN_Menu_Bot_ED)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this,
            &UMenuWidget::HandleCloseAnimationFinished
        );

        BindToAnimationFinished(
            AN_Menu_Bot_ED.Get(),
            FinishedEvent
        );
    }
}

void UMenuWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 메뉴를 열 때 상태를 초기화한다.
    bClosing = false;
    bCloseCompleted = false;
    bLoadRequested = false;

    if (BTN_ESC)
    {
        BTN_ESC->SetIsEnabled(true);
    }

    if (AN_Menu_Bot_OP)
    {
        PlayAnimation(
            AN_Menu_Bot_OP.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
}

void UMenuWidget::NativeDestruct()
{
    bCloseCompleted = true;

    // 레벨 이동 등으로 메뉴가 제거되면
    // 메뉴에서 연 화면도 함께 정리한다.
    ClearChildScreens();

    Super::NativeDestruct();
}

FReply UMenuWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        if (!InKeyEvent.IsRepeat())
        {
            RequestCloseMenu();
        }

        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry,
        InKeyEvent
    );
}

void UMenuWidget::RequestCloseMenu()
{
    if (bClosing || bCloseCompleted || bChildScreenOpen)
    {
        return;
    }

    bClosing = true;

    if (BTN_ESC)
    {
        BTN_ESC->SetIsEnabled(false);
    }

    // 등장 애니메이션과 퇴장 애니메이션이
    // 같은 속성을 동시에 변경하지 않도록 한다.
    if (AN_Menu_Bot_OP)
    {
        StopAnimation(AN_Menu_Bot_OP.Get());
    }

    if (AN_Menu_Bot_ED &&
        AN_Menu_Bot_ED->GetEndTime() >
        AN_Menu_Bot_ED->GetStartTime())
    {
        PlayAnimation(
            AN_Menu_Bot_ED.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
    else
    {
        FinishCloseMenu();
    }
}

void UMenuWidget::HandleCloseAnimationFinished()
{
    if (!bClosing || bCloseCompleted)
    {
        return;
    }

    FinishCloseMenu();
}

void UMenuWidget::FinishCloseMenu()
{
    if (bCloseCompleted)
    {
        return;
    }

    bCloseCompleted = true;

    // 위젯 제거 전에 플레이어 참조를 확보한다.
    APlayerController* PlayerController = GetOwningPlayer();

    RemoveFromParent();

    UGameplayStatics::SetGamePaused(this, false);

    if (IsValid(PlayerController))
    {
        FInputModeGameOnly InputMode;
        PlayerController->SetInputMode(InputMode);
        PlayerController->bShowMouseCursor = false;
    }
}

void UMenuWidget::FocusScreen(UUserWidget* Screen)
{
    APlayerController* PlayerController = GetOwningPlayer();

    if (!IsValid(PlayerController) || !IsValid(Screen))
    {
        return;
    }

    FInputModeUIOnly InputMode;
    InputMode.SetWidgetToFocus(Screen->TakeWidget());
    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock
    );

    PlayerController->SetInputMode(InputMode);
    PlayerController->bShowMouseCursor = true;
}

void UMenuWidget::HandleCodexClicked()
{
    if (bClosing || bCloseCompleted || bChildScreenOpen)
    {
        return;
    }

    APlayerController* PlayerController = GetOwningPlayer();

    if (!IsValid(PlayerController) || !CodexWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] CodexWidgetClass or PlayerController missing")
        );
        return;
    }

    APawn* PlayerPawn = PlayerController->GetPawn();

    UA7FieldGuideComponent* FieldGuide =
        IsValid(PlayerPawn)
        ? PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>()
        : nullptr;

    if (!IsValid(FieldGuide))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] FieldGuideComponent missing")
        );
        return;
    }

    MenuCodexWidget = CreateWidget<UCodexWidget>(
        PlayerController,
        CodexWidgetClass
    );

    if (!IsValid(MenuCodexWidget))
    {
        return;
    }

    // 기존 도감의 데이터 연결과 초기 선택 규칙을 사용한다.
    MenuCodexWidget->SetFieldGuideComponent(FieldGuide);
    MenuCodexWidget->SelectEntryForOpen(NAME_None);

    MenuCodexWidget->OnCloseRequested.AddUniqueDynamic(
        this,
        &UMenuWidget::HandleChildCloseRequested
    );

    bChildScreenOpen = true;

    // 제거하지 않고 숨겨서 메뉴의 상태를 유지한다.
    SetVisibility(ESlateVisibility::Hidden);

    UGameplayStatics::SetGamePaused(this, true);

    MenuCodexWidget->AddToViewport(30);
    FocusScreen(MenuCodexWidget.Get());
}

void UMenuWidget::HandleStatClicked()
{
    if (bClosing || bCloseCompleted || bChildScreenOpen)
    {
        return;
    }

    APlayerController* PlayerController = GetOwningPlayer();

    if (!IsValid(PlayerController) || !StatWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] StatWidgetClass or PlayerController missing")
        );
        return;
    }

    MenuStatWidget = CreateWidget<UStatWidget>(
        PlayerController,
        StatWidgetClass
    );

    if (!IsValid(MenuStatWidget))
    {
        return;
    }

    MenuStatWidget->OnCloseRequested.AddUniqueDynamic(
        this,
        &UMenuWidget::HandleChildCloseRequested
    );

    bChildScreenOpen = true;

    SetVisibility(ESlateVisibility::Hidden);

    UGameplayStatics::SetGamePaused(this, true);

    MenuStatWidget->AddToViewport(30);
    FocusScreen(MenuStatWidget.Get());
}

void UMenuWidget::HandleChildCloseRequested()
{
    if (!bChildScreenOpen || bCloseCompleted)
    {
        return;
    }

    // 메뉴에서 연 도감 또는 스탯 화면을 정리한다.
    ClearChildScreens();

    // 숨겨진 메뉴도 제거하고 게임 입력을 복원한다.
    FinishCloseMenu();
}

void UMenuWidget::ClearChildScreens()
{
    if (IsValid(MenuCodexWidget))
    {
        MenuCodexWidget->OnCloseRequested.RemoveDynamic(
            this,
            &UMenuWidget::HandleChildCloseRequested
        );

        MenuCodexWidget->RemoveFromParent();
        MenuCodexWidget = nullptr;
    }

    if (IsValid(MenuStatWidget))
    {
        MenuStatWidget->OnCloseRequested.RemoveDynamic(
            this,
            &UMenuWidget::HandleChildCloseRequested
        );

        MenuStatWidget->RemoveFromParent();
        MenuStatWidget = nullptr;
    }

    bChildScreenOpen = false;
}

void UMenuWidget::HandleSaveClicked()
{
    if (bClosing ||
        bCloseCompleted ||
        bChildScreenOpen ||
        bLoadRequested)
    {
        return;
    }

    UA7GameInstance* GameInstance =
        Cast<UA7GameInstance>(GetGameInstance());

    if (!IsValid(GameInstance))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Save Failed: GameInstance Missing")
        );

        return;
    }

    const bool bSaveSuccess =
        GameInstance->SaveGameData();

    if (!bSaveSuccess)
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Save Failed")
        );

        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Save Completed")
    );

    // 저장에 성공하면 메뉴를 닫고 플레이로 돌아간다.
    FinishCloseMenu();
}

void UMenuWidget::HandleLoadClicked()
{
    if (bClosing ||
        bCloseCompleted ||
        bChildScreenOpen ||
        bLoadRequested)
    {
        return;
    }

    UA7GameInstance* GameInstance =
        Cast<UA7GameInstance>(GetGameInstance());

    if (!IsValid(GameInstance))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Load Failed: GameInstance Missing")
        );

        return;
    }

    if (!GameInstance->DoesSaveExist())
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] Load Failed: No Save Data")
        );

        return;
    }

    bLoadRequested = true;

    // 저장된 맵을 다시 열고 플레이어 상태 복원을 요청한다.
    const bool bLoadSuccess =
        GameInstance->ContinueSavedGame();

    if (!bLoadSuccess)
    {
        bLoadRequested = false;

        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Load Request Failed")
        );

        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Load Requested")
    );

    // 맵 이동 전에 메뉴를 제거하고
    // 일시정지와 UI 입력 모드를 해제한다.
    FinishCloseMenu();
}