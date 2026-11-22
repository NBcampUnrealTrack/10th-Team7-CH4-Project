#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ConfirmPopupWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;

// 팝업에서 확인할 작업 종류.
UENUM(BlueprintType)
enum class EMenuConfirmAction : uint8
{
    Save        UMETA(DisplayName = "Save"),
    Load        UMETA(DisplayName = "Load"),
    Sanctuary   UMETA(DisplayName = "Sanctuary"),
    Title       UMETA(DisplayName = "Title"),
    Quit        UMETA(DisplayName = "Quit"),

    // 스테이지 선택 화면에서 이동 확인.
    StageTravel UMETA(DisplayName = "Stage Travel")
};

// 작업별로 표시할 이미지와 문구.
USTRUCT(BlueprintType)
struct FMenuConfirmContent
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<UTexture2D> Icon = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Title;

    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        meta = (MultiLine = true))
    FText Contents;
};

// 예를 누르면 확인한 작업을 메뉴에 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FMenuActionConfirmed,
    EMenuConfirmAction,
    Action
);

// 아니요 또는 ESC로 취소했음을 메뉴에 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FMenuConfirmationCancelled);

UCLASS()
class PROJECT7_API UConfirmPopupWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UConfirmPopupWidget(const FObjectInitializer& ObjectInitializer);

    // 화면에 추가하기 전에 호출하여 작업 종류를 지정한다.
    UFUNCTION(BlueprintCallable, Category = "Menu|Confirm")
    void SetConfirmationAction(EMenuConfirmAction NewAction);

    UPROPERTY(BlueprintAssignable, Category = "Menu|Confirm")
    FMenuActionConfirmed OnConfirmed;

    UPROPERTY(BlueprintAssignable, Category = "Menu|Confirm")
    FMenuConfirmationCancelled OnCancelled;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativePreConstruct() override;
    virtual void NativeConstruct() override;

    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Icon;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Title;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Contents;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTW_Yes;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTW_No;

    // 각 항목은 WBP의 Class Defaults에서 수정한다.
    // 저장 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent SaveContent;

    // 불러오기 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent LoadContent;

    // 성소 이동 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent SanctuaryContent;

    // 타이틀 화면 이동 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent TitleContent;
    
    // 게임 종료 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent QuitContent;

    // 스테이지 이동 확인 문구와 아이콘.
    UPROPERTY(EditDefaultsOnly, Category = "Menu|Confirm Content")
    FMenuConfirmContent StageTravelContent;

    // 디자이너에서 확인할 작업 종류.
    UPROPERTY(EditAnywhere, Category = "Menu|Preview")
    EMenuConfirmAction PreviewAction = EMenuConfirmAction::Save;

private:
    UFUNCTION()
    void HandleYesClicked();

    UFUNCTION()
    void HandleNoClicked();

    void RefreshContent();

    const FMenuConfirmContent& GetContent(
        EMenuConfirmAction Action
    ) const;

    EMenuConfirmAction CurrentAction = EMenuConfirmAction::Save;

    // 연속 클릭으로 작업이 중복 실행되는 것을 막는다.
    bool bResponseSent = false;
};