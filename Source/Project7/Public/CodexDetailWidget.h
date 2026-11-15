#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexDetailWidget.generated.h"

class UFont;
class UTextBlock;
class UImage;
class UWidgetAnimation;

// 상세 화면에 표시할 보너스 종류.
UENUM(BlueprintType)
enum class ECodexBonusStatType : uint8
{
    None    UMETA(DisplayName = "없음"),
    Health  UMETA(DisplayName = "체력"),
    Attack  UMETA(DisplayName = "공격력"),
    Defense UMETA(DisplayName = "방어력")
};

UCLASS()
class PROJECT7_API UCodexDetailWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 항목 선택 시 해당 항목의 보너스 종류를 전달한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Bonus")
    void SetBonusStatType(ECodexBonusStatType NewType);

    // 현재 상세 화면에 표시하는 항목의 추적 상태를 전달한다.
    // 추적 중이면 true, 추적 중지·완료·다른 항목 선택 시에는 false.
    UFUNCTION(BlueprintCallable, Category = "Codex|Tracking")
    void SetSelectedEntryTracking(bool bNewTracking);

protected:
    // 디자이너 미리보기와 게임 화면 모두에 설정을 반영한다.
    virtual void NativePreConstruct() override;

    // 체력·공격력·방어력 중 하나를 표시하는 텍스트.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Bonus_Stat;

    // 뒤에 붙는 "이 증가합니다." 텍스트.
    // 위젯이 없어도 컴파일할 수 있도록 선택 연결로 둔다.
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UTextBlock> T_Bonus_Normal;

    // Class Defaults에서 레코체 Font 에셋을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Bonus")
    TObjectPtr<UFont> BonusFont;

    // 초기 표시 및 디자이너 확인용 값.
    // 실제 항목 선택 시 SetBonusStatType으로 변경한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|Bonus")
    ECodexBonusStatType BonusStatType = ECodexBonusStatType::Defense;

    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 추적 버튼 위에서 회전하는 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Guide_Button_Tracking_Rotation;

    // WBP_CodexDetail에서 제작한 회전 애니메이션.
    // 위젯의 애니메이션 이름과 정확히 같아야 한다.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Guide_Button_Rotation;

private:
    // 현재 보너스 종류에 맞게 글자, 색상, 폰트를 갱신한다.
    void RefreshBonusStat();
    
    // 선택한 항목이 현재 추적 대상인지 저장한다.
    bool bSelectedEntryTracking = false;

    // 실제 화면에 구성된 뒤에만 애니메이션을 재생한다.
    bool bTrackingAnimationReady = false;

    // 추적 상태에 맞춰 회전 이미지와 애니메이션을 갱신한다.
    void RefreshTrackingAnimation();
};