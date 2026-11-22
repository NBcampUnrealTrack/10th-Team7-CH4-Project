#include "CodexDetailWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/UserInterfaceSettings.h"
#include "Fonts/SlateFontInfo.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/ProgressBar.h"

void UCodexDetailWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bTrackingAnimationReady = true;

    if (BTN_Guide)
    {
        // 다시 열어도 클릭 이벤트가 중복 연결되지 않도록 한다.
        BTN_Guide->OnClicked.AddUniqueDynamic(
            this,
            &UCodexDetailWidget::HandleGuideButtonClicked
        );
    }

    if (IM_Guide_Button_Tracking_Rotation)
    {
        IM_Guide_Button_Tracking_Rotation->SetRenderTransformPivot(
            FVector2D(0.5f, 0.5f)
        );
    }

    RefreshGuideButton();
    RefreshTrackingAnimation();
}

// 디자이너와 게임 화면에 보너스·스테이지 배경을 반영한다.
void UCodexDetailWidget::NativePreConstruct()
{
    Super::NativePreConstruct();

    RefreshBonusStat();
    RefreshStageBackground();

    // 디자이너에서는 회전 이미지를 보여 위치를 편집할 수 있게 한다.
    if (IsDesignTime())
    {
        if (IM_Guide_Button_Tracking_Rotation)
        {
            IM_Guide_Button_Tracking_Rotation->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );
        }

        return;
    }

    // 게임에서는 실제 추적 상태에 맞춰 표시한다.
    RefreshGuideButton();
    RefreshTrackingAnimation();
}

// 화면이 제거되면 애니메이션을 정지한다.
void UCodexDetailWidget::NativeDestruct()
{
    bTrackingAnimationReady = false;

    if (AN_Guide_Button_Rotation)
    {
        StopAnimation(AN_Guide_Button_Rotation);
    }

    Super::NativeDestruct();
}

// 선택한 항목의 보너스 종류를 전달받는다.
void UCodexDetailWidget::SetBonusStatType(
    ECodexBonusStatType NewType
)
{
    BonusStatType = NewType;

    RefreshBonusStat();

}

// 실제 추적 상태를 전달받아 버튼과 회전 표시를 맞춘다.
void UCodexDetailWidget::SetSelectedEntryTracking(
    bool bNewTracking
)
{
    // 수집품·몬스터와 발견 완료한 항목은 추적 표시하지 않는다.
    bSelectedEntryTracking =
        bNewTracking &&
        bSelectedEntryIsObject &&
        !bSelectedEntryCollected;

    RefreshGuideButton();
    RefreshTrackingAnimation();
}

// 보너스 이름과 색상, 폰트를 변경한다.
void UCodexDetailWidget::RefreshBonusStat()
{
    if (!T_Bonus_Stat)
    {
        return;
    }

    FText StatName;
    FColor StatColor = FColor::White;
    bool bHasBonus = true;

    switch (BonusStatType)
    {
    case ECodexBonusStatType::Health:
        StatName = NSLOCTEXT("Codex", "BonusHealth", "체력");
        StatColor = FColor::FromHex(TEXT("E65555FF"));
        break;

    case ECodexBonusStatType::Attack:
        StatName = NSLOCTEXT("Codex", "BonusAttack", "공격력");
        StatColor = FColor::FromHex(TEXT("55A3E6FF"));
        break;

    case ECodexBonusStatType::Defense:
        StatName = NSLOCTEXT("Codex", "BonusDefense", "방어력");
        StatColor = FColor::FromHex(TEXT("2BAF98FF"));
        break;

    default:
        // 보너스가 없는 항목은 문구를 숨긴다.
        bHasBonus = false;
        break;
    }

    // 기존 외곽선 등 폰트 설정은 유지한다.
    FSlateFontInfo FontInfo = T_Bonus_Stat->GetFont();

    if (BonusFont)
    {
        FontInfo.FontObject = BonusFont.Get();
    }

    /*
    // 디자이너 표시 크기가 25가 되도록 환산한다.
    const UUserInterfaceSettings* UISettings =
        GetDefault<UUserInterfaceSettings>();

    FontInfo.Size =
        25.0f *
        static_cast<float>(UISettings->GetFontDisplayDPI()) /
        static_cast<float>(FontConstants::RenderDPI);
     */

    T_Bonus_Stat->SetFont(FontInfo);
    T_Bonus_Stat->SetText(StatName);

    // HEX 색상을 sRGB에서 선형 색상으로 변환한다.
    T_Bonus_Stat->SetColorAndOpacity(
        FSlateColor(
            FLinearColor::FromSRGBColor(StatColor)
        )
    );

    const ESlateVisibility BonusVisibility = bHasBonus
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed;

    T_Bonus_Stat->SetVisibility(BonusVisibility);

    // 뒤쪽 문구는 기존 폰트와 색상을 유지한다.
    if (T_Bonus_Normal)
    {
        T_Bonus_Normal->SetVisibility(BonusVisibility);
    }
}

// 추적 상태에 맞춰 회전 이미지와 애니메이션을 갱신한다.
void UCodexDetailWidget::RefreshTrackingAnimation()
{
    if (!IM_Guide_Button_Tracking_Rotation)
    {
        return;
    }

    if (!bSelectedEntryTracking)
    {
        // 추적 중이 아니면 정지한 뒤 숨긴다.
        if (AN_Guide_Button_Rotation &&
            IsAnimationPlaying(AN_Guide_Button_Rotation))
        {
            StopAnimation(AN_Guide_Button_Rotation);
        }

        IM_Guide_Button_Tracking_Rotation->SetVisibility(
            ESlateVisibility::Collapsed
        );

        return;
    }

    // 이미지가 버튼 클릭을 가로막지 않도록 한다.
    IM_Guide_Button_Tracking_Rotation->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    // 디자이너에서는 자동 재생하지 않는다.
    if (IsDesignTime() ||
        !bTrackingAnimationReady ||
        !AN_Guide_Button_Rotation)
    {
        return;
    }

    // 이미 재생 중이면 처음부터 다시 시작하지 않는다.
    if (!IsAnimationPlaying(AN_Guide_Button_Rotation))
    {
        PlayAnimation(
            AN_Guide_Button_Rotation,
            0.0f,                           // 시작 시간
            0,                              // 무한 반복
            EUMGSequencePlayMode::Forward,
            1.0f,                           // 재생 속도
            true                            // 종료 시 원래 상태 복원
        );
    }
}

// 선택한 항목의 상세 정보와 추적 버튼 표시 조건을 갱신한다.
void UCodexDetailWidget::SetEntryContent(
    const FA7GuideEntry& EntryData,
    bool bCollected
)
{
    bSelectedEntryIsObject =
        EntryData.Category == EA7GuideCategory::Interactive;

    bSelectedEntryCollected = bCollected;

    if (T_DisplayName)
    {
        T_DisplayName->SetText(
            bCollected
            ? EntryData.DisplayName
            : FText::FromString(TEXT("???"))
        );
    }

    if (T_Description)
    {
        T_Description->SetText(
            bCollected
            ? EntryData.Description
            : FText::GetEmpty()
        );
    }

    if (T_LocationHint)
    {
        T_LocationHint->SetText(EntryData.LocationHint);
    }

    if (IM_Image_Unknown)
    {
        IM_Image_Unknown->SetVisibility(
            bCollected
            ? ESlateVisibility::Hidden
            : ESlateVisibility::HitTestInvisible
        );
    }

    if (IM_Image_Collect)
    {
        if (bCollected && IsValid(EntryData.DetailImage.Get()))
        {
            IM_Image_Collect->SetBrushFromTexture(
                EntryData.DetailImage.Get(),
                false
            );

            IM_Image_Collect->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );
        }
        else
        {
            IM_Image_Collect->SetVisibility(
                ESlateVisibility::Hidden
            );
        }
    }

    SetBonusStatType(EntryData.BonusStatType);

    // 몬스터는 보너스 설명 문구를 숨긴다.
    // 다른 종류를 선택하면 보너스 설정에 맞게 다시 표시한다.
    if (T_Bonus_Normal)
    {
        const bool bShowBonusText =
            EntryData.Category != EA7GuideCategory::Monster &&
            EntryData.BonusStatType != ECodexBonusStatType::None;

        T_Bonus_Normal->SetVisibility(
            bShowBonusText
            ? ESlateVisibility::HitTestInvisible
            : ESlateVisibility::Collapsed);
    }

    // 발견 완료 또는 추적 불가 종류로 바뀌면 회전 표시를 해제한다.
    if (!bSelectedEntryIsObject || bSelectedEntryCollected)
    {
        bSelectedEntryTracking = false;
    }

    RefreshGuideButton();
    RefreshTrackingAnimation();
}

// 유효한 미발견 오브젝트일 때만 부모에게 클릭을 전달한다.
void UCodexDetailWidget::HandleGuideButtonClicked()
{
    if (!bSelectedEntryIsObject || bSelectedEntryCollected)
    {
        return;
    }

    OnGuideRequested.Broadcast();
}

// 추적 버튼의 표시와 이미지를 갱신한다.
void UCodexDetailWidget::RefreshGuideButton()
{
    // 처치·수집 개수 UI는 모든 항목에서 숨긴다.
    if (CV_CollectibleMonsterNum)
    {
        CV_CollectibleMonsterNum->SetVisibility(
            ESlateVisibility::Collapsed);
    }

    if (BTN_Guide)
    {
        BTN_Guide->SetVisibility(
            bSelectedEntryIsObject
            ? ESlateVisibility::Visible
            : ESlateVisibility::Collapsed
        );

        // 이미 발견한 오브젝트는 다시 추적할 수 없다.
        BTN_Guide->SetIsEnabled(
            bSelectedEntryIsObject && !bSelectedEntryCollected
        );
    }

    if (!IM_Guide_Button)
    {
        return;
    }

    UTexture2D* ButtonTexture = nullptr;

    if (bSelectedEntryCollected)
    {
        ButtonTexture = GuideCompleteTexture.Get();
    }
    else if (bSelectedEntryTracking)
    {
        ButtonTexture = GuideTrackingTexture.Get();
    }
    else
    {
        ButtonTexture = GuideReadyTexture.Get();
    }

    if (bSelectedEntryIsObject && IsValid(ButtonTexture))
    {
        IM_Guide_Button->SetBrushFromTexture(
            ButtonTexture,
            false
        );

        IM_Guide_Button->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );
    }
    else
    {
        // 설정 누락 시 이전 상태의 이미지가 남지 않도록 한다.
        IM_Guide_Button->SetVisibility(
            ESlateVisibility::Hidden
        );
    }
}

// 부모 도감에서 선택한 스테이지를 전달받는다.
void UCodexDetailWidget::SetSelectedStage(
    EA7GuideStage NewStage)
{
    // 기존 테스트 데이터의 None은 숲속 길로 처리한다.
    SelectedStage = NewStage == EA7GuideStage::None
        ? EA7GuideStage::StageA
        : NewStage;

    RefreshStageBackground();
}

// 상세 이미지 뒤의 스테이지 배경을 변경한다.
void UCodexDetailWidget::RefreshStageBackground()
{
    if (!IM_Image_Stage_Bot)
    {
        return;
    }

    UTexture2D* BackgroundTexture = nullptr;

    switch (SelectedStage)
    {
    case EA7GuideStage::StageA:
        BackgroundTexture = StageABackgroundTexture.Get();
        break;

    case EA7GuideStage::StageB:
        BackgroundTexture = StageBBackgroundTexture.Get();
        break;

    default:
        break;
    }

    if (!IsValid(BackgroundTexture))
    {
        // 설정이 빠진 경우 이전 스테이지 배경이 남지 않도록 숨긴다.
        IM_Image_Stage_Bot->SetVisibility(
            ESlateVisibility::Hidden
        );
        return;
    }

    // 디자이너에서 정한 크기를 유지하며 이미지만 교체한다.
    IM_Image_Stage_Bot->SetBrushFromTexture(
        BackgroundTexture,
        false
    );

    IM_Image_Stage_Bot->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );
}

// 스테이지 제목과 실제 수집률을 화면에 반영한다.
void UCodexDetailWidget::SetStageProgress(
    EA7GuideStage NewStage,
    float ProgressPercent)
{
    // 기존 스테이지 배경 변경 기능도 함께 사용한다.
    SetSelectedStage(NewStage);

    const float SafePercent = FMath::IsFinite(ProgressPercent)
        ? FMath::Clamp(ProgressPercent, 0.0f, 100.0f)
        : 0.0f;

    if (PB_Title_Gauge_Blue)
    {
        // ProgressBar는 0~1 범위를 사용한다.
        PB_Title_Gauge_Blue->SetPercent(SafePercent / 100.0f);
    }

    if (T_Title_NumPercent)
    {
        // 79.9%를 80%로 표시하지 않도록 정수 부분만 표시한다.
        // 클리어 판정 자체는 기존 시스템이 실제 수집률로 처리한다.
        const int32 DisplayPercent = FMath::FloorToInt(SafePercent);

        T_Title_NumPercent->SetText(
            FText::Format(
                NSLOCTEXT("Codex", "StageProgressPercent", "{0}%"),
                FText::AsNumber(DisplayPercent)
            )
        );
    }

    if (IM_Title_Stage)
    {
        UTexture2D* TitleTexture = nullptr;

        switch (SelectedStage)
        {
        case EA7GuideStage::StageA:
            TitleTexture = StageATitleTexture.Get();
            break;

        case EA7GuideStage::StageB:
            TitleTexture = StageBTitleTexture.Get();
            break;

        default:
            break;
        }

        if (IsValid(TitleTexture))
        {
            IM_Title_Stage->SetBrushFromTexture(
                TitleTexture,
                false
            );

            IM_Title_Stage->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );
        }
        else
        {
            // 이미지 설정이 없으면 이전 제목을 남기지 않는다.
            IM_Title_Stage->SetVisibility(
                ESlateVisibility::Hidden
            );
        }
    }
}

// 상단 정보는 유지하고 항목 상세 영역만 표시하거나 숨긴다.
void UCodexDetailWidget::SetHasEntryContent(bool bHasEntry)
{
    if (CV_EntryDetail)
    {
        CV_EntryDetail->SetVisibility(
            bHasEntry
            ? ESlateVisibility::SelfHitTestInvisible
            : ESlateVisibility::Hidden
        );
    }

    if (!bHasEntry)
    {
        // 항목이 없을 때 회전 애니메이션도 정지한다.
        SetSelectedEntryTracking(false);
    }
}