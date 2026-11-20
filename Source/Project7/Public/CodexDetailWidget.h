#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexTypes.h"
#include "A7FieldGuideComponent.h"
#include "CodexDetailWidget.generated.h"


class UFont;
class UTextBlock;
class UImage;
class UWidgetAnimation;
class UButton;
class UTexture2D;
class UCanvasPanel;
class UProgressBar;

// 상세 화면의 추적 버튼 클릭을 부모 도감에 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCodexGuideRequested);

UCLASS()
class PROJECT7_API UCodexDetailWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    
    // 선택한 항목의 데이터와 발견 여부를 받아 상세 화면을 갱신한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Entry")
    void SetEntryContent(
        const FA7GuideEntry& EntryData,
        bool bCollected
    );

    // 항목 선택 시 해당 항목의 보너스 종류를 전달한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Bonus")
    void SetBonusStatType(ECodexBonusStatType NewType);

    // 현재 상세 화면에 표시하는 항목의 추적 상태를 전달한다.
    // 추적 중이면 true, 추적 중지·완료·다른 항목 선택 시에는 false.
    UFUNCTION(BlueprintCallable, Category = "Codex|Tracking")
    void SetSelectedEntryTracking(bool bNewTracking);

    // 실제 추적 시작·종료는 부모 도감에서 처리한다.
    UPROPERTY(BlueprintAssignable, Category = "Codex|Events")
    FCodexGuideRequested OnGuideRequested;

    // 도감에서 선택한 스테이지를 받아 상세 배경을 변경한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Stage")
    void SetSelectedStage(EA7GuideStage NewStage);

    // 선택한 스테이지의 제목과 수집률을 표시한다.
    // ProgressPercent는 0~100 범위다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Stage")
    void SetStageProgress(
        EA7GuideStage NewStage,
        float ProgressPercent
    );

    // 목록이 비면 항목 상세 영역만 숨기고 상단 게이지는 유지한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Entry")
    void SetHasEntryContent(bool bHasEntry);

protected:

    // 상세 화면에 표시할 이름.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_DisplayName;

    // 발견 후 공개하는 설명.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Description;

    // 발견 전에도 공개하는 위치 힌트.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_LocationHint;

    // 미발견 상태에서 사용하는 물음표 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Image_Unknown;

    // 발견 후 사용하는 항목별 상세 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Image_Collect;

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

    // 실제 클릭을 받는 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Guide;

    // 준비·추적 중·완료 이미지를 표시한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Guide_Button;

    // 수집품·몬스터 개수 표시 영역.
    // 오브젝트 선택 시 추적 버튼을 가리지 않도록 숨긴다.
    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UCanvasPanel> CV_CollectibleMonsterNum;

    // 빨간색 추적 준비 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Tracking Images")
    TObjectPtr<UTexture2D> GuideReadyTexture;

    // 파란색 추적 중 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Tracking Images")
    TObjectPtr<UTexture2D> GuideTrackingTexture;

    // 회색 수집 완료 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Tracking Images")
    TObjectPtr<UTexture2D> GuideCompleteTexture;

    // 항목 이미지 뒤에 표시되는 스테이지 배경.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Image_Stage_Bot;

    // 숲속 길 상세 배경.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Stage Images")
    TObjectPtr<UTexture2D> StageABackgroundTexture;

    // 사막 길 상세 배경.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Stage Images")
    TObjectPtr<UTexture2D> StageBBackgroundTexture;

    // 디자이너 미리보기용 값.
    // 게임에서는 부모 도감에서 선택한 스테이지를 전달한다.
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Codex|Stage")
    EA7GuideStage SelectedStage = EA7GuideStage::StageA;

    // 상단 게이지와 별도로 숨길 항목 상세 영역.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> CV_EntryDetail;

    // 스테이지 수집률 게이지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Title_Gauge_Blue;

    // 수집률 퍼센트 텍스트.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Title_NumPercent;

    // 선택한 스테이지의 제목 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Title_Stage;

    // 숲속 길 제목 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Stage Images")
    TObjectPtr<UTexture2D> StageATitleTexture;

    // 사막 길 제목 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Codex|Stage Images")
    TObjectPtr<UTexture2D> StageBTitleTexture;

private:
    // 현재 보너스 종류에 맞게 글자, 색상, 폰트를 갱신한다.
    void RefreshBonusStat();
    
    // 선택한 항목이 현재 추적 대상인지 저장한다.
    bool bSelectedEntryTracking = false;

    // 실제 화면에 구성된 뒤에만 애니메이션을 재생한다.
    bool bTrackingAnimationReady = false;

    // 추적 상태에 맞춰 회전 이미지와 애니메이션을 갱신한다.
    void RefreshTrackingAnimation();

    UFUNCTION()
    void HandleGuideButtonClicked();

    // 선택한 항목이 추적 가능한 종류인지와 발견 여부를 저장한다.
    bool bSelectedEntryIsObject = false;
    bool bSelectedEntryCollected = false;

    // 버튼의 이미지·표시 여부·클릭 가능 여부를 갱신한다.
    void RefreshGuideButton();

    // 선택한 스테이지에 맞는 배경을 적용한다.
    void RefreshStageBackground();
};