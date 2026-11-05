#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleWidget.generated.h"

// 버튼 클래스는 실제 사용에 필요한 헤더를 cpp에서 포함.
class UButton;
class UWidgetAnimation;

// 타이틀 화면의 시작·종료 버튼 동작을 관리.
UCLASS()
class PROJECT7_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    // 위젯 인스턴스 초기화 시 버튼과 클릭 함수를 연결.
    virtual void NativeOnInitialized() override;

    // Widget Blueprint의 같은 이름을 가진 버튼과 연결.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> StartButton;

    // Widget Blueprint의 종료 버튼과 연결.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> QuitButton;

    // 시작 버튼을 클릭했을 때 실행할 함수.
    UFUNCTION()
    void OnStartClicked();

    // 종료 버튼을 클릭했을 때 실행할 함수.
    UFUNCTION()
    void OnQuitClicked();

    // WBP_Title의 같은 이름을 가진 애니메이션과 연결한다.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Click_StartButton;

    // 종료 버튼 애니메이션. 재생 완료 후 게임을 종료할 예정이다.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> Click_QuitButton;

    // 종료 애니메이션이 끝났을 때 실행할 함수.
    UFUNCTION()
    void OnQuitAnimationFinished();

    // 연속 클릭으로 애니메이션과 동작이 중복 실행되는 것을 막는다.
    bool bIsTransitioning = false;
};