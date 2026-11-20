#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuWidget.generated.h"

class UButton;
class UWidgetAnimation;

UCLASS()
class PROJECT7_API UMenuWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // ESC와 닫기 버튼이 공통으로 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Menu")
    void RequestCloseMenu();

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

private:
    UFUNCTION()
    void HandleCloseAnimationFinished();

    void FinishCloseMenu();

    bool bClosing = false;
    bool bCloseCompleted = false;
};