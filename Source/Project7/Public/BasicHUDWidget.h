#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"

// generated.h는 반드시 마지막 include여야 한다.
#include "BasicHUDWidget.generated.h"

// 실제 헤더는 cpp에서 포함하고 클래스 이름만 알린다.
class UPotionSlotWidget;

class UImage;
class UGuideInteractionComponent;
class AA7GuideInteractable;
class UProgressBar;
class UHealthComponent;
class UPotionComponent;
class UInteractionComponent;
class UCanvasPanel;

// HUD에 전달된 데이터를 각 위젯에 표시한다.
// 실제 포션 횟수 계산과 회복은 외부 시스템이 담당한다.
UCLASS()
class PROJECT7_API UBasicHUDWidget : public UUserWidget
{
    GENERATED_BODY()

public:

    // 플레이어의 체력 컴포넌트를 HUD에 연결한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Health")
    void SetHealthComponent(UHealthComponent* NewComponent);

    // 플레이어의 포션 컴포넌트를 HUD에 연결한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void SetPotionComponent(UPotionComponent* NewComponent);

    // 게임 시작, 충전, 최대 횟수 변경 시 포션 상태를 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void SetPotionState(int32 Remaining, int32 Capacity);

    // 사용 성공 후 남은 횟수를 받아 해당 칸의 사용 연출을 재생한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Potion")
    void NotifyPotionUsed(int32 RemainingAfterUse);

    // 플레이어의 상호작용 컴포넌트를 HUD에 연결한다.
    UFUNCTION(BlueprintCallable, Category = "HUD|Interaction")
    void SetGuideInteractionComponent(
        UGuideInteractionComponent* NewComponent);

protected:

    // 현재 체력 비율을 표시하는 프로그레스 바.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_PlayerHP;

    // 현재 HUD가 표시할 체력 컴포넌트.
    UPROPERTY(Transient)
    TObjectPtr<UHealthComponent> HealthComponent;

    // 피격, 회복, 최대 체력 변경 시 체력바를 갱신한다.
    UFUNCTION()
    void HandleHealthChanged(float CurrentHP, float MaxHP, float Delta);

    // 연결된 컴포넌트의 현재 체력을 화면에 반영한다.
    void RefreshHealthBar();

    // 현재 HUD가 표시할 포션 컴포넌트.
    UPROPERTY(Transient)
    TObjectPtr<UPotionComponent> PotionComponent;

    // 포션 칸을 왼쪽부터 순서대로 배열에 등록한다.
    virtual void NativeOnInitialized() override;

    // HUD가 화면에 추가될 때 이벤트 연결과 안내 상태를 갱신한다.
    virtual void NativeConstruct() override;

    // HUD가 화면에서 제거될 때 이벤트 연결을 해제한다.
    virtual void NativeDestruct() override;

    // 상호작용 가능한 대상이 있을 때 표시할 안내 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Interaction;

    // 현재 HUD에 연결된 플레이어의 상호작용 컴포넌트.
    UPROPERTY(Transient)
    TObjectPtr<UGuideInteractionComponent> GuideInteractionComponent;

    // 상자 등 일반 상호작용 대상의 변경을 받는다.
    UPROPERTY(Transient)
    TObjectPtr<UInteractionComponent> GeneralInteractionComponent;

    // 일반 상호작용 이벤트 연결과 초기 안내 상태를 갱신한다.
    void ConnectGeneralInteraction(UInteractionComponent* NewComponent);

    UFUNCTION()
    void HandleGeneralInteractionFocusChanged(
        AActor* NewTarget,
        const FText& Prompt);

    // 대상이 변경되면 안내 이미지 표시 여부를 갱신한다.
    UFUNCTION()
    void HandleInteractionTargetChanged(AA7GuideInteractable* NewTarget);

    // 현재 상호작용 가능 여부를 안내 이미지에 반영한다.
    void RefreshInteractionPrompt();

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

    private:
        // 보스 체력바 배경과 게이지를 함께 표시하거나 숨긴다.
        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UCanvasPanel> CV_BOSS_HP;

        UPROPERTY(meta = (BindWidget))
        TObjectPtr<UProgressBar> PB_BOSS_HP_Purple;

        // 플레이어 체력과 구분하여 보스 체력을 보관한다.
        UPROPERTY(Transient)
        TObjectPtr<UHealthComponent> BossHealthComponent;

        // HUD보다 보스가 늦게 생성되어도 연결할 수 있도록 확인한다.
        FTimerHandle BossHealthCheckTimer;

        void FindAndConnectBossHealth();

        UFUNCTION()
        void HandleBossHealthChanged(
            float CurrentHP,
            float MaxHP,
            float Delta);

        void RefreshBossHealthBar();
};