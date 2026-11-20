#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "A7FieldGuideComponent.h"
#include "CodexEntrySlotWidget.generated.h"


class UButton;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidgetAnimation;

// 클릭한 도감 항목의 ID를 부모 도감 화면으로 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FCodexEntryClicked,
    FName,
    EntryID
);

UCLASS()
class PROJECT7_API UCodexEntrySlotWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Codex|Events")
    FCodexEntryClicked OnEntryClicked;

    // 목록 생성 시 항목 정보와 발견 후 사용할 이미지를 전달한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Entry")
    void SetupEntry(
        FName NewEntryID,
        EA7GuideCategory NewCategory,
        UTexture2D* NewCollectedTexture,
        UTexture2D* NewCollectedSelectedTexture
    );

    // 부모 화면에서 발견·선택·추적 상태를 전달한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Entry")
    void SetEntryState(
        bool bNewCollected,
        bool bNewSelected,
        bool bNewTracking
    );

    // 거리 단위는 m.
    // 다른 스테이지이거나 유효한 거리가 없으면 -m로 표시한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Entry")
    void SetEntryDistance(
        bool bNewSameStage,
        float NewDistanceMeters
    );

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativePreConstruct() override;


    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Entry;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Icon;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Icon_Pin;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Icon_Rotation;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Icon_Distance;

    // 미발견 오브젝트의 일반 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownObjectTexture;

    // 미발견 오브젝트의 선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownObjectSelectedTexture;

    // 미발견 오브젝트가 선택되어 있고 추적 중일 때의 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownObjectTrackingSelectedTexture;

    // 미발견 수집품·몬스터의 일반 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownTexture;

    // 미발견 수집품·몬스터의 선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownSelectedTexture;

    // 발견 후 일반 이미지. 실제 사용 시 항목별로 전달받는다.
    UPROPERTY(EditAnywhere, Category = "Codex|Entry")
    TObjectPtr<UTexture2D> CollectedTexture;

    // 발견 후 선택 이미지. 실제 사용 시 항목별로 전달받는다.
    UPROPERTY(EditAnywhere, Category = "Codex|Entry")
    TObjectPtr<UTexture2D> CollectedSelectedTexture;

    // 아래 값들은 디자이너에서 상태를 미리 확인할 때도 사용한다.
    UPROPERTY(EditAnywhere, Category = "Codex|Entry")
    FName EntryID = NAME_None;

    UPROPERTY(EditAnywhere, Category = "Codex|Entry")
    EA7GuideCategory EntryCategory = EA7GuideCategory::Interactive;

    UPROPERTY(EditAnywhere, Category = "Codex|State")
    bool bCollected = false;

    UPROPERTY(EditAnywhere, Category = "Codex|State")
    bool bSelected = false;

    UPROPERTY(EditAnywhere, Category = "Codex|State")
    bool bTracking = false;

    UPROPERTY(EditAnywhere, Category = "Codex|State")
    bool bSameStage = true;

    UPROPERTY(EditAnywhere, Category = "Codex|State")
    float DistanceMeters = -1.0f;

    // 추적 중 반복 재생할 위젯 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Guide_Icon_Rotation;

private:
    UFUNCTION()
    void HandleEntryClicked();

    void RefreshVisuals();
    void RefreshDistance();

    // 미발견 조사 오브젝트만 추적 표시를 허용한다.
    bool ShouldShowTracking() const;

    
};