#include "CodexDetailWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/UserInterfaceSettings.h"
#include "Fonts/SlateFontInfo.h"

// 디자이너와 게임 화면에 초기 표시 상태를 반영한다.
void UCodexDetailWidget::NativePreConstruct()
{
    Super::NativePreConstruct();

    RefreshBonusStat();
    RefreshTrackingAnimation();
}

// 위젯이 화면에 구성되면 현재 추적 상태를 반영한다.
void UCodexDetailWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bTrackingAnimationReady = true;

    if (IM_Guide_Button_Tracking_Rotation)
    {
        // 이미지 자신의 중심을 기준으로 회전한다.
        IM_Guide_Button_Tracking_Rotation->SetRenderTransformPivot(
            FVector2D(0.5f, 0.5f)
        );
    }

    RefreshTrackingAnimation();
}

// 도감 화면이 제거되면 애니메이션을 정지한다.
void UCodexDetailWidget::NativeDestruct()
{
    bTrackingAnimationReady = false;

    if (AN_Guide_Button_Rotation)
    {
        StopAnimation(AN_Guide_Button_Rotation);
    }

    Super::NativeDestruct();
}

// 선택한 도감 항목의 보너스 종류를 받아 화면을 갱신한다.
void UCodexDetailWidget::SetBonusStatType(
    ECodexBonusStatType NewType
)
{
    BonusStatType = NewType;

    RefreshBonusStat();
}

// 현재 상세 화면에 표시하는 항목의 추적 여부를 전달받는다.
// 추적 중지·수집 완료·추적하지 않는 항목 선택 시 false를 전달한다.
void UCodexDetailWidget::SetSelectedEntryTracking(
    bool bNewTracking
)
{
    bSelectedEntryTracking = bNewTracking;

    RefreshTrackingAnimation();
}

// 하나의 텍스트 위젯으로 보너스 이름과 색상을 변경한다.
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
        StatName = NSLOCTEXT(
            "Codex", "BonusHealth", "체력"
        );
        StatColor = FColor::FromHex(TEXT("E65555FF"));
        break;

    case ECodexBonusStatType::Attack:
        StatName = NSLOCTEXT(
            "Codex", "BonusAttack", "공격력"
        );
        StatColor = FColor::FromHex(TEXT("55A3E6FF"));
        break;

    case ECodexBonusStatType::Defense:
        StatName = NSLOCTEXT(
            "Codex", "BonusDefense", "방어력"
        );
        StatColor = FColor::FromHex(TEXT("2BAF98FF"));
        break;

    default:
        // 보너스가 없는 항목은 보너스 문구를 숨긴다.
        bHasBonus = false;
        break;
    }

    // 기존 폰트의 외곽선 등 설정은 유지한다.
    FSlateFontInfo FontInfo = T_Bonus_Stat->GetFont();

    // Class Defaults에서 지정한 레코체 Font 에셋을 적용한다.
    if (BonusFont)
    {
        FontInfo.FontObject = BonusFont.Get();
    }

    // 디자이너에 표시되는 폰트 크기가 25가 되도록 환산한다.
    const UUserInterfaceSettings* UISettings =
        GetDefault<UUserInterfaceSettings>();

    FontInfo.Size =
        25.0f *
        static_cast<float>(UISettings->GetFontDisplayDPI()) /
        static_cast<float>(FontConstants::RenderDPI);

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

    // 뒤쪽 일반 문구는 기존 폰트와 색상을 유지한다.
    if (T_Bonus_Normal)
    {
        T_Bonus_Normal->SetVisibility(BonusVisibility);
    }
}

// 추적 상태에 맞춰 회전 이미지와 애니메이션을 갱신한다.
// 회전 각도는 코드로 계산하지 않고 제작한 애니메이션을 사용한다.
void UCodexDetailWidget::RefreshTrackingAnimation()
{
    if (!IM_Guide_Button_Tracking_Rotation)
    {
        return;
    }

    if (!bSelectedEntryTracking)
    {
        // 추적하지 않는 항목을 표시하면 재생을 멈춘다.
        if (AN_Guide_Button_Rotation &&
            IsAnimationPlaying(AN_Guide_Button_Rotation))
        {
            StopAnimation(AN_Guide_Button_Rotation);
        }

        // 정지 후 숨겨서 원래 상태 복원의 영향을 피한다.
        IM_Guide_Button_Tracking_Rotation->SetVisibility(
            ESlateVisibility::Collapsed
        );

        return;
    }

    // 회전 이미지가 버튼 클릭을 가로막지 않도록 한다.
    IM_Guide_Button_Tracking_Rotation->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    // 디자이너에서는 자동 재생하지 않는다.
    // 실제 위젯 구성이 완료된 뒤에만 재생한다.
    if (IsDesignTime() ||
        !bTrackingAnimationReady ||
        !AN_Guide_Button_Rotation)
    {
        return;
    }

    // 이미 재생 중이라면 처음부터 다시 시작하지 않는다.
    if (!IsAnimationPlaying(AN_Guide_Button_Rotation))
    {
        PlayAnimation(
            AN_Guide_Button_Rotation,
            0.0f,                           // 0초부터 시작
            0,                              // 무한 반복
            EUMGSequencePlayMode::Forward,
            1.0f,                           // 기본 속도
            true                            // 종료 시 원래 상태 복원
        );
    }
}