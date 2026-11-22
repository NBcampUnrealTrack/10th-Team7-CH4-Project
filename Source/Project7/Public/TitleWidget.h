#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleWidget.generated.h"

class UButton;
class UImage;
class UWidgetAnimation;

// 타이틀 버튼의 요청을 컨트롤러에 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTitleStartRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTitleContinueRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTitleQuitRequested);

UCLASS()
class PROJECT7_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Title|Events")
    FTitleStartRequested OnStartRequested;

    UPROPERTY(BlueprintAssignable, Category = "Title|Events")
    FTitleContinueRequested OnContinueRequested;

    UPROPERTY(BlueprintAssignable, Category = "Title|Events")
    FTitleQuitRequested OnQuitRequested;

    // 로딩 요청이 실패했을 때 버튼 입력을 복구한다.
    void RestoreAfterTransitionFailure();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;

    // WBP_Title의 버튼 이름과 일치해야 한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> StartButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> ContinueButton;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> QuitButton;

    // 타이틀 등장 연출용 검은 배경.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_BlackBackGround;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> FadeOut_BlackBackground;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Click_StartButton;

    // 사진에서 만든 Continue 클릭 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Click_ContinueButton;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Click_QuitButton;

private:
    // 저장 파일 유무까지 반영하여 버튼을 활성화한다.
    void SetButtonsEnabled(bool bEnabled);

    UFUNCTION()
    void HandleIntroFinished();

    UFUNCTION()
    void OnStartClicked();

    UFUNCTION()
    void OnContinueClicked();

    UFUNCTION()
    void OnQuitClicked();

    UFUNCTION()
    void OnStartAnimationFinished();

    UFUNCTION()
    void OnContinueAnimationFinished();

    UFUNCTION()
    void OnQuitAnimationFinished();

    bool bIntroFinished = false;

    // 버튼 연타와 서로 다른 작업의 중복 실행을 막는다.
    bool bIsTransitioning = false;
};