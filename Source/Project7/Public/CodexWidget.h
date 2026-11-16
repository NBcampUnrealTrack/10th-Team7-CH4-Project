#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexWidget.generated.h"

class UA7FieldGuideComponent;
class UCodexEntrySlotWidget;
class UCodexDetailWidget;
class UUniformGridPanel;
class UButton;

// ESC 입력 시 화면을 관리하는 쪽에 닫기를 요청한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCodexCloseRequested);

UCLASS()
class PROJECT7_API UCodexWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 기존 BP의 도감 닫기 연결을 그대로 사용한다.
    UPROPERTY(BlueprintAssignable, Category = "Codex|Events")
    FCodexCloseRequested OnCloseRequested;

    // 플레이어의 실제 도감 기록을 연결한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void SetFieldGuideComponent(
        UA7FieldGuideComponent* NewComponent
    );

    // 현재 목록의 발견·선택 상태와 상세 정보를 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void RefreshEntry();

    // 현재 도감 데이터로 목록을 다시 생성한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void RebuildEntryList();

    // 자동으로 열 때 선택할 항목을 지정한다.
    // 이미 열린 상태라면 해당 항목으로 선택만 변경한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void SelectEntryForOpen(FName EntryID);

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 이미 진행 중인 추적 상태도 열린 도감에 반영한다.
    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    // 목록 버튼에 포커스가 있어도 ESC 닫기를 먼저 처리한다.
    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    // 항목 슬롯을 넣을 목록 패널.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UUniformGridPanel> UG_Entries;

    // 부모 도감에 배치한 상세 위젯.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCodexDetailWidget> UI_CodexDetail;

    // Class Defaults에서 WBP_CodexEntrySlot을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|List")
    TSubclassOf<UCodexEntrySlotWidget> EntrySlotClass;

    // 한 줄에 표시할 아이콘 수.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|List",
        meta = (ClampMin = "1"))
    int32 ColumnCount = 3;

    // 처음 선택할 항목. 없으면 목록의 첫 항목을 선택한다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
    FName SelectedEntryID = NAME_None;

    // 실제 플레이어의 등록 기록.
    UPROPERTY(Transient)
    TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

    // 도감 오른쪽 위 닫기 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ESC;

private:
    // 생성한 슬롯을 항목 ID로 관리한다.
    UPROPERTY(Transient)
    TMap<FName, TObjectPtr<UCodexEntrySlotWidget>> EntrySlots;

    // 슬롯에서 전달한 클릭 이벤트.
    UFUNCTION()
    void HandleEntryClicked(FName EntryID);

    // 새로운 항목이 등록되면 화면을 갱신한다.
    UFUNCTION()
    void HandleGuideEntryRegistered(FName EntryID);

    void BindGuideEvents();
    void UnbindGuideEvents();

    bool bScreenConstructed = false;
    bool bCloseRequested = false;

    // 전체 목록을 매 프레임 갱신하지 않도록 간격을 둔다.
    float RefreshElapsed = 0.0f;

    // 상세 화면의 추적 버튼 요청을 처리한다.
    UFUNCTION()
    void HandleGuideRequested();

    // 미발견 오브젝트의 목록 거리를 갱신한다.
    void RefreshEntryDistances();

    // C 키와 닫기 버튼이 공통으로 사용하는 닫기 요청.
    UFUNCTION()
    void RequestClose();

    // 자동 열기에서 지정한 항목.
    // 다음 화면 구성 때 한 번 사용하고 초기화한다.
    FName PendingOpenEntryID = NAME_None;
};