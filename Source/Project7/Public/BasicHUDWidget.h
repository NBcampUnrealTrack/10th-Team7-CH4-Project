#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BasicHUDWidget.generated.h"

// 실제 헤더는 cpp에서 포함하고 클래스 이름만 알린다.
class UPotionSlotWidget;

// HUD에 전달된 데이터를 각 위젯에 표시한다.
// 실제 포션 횟수 계산과 회복은 외부 시스템이 담당한다.
UCLASS()
class PROJECT7_API UBasicHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 게임 시작, 충전, 최대 횟수 변경 시 포션 상태를 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void SetPotionState(int32 Remaining, int32 Capacity);

    // 사용 성공 후 남은 횟수를 받아 해당 칸의 사용 연출을 재생한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void NotifyPotionUsed(int32 RemainingAfterUse);

protected:
    // 포션 칸을 왼쪽부터 순서대로 배열에 등록한다.
    virtual void NativeOnInitialized() override;

    // 왼쪽 첫 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_01;

    // 왼쪽 두 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_02;

    // 왼쪽 세 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_03;

    // 왼쪽 네 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_04;

    // 왼쪽 다섯 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_05;

    // 왼쪽 여섯 번째 포션 칸.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UPotionSlotWidget> PotionSlot_06;

    // 포션 칸을 순서대로 접근하기 위한 배열.
    UPROPERTY(Transient)
    TArray<TObjectPtr<UPotionSlotWidget>> PotionSlots;

    // 마지막으로 전달받은 남은 횟수.
    int32 LastRemaining = 0;

    // 마지막으로 전달받은 최대 횟수.
    int32 LastCapacity = 0;

    // 최초 상태를 전달받았는지 확인한다.
    bool bPotionStateInitialized = false;
};