#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuWidget.generated.h"


class UButton;
class UWidgetAnimation;
class UCodexWidget;
class UStatWidget;
class ULoadingFadeWidget;

UCLASS()
class PROJECT7_API UMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ESC와 닫기 버튼이 공통으로 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu")
    void RequestCloseMenu();

    // 확인 팝업에서 Yes를 선택하면 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu|Save")
    void HandleSaveClicked();

    UFUNCTION(BlueprintCallable, Category = "Menu|Save")
    void HandleLoadClicked();

    // 확인 팝업에서 성소 복귀를 승인했을 때 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu|Travel")
    void HandleSanctuaryConfirmed();

    // 확인 팝업에서 타이틀 이동을 승인했을 때 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu|Travel")
    void HandleTitleConfirmed();

    // 확인 팝업에서 게임 종료를 승인했을 때 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu|Quit")
    void HandleQuitConfirmed();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    // 메뉴의 X 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ESC;

    // 메뉴 등장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Menu_Bot_OP;

    // 메뉴 퇴장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Menu_Bot_ED;

    // 메뉴의 도감 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Icon_Codex;

    // 메뉴의 능력치 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Icon_Stat;

    // 현재 게임 상태를 저장하는 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Icon_Save;

    // 저장한 게임을 불러오는 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Icon_Load;

    // Class Defaults에서 사용할 위젯 BP를 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Screens")
    TSubclassOf<UCodexWidget> CodexWidgetClass;

    UPROPERTY(EditDefaultsOnly, Category = "Menu|Screens")
    TSubclassOf<UStatWidget> StatWidgetClass;

    // 메뉴의 복귀·불러오기에 사용할 WBP_LoadingFade.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Loading")
    TSubclassOf<ULoadingFadeWidget> LoadingFadeWidgetClass;

private:
    UFUNCTION()
    void HandleCloseAnimationFinished();

    void FinishCloseMenu();

    bool bClosing = false;
    bool bCloseCompleted = false;

    UFUNCTION()
    void HandleCodexClicked();

    UFUNCTION()
    void HandleStatClicked();

    UFUNCTION()
    void HandleChildCloseRequested();

    // 메뉴에서 연 화면만 관리한다.
    UPROPERTY(Transient)
    TObjectPtr<UCodexWidget> MenuCodexWidget;

    UPROPERTY(Transient)
    TObjectPtr<UStatWidget> MenuStatWidget;

    // 입력 포커스를 지정한 화면으로 전달한다.
    void FocusScreen(UUserWidget* Screen);

    // 메뉴가 제거될 때 함께 열린 화면도 정리한다.
    void ClearChildScreens();

    bool bChildScreenOpen = false;

    

    // 불러오기 요청이 중복 실행되는 것을 방지한다.
    bool bLoadRequested = false;
};