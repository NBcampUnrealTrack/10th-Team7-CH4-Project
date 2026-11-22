#include "TitleWidget.h"

#include "A7GameInstance.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/Image.h"

void UTitleWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    // 버튼 클릭을 각각의 처리 함수에 연결한다.
    if (StartButton)
    {
        StartButton->OnClicked.AddUniqueDynamic(
            this,
            &UTitleWidget::OnStartClicked
        );
    }

    if (ContinueButton)
    {
        ContinueButton->OnClicked.AddUniqueDynamic(
            this,
            &UTitleWidget::OnContinueClicked
        );
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.AddUniqueDynamic(
            this,
            &UTitleWidget::OnQuitClicked
        );
    }

    // 등장 애니메이션이 끝나면 버튼 입력을 허용한다.
    if (FadeOut_BlackBackground)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;

        FinishedEvent.BindDynamic(
            this,
            &UTitleWidget::HandleIntroFinished
        );

        BindToAnimationFinished(
            FadeOut_BlackBackground.Get(),
            FinishedEvent
        );
    }

    // 새 게임 클릭 연출 완료 후 새 게임을 요청한다.
    if (Click_StartButton)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;

        FinishedEvent.BindDynamic(
            this,
            &UTitleWidget::OnStartAnimationFinished
        );

        BindToAnimationFinished(
            Click_StartButton.Get(),
            FinishedEvent
        );
    }

    // Continue 클릭 연출 완료 후 불러오기를 요청한다.
    if (Click_ContinueButton)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;

        FinishedEvent.BindDynamic(
            this,
            &UTitleWidget::OnContinueAnimationFinished
        );

        BindToAnimationFinished(
            Click_ContinueButton.Get(),
            FinishedEvent
        );
    }

    // 종료 클릭 연출 완료 후 게임 종료를 요청한다.
    if (Click_QuitButton)
    {
        FWidgetAnimationDynamicEvent FinishedEvent;

        FinishedEvent.BindDynamic(
            this,
            &UTitleWidget::OnQuitAnimationFinished
        );

        BindToAnimationFinished(
            Click_QuitButton.Get(),
            FinishedEvent
        );
    }
}

void UTitleWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bIntroFinished = false;
    bIsTransitioning = false;

    // 등장 연출 중에는 모든 버튼 입력을 막는다.
    SetButtonsEnabled(false);

    if (IM_BlackBackGround)
    {
        IM_BlackBackGround->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );

        IM_BlackBackGround->SetRenderOpacity(1.0f);
    }

    if (FadeOut_BlackBackground)
    {
        PlayAnimation(
            FadeOut_BlackBackground.Get(),
            0.0f,
            1
        );
    }
    else
    {
        // 애니메이션이 없어도 버튼이 계속 잠기지 않게 한다.
        HandleIntroFinished();
    }
}

void UTitleWidget::SetButtonsEnabled(bool bEnabled)
{
    if (StartButton)
    {
        StartButton->SetIsEnabled(bEnabled);
    }

    if (QuitButton)
    {
        QuitButton->SetIsEnabled(bEnabled);
    }

    if (ContinueButton)
    {
        UA7GameInstance* Instance =
            Cast<UA7GameInstance>(GetGameInstance());

        const bool bHasSave =
            IsValid(Instance) && Instance->DoesSaveExist();

        // 저장 파일이 없으면 Continue는 비활성화한다.
        ContinueButton->SetIsEnabled(
            bEnabled && bHasSave
        );
    }
}

void UTitleWidget::HandleIntroFinished()
{
    bIntroFinished = true;

    if (IM_BlackBackGround)
    {
        IM_BlackBackGround->SetVisibility(
            ESlateVisibility::Collapsed
        );
    }

    if (!bIsTransitioning)
    {
        SetButtonsEnabled(true);
    }
}

void UTitleWidget::OnStartClicked()
{
    if (!bIntroFinished || bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    SetButtonsEnabled(false);

    if (Click_StartButton)
    {
        PlayAnimation(
            Click_StartButton.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
    else
    {
        OnStartAnimationFinished();
    }
}

void UTitleWidget::OnContinueClicked()
{
    if (!bIntroFinished || bIsTransitioning)
    {
        return;
    }

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    // 클릭 시점에도 저장 파일이 있는지 다시 확인한다.
    if (!IsValid(Instance) || !Instance->DoesSaveExist())
    {
        SetButtonsEnabled(true);

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Title] Continue Failed: No Save Data")
        );

        return;
    }

    if (!OnContinueRequested.IsBound())
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[Title] Continue Handler Not Connected")
        );

        return;
    }

    bIsTransitioning = true;

    // 클릭 애니메이션 중에 다른 버튼을 누르지 못하게 한다.
    SetButtonsEnabled(false);

    if (Click_ContinueButton)
    {
        // 실제 불러오기는 여기서 실행하지 않는다.
        // 애니메이션 종료 콜백에서 컨트롤러에 요청한다.
        PlayAnimation(
            Click_ContinueButton.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
    else
    {
        OnContinueAnimationFinished();
    }
}

void UTitleWidget::OnQuitClicked()
{
    if (!bIntroFinished || bIsTransitioning)
    {
        return;
    }

    bIsTransitioning = true;

    SetButtonsEnabled(false);

    if (Click_QuitButton)
    {
        PlayAnimation(
            Click_QuitButton.Get(),
            0.0f,
            1,
            EUMGSequencePlayMode::Forward,
            1.0f,
            false
        );
    }
    else
    {
        OnQuitAnimationFinished();
    }
}

void UTitleWidget::OnStartAnimationFinished()
{
    if (!bIsTransitioning)
    {
        return;
    }

    OnStartRequested.Broadcast();
}

void UTitleWidget::OnContinueAnimationFinished()
{
    if (!bIsTransitioning)
    {
        return;
    }

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[Title] Continue Click Animation Finished")
    );

    OnContinueRequested.Broadcast();
}

void UTitleWidget::OnQuitAnimationFinished()
{
    if (!bIsTransitioning)
    {
        return;
    }

    OnQuitRequested.Broadcast();
}

void UTitleWidget::RestoreAfterTransitionFailure()
{
    bIsTransitioning = false;

    // 실패 시 클릭 애니메이션의 변형도 시작 상태로 되돌린다.
    if (Click_StartButton)
    {
        SetAnimationCurrentTime(
            Click_StartButton.Get(),
            0.0f
        );
    }

    if (Click_ContinueButton)
    {
        SetAnimationCurrentTime(
            Click_ContinueButton.Get(),
            0.0f
        );
    }

    SetButtonsEnabled(bIntroFinished);
}