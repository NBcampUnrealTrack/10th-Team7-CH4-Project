#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ConfirmPopupWidget.h"
#include "StageSelectWidget.generated.h"

class UButton;
class UImage;
class UTexture2D;
class UWidgetAnimation;

// 이동이 확인되면 선택한 맵 이름을 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FStageTravelRequested,
    FName,
    LevelName
);

UCLASS()
class PROJECT7_API UStageSelectWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 화면의 닫기 버튼과 키보드 ESC가 함께 사용한다.
    UFUNCTION(BlueprintCallable, Category = "Stage Select")
    void RequestClose();

    // 실제 로딩 및 맵 이동 처리는 외부에서 연결한다.
    UPROPERTY(BlueprintAssignable, Category = "Stage Select|Events")
    FStageTravelRequested OnStageTravelRequested;

    // 이동을 시작하지 못하면 버튼과 키보드 입력을 복원한다.
    void RestoreAfterTravelFailure();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ButtonA;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ButtonB;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ButtonBoss;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ESC;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Message_Denied;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_Denied;

    // 기존 WBP_ConfirmPopup을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Popup")
    TSubclassOf<UConfirmPopupWidget> ConfirmPopupClass;

    // 보스 버튼 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Boss Images")
    TObjectPtr<UTexture2D> BossNormalImage;

    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Boss Images")
    TObjectPtr<UTexture2D> BossHoveredImage;

    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Boss Images")
    TObjectPtr<UTexture2D> BossLockedImage;

    // 이동 목적지.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Levels")
    FName StageALevelName = TEXT("MainLevel");

    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Levels")
    FName StageBLevelName = TEXT("DesertLevel");

    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Levels")
    FName BossLevelName = TEXT("boss");

private:
    UFUNCTION()
    void HandleStageAClicked();

    UFUNCTION()
    void HandleStageBClicked();

    UFUNCTION()
    void HandleBossClicked();

    UFUNCTION()
    void HandleConfirmed(EMenuConfirmAction Action);

    UFUNCTION()
    void HandleCancelled();

    bool IsBossUnlocked() const;

    void RefreshBossButton();
    void ShowDeniedMessage();
    void OpenTravelConfirmation(FName LevelName);
    void ClearConfirmPopup();
    void FocusScreen(UUserWidget* Screen);

    UPROPERTY(Transient)
    TObjectPtr<UConfirmPopupWidget> ConfirmPopup;

    FName PendingLevelName = NAME_None;

    bool bClosing = false;
    bool bTravelRequested = false;
};