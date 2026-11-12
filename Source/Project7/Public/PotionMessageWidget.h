#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PotionMessageWidget.generated.h"

// 실제 헤더는 cpp에서 포함하고 클래스 이름만 알린다.
class UImage;
class UTextBlock;
class UWidgetAnimation;

// 메시지 퇴장 연출이 모두 끝났을 때 외부에 알린다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPotionMessageClosed);

// 포션 획득 메시지의 표시와 애니메이션 순서를 관리한다.
// 실제 포션 획득 처리와 게임 일시정지는 외부에서 담당한다.
UCLASS()
class PROJECT7_API UPotionMessageWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 두 퇴장 애니메이션이 모두 끝났을 때 전달한다.
    UPROPERTY(BlueprintAssignable, Category = "HUD|PotionMessage")
    FPotionMessageClosed OnMessageClosed;

    // 증가 전후 최대 횟수를 표시하고 등장 연출을 시작한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|PotionMessage")
    void ShowMessage(int32 PreviousCapacity, int32 NewCapacity);

    // 입력 대기 상태일 때 메시지 닫기를 요청한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|PotionMessage")
    void RequestClose();

protected:
    // 애니메이션 완료 이벤트와 키보드 포커스 사용을 설정한다.
    virtual void NativeOnInitialized() override;

    // 포커스를 받은 상태에서 키보드 입력을 처리한다.
    virtual FReply NativeOnKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    // 위젯 영역 안의 마우스 클릭을 처리한다.
    virtual FReply NativeOnMouseButtonDown(
        const FGeometry& InGeometry,
        const FPointerEvent& InMouseEvent
    ) override;

    // 물약 획득 전의 최대 사용 횟수.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TXT_PotionMaxBefore;

    // 물약 획득 후의 최대 사용 횟수.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TXT_PotionMaxAfter;

    // 입력 대기 상태를 안내하는 Dot 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Message_Dot;

    // 물약 메시지 등장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_PotionOP;

    // 메시지 등장 후 재생할 Dot 등장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_DotOP;

    // 입력을 기다리는 동안 반복할 Dot 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_DotID;

    // 닫기 요청 후 재생할 메시지 퇴장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_PotionED;

    // 메시지 퇴장과 동시에 재생할 Dot 퇴장 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_DotED;

    // 메시지 등장 완료 후 Dot 등장 연출을 시작한다.
    UFUNCTION()
    void HandlePotionIntroFinished();

    // Dot 등장 완료 후 반복 연출과 닫기 입력을 허용한다.
    UFUNCTION()
    void HandleDotIntroFinished();

    // 메시지 퇴장 연출의 완료 여부를 기록한다.
    UFUNCTION()
    void HandlePotionOutroFinished();

    // Dot 퇴장 연출의 완료 여부를 기록한다.
    UFUNCTION()
    void HandleDotOutroFinished();

    // 두 퇴장 연출이 모두 끝나면 메시지를 숨기고 외부에 알린다.
    void TryFinishClosing();

    // 메시지가 표시 중인지 기록한다.
    bool bMessageActive = false;

    // 등장 연출이 끝난 뒤에만 닫기 입력을 허용한다.
    bool bCanClose = false;

    // 퇴장 연출의 중복 실행을 막는다.
    bool bClosing = false;

    // 메시지 퇴장 연출의 완료 여부.
    bool bPotionOutroFinished = false;

    // Dot 퇴장 연출의 완료 여부.
    bool bDotOutroFinished = false;
};