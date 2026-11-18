#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StatWidget.generated.h"

class UButton;
class UCanvasPanel;
class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

// 스킬 설명창에서 교체할 내용.
// 실제 스킬 효과를 변경하는 설정은 아니다.
USTRUCT(BlueprintType)
struct FStatSkillDescription
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText Name;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
    FText Contents;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText ValueLabel;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText BeforeValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FText AfterValue;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
    FText LockedComment;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
    FText ClearedComment;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    TObjectPtr<UTexture2D> Background;
};

// 화면 제거와 게임 입력 복귀를 외부에 요청한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FStatCloseRequested);

UCLASS()
class PROJECT7_API UStatWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Stat|Events")
    FStatCloseRequested OnCloseRequested;

    UFUNCTION(BlueprintCallable, Category = "Stat")
    void RefreshDisplay();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    virtual FReply NativeOnPreviewKeyDown(
        const FGeometry& InGeometry,
        const FKeyEvent& InKeyEvent
    ) override;

    // 최종 스탯과 포함된 보너스.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Stat_HP;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Stat_Attack;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Stat_Defense;

    // 스테이지별 수집률.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Stat_GaugeA;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Stat_GaugeB;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_PercentA;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_PercentB;

    // 닫기와 설명 표시 버튼.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_ESC;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Skill_E;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Skill_Q;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Boss;

    // E와 Q가 공유하는 설명창.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> CV_Detail_Skill;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Skill_Bot;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_Name;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_Contents;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_DemageNum;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_Before;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_After;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_Comment;

    // 보스 설명 내용은 디자이너에 설정한 것을 사용한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> CV_Detail_Boss;

    // 미완료·완료 상태 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> SkillEGrayTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> SkillEOnTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> SkillQGrayTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> SkillQOnTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> BossGrayTexture;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Icons")
    TObjectPtr<UTexture2D> BossOnTexture;

    // 제목·설명·강화 전후 수치·배경을 에디터에서 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Stat|Descriptions")
    FStatSkillDescription SkillEDescription;

    UPROPERTY(EditDefaultsOnly, Category = "Stat|Descriptions")
    FStatSkillDescription SkillQDescription;

private:
    UFUNCTION()
    void RequestClose();

    UFUNCTION()
    void HandleSkillEHovered();

    UFUNCTION()
    void HandleSkillQHovered();

    UFUNCTION()
    void HandleBossHovered();

    UFUNCTION()
    void HandleDescriptionUnhovered();

    void HideDescriptions();
    void ShowSkillDescription(bool bSkillE);

    void ApplyButtonTexture(
        UButton* Button,
        UTexture2D* Texture
    );

    bool bScreenConstructed = false;
    bool bCloseRequested = false;

    bool bStageACleared = false;
    bool bStageBCleared = false;

    // 0: 없음, 1: E, 2: Q, 3: 보스.
    uint8 ActiveDescription = 0;

    float RefreshElapsed = 0.0f;
};