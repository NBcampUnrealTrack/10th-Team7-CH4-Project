#include "StatWidget.h"

#include "A7FieldGuideComponent.h"
#include "A7GameInstance.h"
#include "PlayerHealthComponent.h"
#include "StatComponent.h"

#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "Styling/SlateTypes.h"

namespace
{
    // 소수점은 최대 한 자리까지 표시한다.
    FText MakeStatNumber(float Value)
    {
        FNumberFormattingOptions Options;
        Options.SetMinimumFractionalDigits(0);
        Options.SetMaximumFractionalDigits(1);

        return FText::AsNumber(Value, &Options);
    }

    // 최종값에 보너스를 다시 더하지 않는다.
    FText MakeStatText(float FinalValue, float BonusValue)
    {
        return FText::Format(
            NSLOCTEXT("StatScreen", "FinalAndBonus", "{0} (+{1})"),
            MakeStatNumber(FinalValue),
            MakeStatNumber(BonusValue)
        );
    }

    void ApplyProgress(
        UProgressBar* Gauge,
        UTextBlock* PercentText,
        float Percent)
    {
        const float SafePercent = FMath::IsFinite(Percent)
            ? FMath::Clamp(Percent, 0.0f, 100.0f)
            : 0.0f;

        if (Gauge)
        {
            Gauge->SetPercent(SafePercent / 100.0f);
        }

        if (PercentText)
        {
            // 실제 80% 미만인 값을 반올림으로 80% 표시하지 않는다.
            PercentText->SetText(
                FText::Format(
                    NSLOCTEXT("StatScreen", "Percent", "{0}%"),
                    FText::AsNumber(FMath::FloorToInt(SafePercent))
                )
            );
        }
    }
}

// 버튼 이벤트를 한 번 연결한다.
void UStatWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (BTN_ESC)
    {
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this, &UStatWidget::RequestClose);
    }

    if (BTN_Skill_E)
    {
        BTN_Skill_E->OnHovered.AddUniqueDynamic(
            this, &UStatWidget::HandleSkillEHovered);

        BTN_Skill_E->OnUnhovered.AddUniqueDynamic(
            this, &UStatWidget::HandleDescriptionUnhovered);
    }

    if (BTN_Skill_Q)
    {
        BTN_Skill_Q->OnHovered.AddUniqueDynamic(
            this, &UStatWidget::HandleSkillQHovered);

        BTN_Skill_Q->OnUnhovered.AddUniqueDynamic(
            this, &UStatWidget::HandleDescriptionUnhovered);
    }

    if (BTN_Boss)
    {
        BTN_Boss->OnHovered.AddUniqueDynamic(
            this, &UStatWidget::HandleBossHovered);

        BTN_Boss->OnUnhovered.AddUniqueDynamic(
            this, &UStatWidget::HandleDescriptionUnhovered);
    }
}

void UStatWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bScreenConstructed = true;
    bCloseRequested = false;
    RefreshElapsed = 0.0f;

    HideDescriptions();
    RefreshDisplay();
}

void UStatWidget::NativeDestruct()
{
    bScreenConstructed = false;
    HideDescriptions();

    Super::NativeDestruct();
}

void UStatWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!bScreenConstructed)
    {
        return;
    }

    // 창이 열린 동안에만 주기적으로 최신 상태를 확인한다.
    RefreshElapsed += InDeltaTime;

    if (RefreshElapsed >= 0.2f)
    {
        RefreshElapsed = 0.0f;
        RefreshDisplay();
    }
}

// 실제 플레이어의 스탯과 도감, 시스템 클리어 기록을 읽는다.
void UStatWidget::RefreshDisplay()
{
    APawn* PlayerPawn = GetOwningPlayerPawn();

    UStatComponent* Stats = IsValid(PlayerPawn)
        ? PlayerPawn->FindComponentByClass<UStatComponent>()
        : nullptr;

    UPlayerHealthComponent* Health = IsValid(PlayerPawn)
        ? PlayerPawn->FindComponentByClass<UPlayerHealthComponent>()
        : nullptr;

    UA7FieldGuideComponent* FieldGuide = IsValid(PlayerPawn)
        ? PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>()
        : nullptr;

    const FText MissingText = FText::FromString(TEXT("-"));

    if (T_Stat_HP)
    {
        // 현재 남은 HP가 아닌 최종 최대 체력을 표시한다.
        T_Stat_HP->SetText(
            IsValid(Stats) && IsValid(Health)
            ? MakeStatText(
                Health->GetMaxHP(),
                Stats->GetBonusMaxHP())
            : MissingText
        );
    }

    if (T_Stat_Attack)
    {
        // 최종 공격력과 그 안에 포함된 보너스를 표시한다.
        T_Stat_Attack->SetText(
            IsValid(Stats)
            ? MakeStatText(
                Stats->GetAttack(),
                Stats->GetBonusAttack()
            )
            : MissingText
        );
    }

    if (T_Stat_Defense)
    {
        // 최종 방어력과 그 안에 포함된 보너스를 표시한다.
        T_Stat_Defense->SetText(
            IsValid(Stats)
            ? MakeStatText(
                Stats->GetDefense(),
                Stats->GetBonusDefense()
            )
            : MissingText
        );
    }

    const float StageAPercent = IsValid(FieldGuide)
        ? FieldGuide->GetStageCollectionProgress(EA7GuideStage::StageA)
        : 0.0f;

    const float StageBPercent = IsValid(FieldGuide)
        ? FieldGuide->GetStageCollectionProgress(EA7GuideStage::StageB)
        : 0.0f;

    ApplyProgress(
        PB_Stat_GaugeA.Get(),
        T_PercentA.Get(),
        StageAPercent
    );

    ApplyProgress(
        PB_Stat_GaugeB.Get(),
        T_PercentB.Get(),
        StageBPercent
    );

    const UA7GameInstance* Instance =
        Cast<UA7GameInstance>(GetGameInstance());

    // 표시된 퍼센트가 아니라 시스템의 완료 기록을 사용한다.
    bStageACleared =
        IsValid(Instance) && Instance->bStageACleared;

    bStageBCleared =
        IsValid(Instance) && Instance->bStageBCleared;

    const bool bBossUnlocked =
        IsValid(Instance) && Instance->IsBossUnlocked();

    ApplyButtonTexture(
        BTN_Skill_E.Get(),
        bStageACleared
        ? SkillEOnTexture.Get()
        : SkillEGrayTexture.Get()
    );

    ApplyButtonTexture(
        BTN_Skill_Q.Get(),
        bStageBCleared
        ? SkillQOnTexture.Get()
        : SkillQGrayTexture.Get()
    );

    ApplyButtonTexture(
        BTN_Boss.Get(),
        bBossUnlocked
        ? BossOnTexture.Get()
        : BossGrayTexture.Get()
    );

    // 설명창을 보고 있는 동안 완료 상태가 바뀌어도 반영한다.
    if (ActiveDescription == 1 || ActiveDescription == 2)
    {
        ShowSkillDescription(ActiveDescription == 1);
    }
}

// 텍스처만 교체하여 디자이너의 Hover 색상과 여백을 유지한다.
void UStatWidget::ApplyButtonTexture(
    UButton* Button,
    UTexture2D* Texture)
{
    if (!Button)
    {
        return;
    }

    // 미완료 상태에서도 마우스 설명을 볼 수 있어야 한다.
    Button->SetIsEnabled(true);

    if (!IsValid(Texture))
    {
        // 설정 누락 시 디자이너의 이미지를 유지한다.
        return;
    }

    const FButtonStyle& CurrentStyle = Button->GetStyle();

    // 이미 같은 이미지가 적용됐으면 스타일을 다시 설정하지 않는다.
    if (CurrentStyle.Normal.GetResourceObject() == Texture &&
        CurrentStyle.Hovered.GetResourceObject() == Texture &&
        CurrentStyle.Pressed.GetResourceObject() == Texture &&
        CurrentStyle.Disabled.GetResourceObject() == Texture &&
        CurrentStyle.Normal.DrawAs == ESlateBrushDrawType::Image &&
        CurrentStyle.Hovered.DrawAs == ESlateBrushDrawType::Image &&
        CurrentStyle.Pressed.DrawAs == ESlateBrushDrawType::Image &&
        CurrentStyle.Disabled.DrawAs == ESlateBrushDrawType::Image)
    {
        return;
    }

    FButtonStyle NewStyle = CurrentStyle;

    const auto SetTexture = [Texture](FSlateBrush& Brush)
    {
        Brush.SetResourceObject(Texture);
        Brush.DrawAs = ESlateBrushDrawType::Image;
    };

    SetTexture(NewStyle.Normal);
    SetTexture(NewStyle.Hovered);
    SetTexture(NewStyle.Pressed);
    SetTexture(NewStyle.Disabled);

    Button->SetStyle(NewStyle);
}

// 모든 설명창을 숨긴다.
void UStatWidget::HideDescriptions()
{
    ActiveDescription = 0;

    if (CV_Detail_Skill)
    {
        CV_Detail_Skill->SetVisibility(
            ESlateVisibility::Collapsed);
    }

    if (CV_Detail_Boss)
    {
        CV_Detail_Boss->SetVisibility(
            ESlateVisibility::Collapsed);
    }
}

// E 또는 Q 내용으로 공유 설명창을 채운다.
void UStatWidget::ShowSkillDescription(bool bSkillE)
{
    const FStatSkillDescription& Description =
        bSkillE ? SkillEDescription : SkillQDescription;

    const bool bCleared =
        bSkillE ? bStageACleared : bStageBCleared;

    if (CV_Detail_Boss)
    {
        CV_Detail_Boss->SetVisibility(
            ESlateVisibility::Collapsed);
    }

    if (T_Skill_Name)
    {
        T_Skill_Name->SetText(Description.Name);
    }

    if (T_Skill_Contents)
    {
        T_Skill_Contents->SetText(Description.Contents);
    }

    if (T_Skill_DemageNum)
    {
        T_Skill_DemageNum->SetText(Description.ValueLabel);
    }

    if (T_Skill_Before)
    {
        T_Skill_Before->SetText(Description.BeforeValue);
    }

    if (T_Skill_After)
    {
        T_Skill_After->SetText(Description.AfterValue);
    }

    if (T_Skill_Comment)
    {
        T_Skill_Comment->SetText(
            bCleared
            ? Description.ClearedComment
            : Description.LockedComment
        );
    }

    if (IM_Skill_Bot)
    {
        if (IsValid(Description.Background.Get()))
        {
            IM_Skill_Bot->SetBrushFromTexture(
                Description.Background.Get(),
                false
            );

            IM_Skill_Bot->SetVisibility(
                ESlateVisibility::HitTestInvisible);
        }
        else
        {
            // E 배경이 Q 설명에 남는 일을 방지한다.
            IM_Skill_Bot->SetVisibility(
                ESlateVisibility::Hidden);
        }
    }

    if (CV_Detail_Skill)
    {
        // 설명창과 자식들이 마우스 입력을 가로채지 않게 한다.
        CV_Detail_Skill->SetVisibility(
            ESlateVisibility::HitTestInvisible);
    }
}

void UStatWidget::HandleSkillEHovered()
{
    HideDescriptions();
    ActiveDescription = 1;
    RefreshDisplay();
}

void UStatWidget::HandleSkillQHovered()
{
    HideDescriptions();
    ActiveDescription = 2;
    RefreshDisplay();
}

void UStatWidget::HandleBossHovered()
{
    HideDescriptions();
    ActiveDescription = 3;

    if (CV_Detail_Boss)
    {
        CV_Detail_Boss->SetVisibility(
            ESlateVisibility::HitTestInvisible);
    }
}

void UStatWidget::HandleDescriptionUnhovered()
{
    HideDescriptions();
}

FReply UStatWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::V)
    {
        // V를 누른 채 유지해 발생하는 반복 입력은 무시한다.
        if (!InKeyEvent.IsRepeat())
        {
            RequestClose();
        }

        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry,
        InKeyEvent
    );
}

void UStatWidget::RequestClose()
{
    if (!bScreenConstructed || bCloseRequested)
    {
        return;
    }

    bCloseRequested = true;
    HideDescriptions();

    // 화면 제거·입력 복귀는 플레이어 BP가 담당한다.
    OnCloseRequested.Broadcast();
}