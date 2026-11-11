#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PotionSlotWidget.generated.h"


class UImage;
class UTexture2D;
class UWidgetAnimation;

// 포션 한 칸의 이미지와 사용 애니메이션을 관리한다.
// 실제 회복과 사용 횟수 차감은 외부 시스템이 담당한다.
UCLASS()
class PROJECT7_API UPotionSlotWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 획득 여부와 사용 가능 여부에 따라 포션 칸을 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void SetSlotState(bool bUnlocked, bool bAvailable);

    // 실제 포션 사용 성공 시 사용 애니메이션을 재생한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void PlayUseFeedback();

protected:
    // 사용 애니메이션의 완료 이벤트를 연결한다.
    virtual void NativeOnInitialized() override;

    // 사용 가능 또는 소진 상태를 표시할 포션 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Potion;

    // 포션 사용 시 재생할 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_PotionUse;

    // 사용 가능한 상태의 포션 텍스처.
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Potion")
    TObjectPtr<UTexture2D> AvailableTexture;

    // 소진된 상태의 포션 텍스처.
    UPROPERTY(EditDefaultsOnly, Category = "HUD|Potion")
    TObjectPtr<UTexture2D> EmptyTexture;

    // 사용 애니메이션 완료 후 소진 이미지로 변경한다.
    UFUNCTION()
    void HandleUseFinished();

    // 사용 가능 여부에 맞는 텍스처를 적용한다.
    void ApplyTexture(bool bAvailable);

    // 상태 초기화 후 이전 사용 연출의 완료 처리를 막는다.
    bool bUsing = false;
};