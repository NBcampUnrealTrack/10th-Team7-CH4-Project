#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexWidget.generated.h"

class UImage;
class UTexture2D;
class UA7FieldGuideComponent;
class UTextBlock;

// ESC 입력 시 화면을 관리하는 쪽에 닫기를 요청한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCodexCloseRequested);

// 도시 쥐의 등록 여부에 따라 선택된 아이콘을 표시한다.
UCLASS()
class PROJECT7_API UCodexWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 도감 닫기와 입력 복귀를 외부에 요청한다.
    UPROPERTY(BlueprintAssignable, Category = "Codex|Events")
    FCodexCloseRequested OnCloseRequested;

    // 플레이어의 실제 도감 기록을 연결한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void SetFieldGuideComponent(UA7FieldGuideComponent* NewComponent);

    // 현재 등록 여부를 아이콘에 반영한다.
    UFUNCTION(BlueprintCallable, Category = "Codex")
    void RefreshEntry();

protected:
    // ESC 입력을 받을 수 있도록 설정한다.
    virtual void NativeOnInitialized() override;

    // 도감이 열릴 때 등록 이벤트를 연결하고 아이콘을 갱신한다.
    virtual void NativeConstruct() override;

    // 도감이 닫힐 때 등록 이벤트 연결을 해제한다.
    virtual void NativeDestruct() override;

    // 도감에 포커스가 있을 때 ESC 입력을 처리한다.
    virtual FReply NativeOnKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent) override;

    // 위젯 BP에서 Test_Mouse로 설정한다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex")
    FName SelectedEntryID = NAME_None;

    // 첫 번째 칸에 배치한 이미지 위젯.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_CodexEntry;

    // 등록된 항목의 이름. 미등록 상태에서는 물음표를 표시한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_DisplayName;

    // 등록 후 공개할 상세 설명.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Description;

    // 등록 전에도 표시할 위치 힌트.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_LocationHint;

    // 미등록 상태에서 사용할 선택된 물음표 이미지.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> UnknownSelectedTexture;

    // 등록 완료 상태에서 사용할 선택된 완료 이미지.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Codex|Images")
    TObjectPtr<UTexture2D> CompleteSelectedTexture;

    // 플레이어의 도감 등록 기록.
    UPROPERTY(Transient)
    TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

    // 현재 항목이 등록되면 아이콘을 갱신한다.
    UFUNCTION()
    void HandleGuideEntryRegistered(FName EntryID);

private:
    // ESC를 누르고 있을 때 닫기 요청이 반복되는 것을 막는다.
    bool bCloseRequested = false;
};