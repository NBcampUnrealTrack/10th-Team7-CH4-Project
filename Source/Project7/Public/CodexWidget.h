#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "A7FieldGuideComponent.h"
#include "CodexWidget.generated.h"

class UCodexEntrySlotWidget;
class UCodexDetailWidget;
class UUniformGridPanel;
class UScrollBox;
class UButton;
class UTexture2D;

// C 키 또는 닫기 버튼으로 외부에 화면 닫기를 요청한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCodexCloseRequested);

// 도감 목록에서 사용하는 종류 필터.
UENUM(BlueprintType)
enum class ECodexCategoryFilter : uint8
{
    All         UMETA(DisplayName = "전체"),
    Interactive UMETA(DisplayName = "오브젝트"),
    Collectible UMETA(DisplayName = "수집품"),
    Monster     UMETA(DisplayName = "몬스터")
};

UCLASS()
class PROJECT7_API UCodexWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Codex|Events")
    FCodexCloseRequested OnCloseRequested;

    // 실제 플레이어의 도감 기록을 연결한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void SetFieldGuideComponent(
        UA7FieldGuideComponent* NewComponent
    );

    // 목록과 상세 화면의 현재 상태를 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void RefreshEntry();

    // 선택한 스테이지와 종류에 맞춰 목록을 다시 만든다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void RebuildEntryList();

    // 자동으로 열 때 선택할 항목을 전달한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void SelectEntryForOpen(FName EntryID);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    // 자식 버튼에 포커스가 있어도 C 키 닫기를 먼저 처리한다.
    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UUniformGridPanel> UG_Entries;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCodexDetailWidget> UI_CodexDetail;

    // 필터 변경 시 목록을 맨 위로 이동한다.
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UScrollBox> SB_Entries;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ESC;

    // 스테이지 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_StageA;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_StageB;

    // 종류 필터 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_CategoryAll;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_CategoryObject;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_CategoryCollectible;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_CategoryMonster;

    // WBP_CodexEntrySlot을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|List")
    TSubclassOf<UCodexEntrySlotWidget> EntrySlotClass;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|List",
        meta = (ClampMin = "1"))
    int32 ColumnCount = 3;

    // 현재 목록에서 선택한 항목.
    UPROPERTY(BlueprintReadOnly, Category = "Codex")
    FName SelectedEntryID = NAME_None;

    // 실제 플레이어의 위치와 별개인 UI 스테이지 선택 값.
    UPROPERTY(BlueprintReadOnly, Category = "Codex|Filter")
    EA7GuideStage SelectedStage = EA7GuideStage::StageA;

    UPROPERTY(BlueprintReadOnly, Category = "Codex|Filter")
    ECodexCategoryFilter SelectedCategory =
        ECodexCategoryFilter::All;
    // 숲속 길 버튼의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Stage")
    TObjectPtr<UTexture2D> StageANormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Stage")
    TObjectPtr<UTexture2D> StageASelectedTexture;

    // 사막 길 버튼의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Stage")
    TObjectPtr<UTexture2D> StageBNormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Stage")
    TObjectPtr<UTexture2D> StageBSelectedTexture;

    // 전체 카테고리의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> AllNormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> AllSelectedTexture;

    // 오브젝트 카테고리의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> ObjectNormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> ObjectSelectedTexture;

    // 수집품 카테고리의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> CollectibleNormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> CollectibleSelectedTexture;

    // 몬스터 카테고리의 미선택·선택 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> MonsterNormalTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Codex|Filter Images|Category")
    TObjectPtr<UTexture2D> MonsterSelectedTexture;

    UPROPERTY(Transient)
    TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

private:
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UCodexEntrySlotWidget>> EntrySlots;

    UFUNCTION()
    void HandleEntryClicked(FName EntryID);

    UFUNCTION()
    void HandleGuideEntryRegistered(FName EntryID);

    UFUNCTION()
    void HandleGuideRequested();

    UFUNCTION()
    void RequestClose();

    UFUNCTION()
    void HandleStageAClicked();

    UFUNCTION()
    void HandleStageBClicked();

    UFUNCTION()
    void HandleCategoryAllClicked();

    UFUNCTION()
    void HandleCategoryObjectClicked();

    UFUNCTION()
    void HandleCategoryCollectibleClicked();

    UFUNCTION()
    void HandleCategoryMonsterClicked();

    void BindGuideEvents();
    void UnbindGuideEvents();
    void RefreshEntryDistances();

    // 스테이지·종류 선택 변경.
    void ChangeStage(EA7GuideStage NewStage);
    void ChangeCategory(ECodexCategoryFilter NewCategory);

    // 현재 필터에 포함되는 항목인지 확인한다.
    bool MatchesCurrentFilter(const FA7GuideEntry& Entry) const;

    // 테스트용 None 항목은 StageA 목록에 표시한다.
    EA7GuideStage GetDisplayStage(EA7GuideStage EntryStage) const;

    // 자동 열기 대상이 필터에 가려지지 않도록 맞춘다.
    void PrepareFilterForEntry(FName EntryID);

    void RefreshFilterButtons();

    // 자동 열기·추적 항목 선택 후 해당 슬롯이 보이도록 스크롤한다.
    void ScrollToSelectedEntry();

    bool bScreenConstructed = false;
    bool bCloseRequested = false;
    float RefreshElapsed = 0.0f;

    FName PendingOpenEntryID = NAME_None;
};