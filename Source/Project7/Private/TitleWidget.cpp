#include "TitleWidget.h"
#include "Components/Button.h"
#include "Animation/WidgetAnimation.h"
#include "Kismet/KismetSystemLibrary.h"

// 버튼 클릭과 애니메이션 완료 이벤트를 연결한다.
void UTitleWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (StartButton)
    {
        StartButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnStartClicked);
    }

    if (QuitButton)
    {
        QuitButton->OnClicked.AddDynamic(
            this, &UTitleWidget::OnQuitClicked);
    }

    if (Click_QuitButton)
    {
        // 종료 애니메이션이 끝나면 실행할 함수를 등록한다.
        FWidgetAnimationDynamicEvent FinishedEvent;
        FinishedEvent.BindDynamic(
            this, &UTitleWidget::OnQuitAnimationFinished);

        BindToAnimationFinished(Click_QuitButton, FinishedEvent);
    }
}

// 시작 버튼 클릭 시 애니메이션을 재생한다.
void UTitleWidget::OnStartClicked()
{
    // 종료 처리가 시작됐으면 다른 클릭을 받지 않는다.
    if (bIsTransitioning)
    {
        return;
    }

    if (Click_StartButton)
    {
        // 시작 버튼 애니메이션 재생 중에는 중복 클릭을 무시한다.
        if (IsAnimationPlaying(Click_StartButton))
        {
            return;
        }

        // 처음부터 한 번 재생한다.
        PlayAnimation(Click_StartButton, 0.0f, 1);
    }

    // 현재는 연결 확인용. 레벨 이동은 다음에 추가한다.
    UE_LOG(LogTemp, Log, TEXT("Title: Start button clicked."));
}

// 종료 버튼 클릭 시 종료 애니메이션을 재생한다.
void UTitleWidget::OnQuitClicked()
{
    if (bIsTransitioning)
    {
        return;
    }

    // 종료가 끝날 때까지 추가 클릭을 막는다.
    bIsTransitioning = true;

    if (Click_QuitButton)
    {
        PlayAnimation(Click_QuitButton, 0.0f, 1);
    }
    else
    {
        // 애니메이션이 없으면 바로 종료 처리한다.
        OnQuitAnimationFinished();
    }
}

// 종료 애니메이션 재생이 끝난 뒤 게임을 종료한다.
void UTitleWidget::OnQuitAnimationFinished()
{
    UKismetSystemLibrary::QuitGame(
        this,
        GetOwningPlayer(),
        EQuitPreference::Quit,
        false
    );
}