#include "MenuWidget.h"

#include "A7FieldGuideComponent.h"
#include "A7GameInstance.h"
#include "CodexWidget.h"
#include "LoadingFadeWidget.h"
#include "LoadingTransitionSubsystem.h"
#include "StatWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include "Input/Reply.h"
#include "InputCoreTypes.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"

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

    // 저장·불러오기·복귀·타이틀·종료는
    // Blueprint 확인 팝업의 Yes에서 호출한다.
    // 여기서 버튼 클릭에 직접 연결하지 않는다.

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

    // 메뉴를 다시 열 때 닫기·불러오기 상태를 초기화한다.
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

    // 메뉴가 제거될 때 메뉴에서 연 화면도 정리한다.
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

    // 등장 중에 닫기를 눌렀다면 등장 애니메이션을 중단한다.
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
            TEXT("[Menu] CodexWidgetClass Or PlayerController Missing")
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
            TEXT("[Menu] FieldGuideComponent Missing")
        );

        return;
    }

    MenuCodexWidget = CreateWidget<UCodexWidget>(
        PlayerController,
        CodexWidgetClass
    );

    if (!IsValid(MenuCodexWidget.Get()))
    {
        return;
    }

    // 현재 플레이어가 보유한 도감 정보를 전달한다.
    MenuCodexWidget->SetFieldGuideComponent(FieldGuide);
    MenuCodexWidget->SelectEntryForOpen(NAME_None);

    MenuCodexWidget->OnCloseRequested.AddUniqueDynamic(
        this,
        &UMenuWidget::HandleChildCloseRequested
    );

    bChildScreenOpen = true;

    // 도감 뒤에 메뉴가 보이지 않도록 숨긴다.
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
            TEXT("[Menu] StatWidgetClass Or PlayerController Missing")
        );

        return;
    }

    MenuStatWidget = CreateWidget<UStatWidget>(
        PlayerController,
        StatWidgetClass
    );

    if (!IsValid(MenuStatWidget.Get()))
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

    ClearChildScreens();

    // 도감·스탯을 닫으면 메뉴를 다시 표시하지 않고 플레이로 복귀한다.
    FinishCloseMenu();
}

void UMenuWidget::ClearChildScreens()
{
    if (IsValid(MenuCodexWidget.Get()))
    {
        MenuCodexWidget->OnCloseRequested.RemoveDynamic(
            this,
            &UMenuWidget::HandleChildCloseRequested
        );

        MenuCodexWidget->RemoveFromParent();
        MenuCodexWidget = nullptr;
    }

    if (IsValid(MenuStatWidget.Get()))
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

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    if (!IsValid(Instance))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Save Failed: GameInstance Missing")
        );

        return;
    }

    // 실제 저장은 기존 시스템이 담당한다.
    if (!Instance->SaveGameData())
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

    // 저장이 성공하면 메뉴를 닫고 플레이 화면으로 돌아간다.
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

    UGameInstance* GI = GetGameInstance();

    ULoadingTransitionSubsystem* Loading = GI
        ? GI->GetSubsystem<ULoadingTransitionSubsystem>()
        : nullptr;

    if (!IsValid(Loading))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Loading Subsystem Missing")
        );

        return;
    }

    // 직접 불러오지 않고 먼저 로딩 OP를 실행한다.
    // OP 완료 후 서브시스템이 ContinueSavedGame을 호출한다.
    if (!Loading->BeginSavedGameLoad(LoadingFadeWidgetClass))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] Could Not Start Load Transition")
        );

        return;
    }

    bLoadRequested = true;

    // 제거되기 전에 Controller를 보관한다.
    APlayerController* PC = GetOwningPlayer();

    FinishCloseMenu();

    // 메뉴 닫기가 GameOnly로 변경하므로 로딩용 입력 모드로 되돌린다.
    // 이동·시점 잠금은 로딩 서브시스템이 유지한다.
    if (IsValid(PC))
    {
        FInputModeUIOnly InputMode;

        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Load Transition Requested")
    );
}

void UMenuWidget::HandleSanctuaryConfirmed()
{
    if (bClosing ||
        bCloseCompleted ||
        bChildScreenOpen ||
        bLoadRequested)
    {
        return;
    }

    // 이미 성소라면 다시 로딩하지 않고 메뉴만 닫는다.
    if (UGameplayStatics::GetCurrentLevelName(this, true)
        == TEXT("holyplace"))
    {
        FinishCloseMenu();
        return;
    }

    UGameInstance* GI = GetGameInstance();

    ULoadingTransitionSubsystem* Loading = GI
        ? GI->GetSubsystem<ULoadingTransitionSubsystem>()
        : nullptr;

    if (!IsValid(Loading))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Loading Subsystem Missing")
        );

        return;
    }

    // 포션·도감 전달과 실제 성소 이동은 서브시스템에 맡긴다.
    if (!Loading->BeginSanctuaryReturn(LoadingFadeWidgetClass))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Menu] Could Not Start Sanctuary Transition")
        );

        return;
    }

    bLoadRequested = true;

    APlayerController* PC = GetOwningPlayer();

    FinishCloseMenu();

    if (IsValid(PC))
    {
        FInputModeUIOnly InputMode;

        PC->SetInputMode(InputMode);
        PC->bShowMouseCursor = false;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Sanctuary Transition Requested")
    );
}

void UMenuWidget::HandleTitleConfirmed()
{
    if (bClosing ||
        bCloseCompleted ||
        bChildScreenOpen ||
        bLoadRequested)
    {
        return;
    }

    UWorld* World = GetWorld();

    if (!IsValid(World))
    {
        return;
    }

    if (!FPackageName::DoesPackageExist(
        TEXT("/Game/UI/Level/L_Title_Background")))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Menu] Title Map Missing")
        );

        return;
    }

    // 타이틀 이동은 로딩 없이 기존 방식으로 처리한다.
    FinishCloseMenu();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Returning To Title")
    );

    UGameplayStatics::OpenLevel(
        World,
        FName(TEXT("/Game/UI/Level/L_Title_Background"))
    );
}

void UMenuWidget::HandleQuitConfirmed()
{
    if (bClosing ||
        bCloseCompleted ||
        bChildScreenOpen ||
        bLoadRequested)
    {
        return;
    }

    APlayerController* PC = GetOwningPlayer();

    if (!IsValid(PC))
    {
        return;
    }

    FinishCloseMenu();

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Menu] Quit Requested")
    );

    // 패키지에서는 게임 종료, PIE에서는 플레이 종료로 처리된다.
    UKismetSystemLibrary::QuitGame(
        this,
        PC,
        EQuitPreference::Quit,
        false
    );
}