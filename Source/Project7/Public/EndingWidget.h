#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EndingWidget.generated.h"

// 버튼과 애니메이션 클래스의 전방 선언.
// 실제 헤더는 cpp에서 포함한다.
class UButton;
class UWidgetAnimation;

// 스태프 롤이 끝났을 때 컨트롤러에 알리는 이벤트.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEndingCreditsFinished);

// 스킵 버튼 클릭 시 컨트롤러에 요청을 전달하는 이벤트.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEndingSkipRequested);

// 엔딩 화면의 표현과 사용자 입력 전달을 담당한다.
UCLASS()
class PROJECT7_API UEndingWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 컨트롤러가 연결할 스태프 롤 완료 이벤트.
    UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
    FEndingCreditsFinished OnCreditsFinished;

    // 컨트롤러가 연결할 스킵 요청 이벤트.
    UPROPERTY(BlueprintAssignable, Category = "Ending|Events")
    FEndingSkipRequested OnSkipRequested;

    // 컨트롤러의 지시에 따라 스태프 롤을 시작한다.
    void StartCredits();

    // 컨트롤러가 3초 뒤 호출하여 스킵 버튼을 표시한다.
    void ShowSkipButton();

protected:
    // 버튼과 애니메이션 이벤트를 연결하고 초기 상태를 설정한다.
    virtual void NativeOnInitialized() override;

    // WBP_Ending의 같은 이름을 가진 버튼과 연결한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> SkipButton;

    // 위에서 아래로 내려가는 스태프 롤 애니메이션과 연결한다.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> CreditsScroll;

    // 스킵 버튼을 클릭했을 때 요청을 전달한다.
    UFUNCTION()
    void HandleSkipClicked();

    // 스태프 롤 애니메이션 완료 시 이벤트를 전달한다.
    UFUNCTION()
    void HandleCreditsFinished();

    // 스킵과 정상 완료가 중복 처리되는 것을 막는다.
    bool bCompletionRequested = false;
};