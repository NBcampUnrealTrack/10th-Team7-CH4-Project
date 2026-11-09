#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EndingWidget.generated.h"

// 실제 헤더는 cpp에서 포함하고 클래스 이름만 알린다.
class UButton;
class UImage;
class UTextBlock;
class UWidgetAnimation;

// 모든 마무리 연출이 끝났을 때 컨트롤러에 알린다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEndingCreditsFinished);

// 스킵 클릭 시 컨트롤러에 타이틀 복귀를 요청한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEndingSkipRequested);

// 엔딩 화면 표현과 애니메이션 순서를 관리한다.
// 실제 레벨 이동은 컨트롤러가 담당한다.
UCLASS()
class PROJECT7_API UEndingWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 크레딧과 마무리 연출이 모두 끝났을 때 전달한다.
    UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
    FEndingCreditsFinished OnCreditsFinished;

    // 크레딧 진행 중 스킵 버튼을 누르면 전달한다.
    UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
    FEndingSkipRequested OnSkipRequested;

    // 컨트롤러가 호출하여 엔딩 UI 연출을 시작한다.
    void StartCredits();

protected:
    // 버튼과 애니메이션 완료 이벤트를 연결한다.
    virtual void NativeOnInitialized() override;

    // 등장 애니메이션 완료 후 사용할 스킵 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> SkipButton;

    // 크레딧 완료 후 화면을 덮을 검은 배경.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_BlackBackground;

    // 검은 배경 위에 표시할 감사 문구.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_ThankYou;

    // 위에서 아래로 내려가는 크레딧 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> CreditsScroll;

    // 엔딩 시작과 동시에 재생할 스킵 버튼 등장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> FadeIn_SkipButton;

    // 크레딧 완료 후 검은 배경을 표시하는 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> FadeIn_Background;

    // 크레딧 완료 후 감사 문구를 표시하고 숨기는 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> FadeInOut_ThankYou;

    // 스킵 버튼 등장 완료 후 클릭을 허용한다.
    UFUNCTION()
    void HandleSkipFadeInFinished();

    // 스킵 요청을 전달한다.
    UFUNCTION()
    void HandleSkipClicked();

    // 크레딧 완료 시 스킵을 막고 마무리 연출을 시작한다.
    UFUNCTION()
    void HandleCreditsFinished();

    // 검은 배경 애니메이션 완료를 기록한다.
    UFUNCTION()
    void HandleBackgroundFinished();

    // 감사 문구 애니메이션 완료를 기록한다.
    UFUNCTION()
    void HandleThankYouFinished();

    // 두 마무리 애니메이션이 모두 끝났는지 확인한다.
    void TryFinishEnding();

    // 엔딩 시작의 중복 실행을 막는다.
    bool bCreditsStarted = false;

    // 마무리 연출 중에는 스킵 버튼을 활성화하지 않는다.
    bool bOutroStarted = false;

    // 검은 배경 연출의 완료 여부.
    bool bBackgroundFinished = false;

    // 감사 문구 연출의 완료 여부.
    bool bThankYouFinished = false;

    // 스킵과 정상 완료 요청이 중복 전달되는 것을 막는다.
    bool bCompletionRequested = false;
};