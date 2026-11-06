#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TitleWidget.generated.h"

// 버튼 클래스는 실제 사용에 필요한 헤더를 cpp에서 포함.
class UButton;
class UWidgetAnimation;
class UImage;


// 시작 애니메이션 완료 후 게임 시작을 요청하는 이벤트.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTitleStartRequested);

// 종료 애니메이션 완료 후 게임 종료를 요청하는 이벤트.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTitleQuitRequested);


// 타이틀 화면의 시작·종료 버튼 동작을 관리.
UCLASS()
class PROJECT7_API UTitleWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 컨트롤러가 이 이벤트에 연결해 실제 시작 처리를 담당한다.
    UPROPERTY(BlueprintAssignable, Category = "Title|Events")
    FTitleStartRequested OnStartRequested;

    // 컨트롤러가 이 이벤트에 연결해 실제 종료 처리를 담당한다.
    UPROPERTY(BlueprintAssignable, Category = "Title|Events")
    FTitleQuitRequested OnQuitRequested;

protected:

    // 타이틀 진입 시 화면을 덮는 검은 배경.
    // WBP_Title의 위젯 이름과 정확히 일치해야 한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_BlackBackGround;

    // 검은 배경을 서서히 투명하게 만드는 등장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> FadeOut_BlackBackground;

    // 화면에 위젯이 구성될 때 등장 애니메이션을 시작한다.
    virtual void NativeConstruct() override;

    // 등장 애니메이션 완료 후 시작·종료 버튼을 활성화한다.
    UFUNCTION()
    void HandleIntroFinished();

    // 등장 연출이 끝나기 전에는 버튼 동작을 허용하지 않는다.
    bool bIntroFinished = false;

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

    // 시작 애니메이션이 끝나면 시작 요청을 전달한다.
    UFUNCTION()
    void OnStartAnimationFinished();
};