#include "SkillSlotWidget.h"

#include "CombatComponent.h"

#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"

void USkillSlotWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 이미지가 아래에서 위로 드러나도록 설정한다.
    if (PB_Skill_Q_Cooldown)
    {
        PB_Skill_Q_Cooldown->SetIsMarquee(false);
        PB_Skill_Q_Cooldown->SetBarFillType(
            EProgressBarFillType::BottomToTop
        );
        PB_Skill_Q_Cooldown->SetBarFillStyle(
            EProgressBarFillStyle::Mask
        );
    }

    if (PB_Skill_E_Cooldown)
    {
        PB_Skill_E_Cooldown->SetIsMarquee(false);
        PB_Skill_E_Cooldown->SetBarFillType(
            EProgressBarFillType::BottomToTop
        );
        PB_Skill_E_Cooldown->SetBarFillStyle(
            EProgressBarFillStyle::Mask
        );
    }

    // 위젯을 처음 표시할 때도 현재 쿨타임을 즉시 반영한다.
    RefreshCooldowns();

    if (UWorld* World = GetWorld())
    {
        // 위젯이 다시 추가돼도 확인 타이머가 중복되지 않게 한다.
        World->GetTimerManager().ClearTimer(
            CooldownRefreshTimerHandle
        );

        // UI에서 쿨타임을 별도로 계산하지 않는다.
        // 약 0.03초마다 전투 시스템의 실제 값을 읽는다.
        World->GetTimerManager().SetTimer(
            CooldownRefreshTimerHandle,
            this,
            &USkillSlotWidget::RefreshCooldowns,
            0.03f,
            true
        );
    }
}

void USkillSlotWidget::NativeDestruct()
{
    // HUD가 제거되거나 맵이 바뀌면 갱신 타이머를 정리한다.
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(
            CooldownRefreshTimerHandle
        );
    }

    Super::NativeDestruct();
}

void USkillSlotWidget::RefreshCooldowns()
{
    // 매번 현재 Pawn을 조회하므로 캐릭터가 교체돼도 다시 연결된다.
    APawn* PlayerPawn = GetOwningPlayerPawn();

    UCombatComponent* Combat = IsValid(PlayerPawn)
        ? PlayerPawn->FindComponentByClass<UCombatComponent>()
        : nullptr;

    UpdateSkillDisplay(
        Combat,
        EAttackType::Skill1,
        PB_Skill_Q_Cooldown.Get(),
        T_Skill_Q_Num.Get()
    );

    UpdateSkillDisplay(
        Combat,
        EAttackType::Skill2,
        PB_Skill_E_Cooldown.Get(),
        T_Skill_E_Num.Get()
    );
}

void USkillSlotWidget::UpdateSkillDisplay(
    UCombatComponent* Combat,
    EAttackType SkillType,
    UProgressBar* ProgressBar,
    UTextBlock* RemainingText)
{
    if (!IsValid(ProgressBar) || !IsValid(RemainingText))
    {
        return;
    }

    // 플레이어가 아직 준비되지 않았다면 숫자는 숨긴다.
    // 타이머에서 다시 조회하므로 나중에 자동으로 연결된다.
    if (!IsValid(Combat))
    {
        ProgressBar->SetPercent(0.0f);
        RemainingText->SetVisibility(
            ESlateVisibility::Hidden
        );

        return;
    }

    const float Remaining = FMath::Max(
        Combat->GetCooldownRemaining(SkillType),
        0.0f
    );

    // 전투 시스템의 비율은 남은 쿨타임 기준이다.
    // 사용 직후 1 → 준비 완료 0이므로 반대로 바꿔서 표시한다.
    const float FillPercent = FMath::Clamp(
        1.0f - Combat->GetCooldownRatio(SkillType),
        0.0f,
        1.0f
    );

    ProgressBar->SetPercent(FillPercent);

    if (Remaining <= 0.0f)
    {
        // 쿨타임 완료: 아이콘을 모두 채우고 숫자를 숨긴다.
        ProgressBar->SetPercent(1.0f);

        RemainingText->SetVisibility(
            ESlateVisibility::Hidden
        );

        return;
    }

    // 남은 시간을 소수점 한 자리로 표시한다.
    // 남은 시간이 조금이라도 있으면 0.0으로 보이지 않게 올림한다.
    const float DisplaySeconds =
        FMath::CeilToInt(Remaining * 10.0f) / 10.0f;

    RemainingText->SetText(
        FText::FromString(
            FString::Printf(TEXT("%.1f"), DisplaySeconds)
        )
    );

    // 숫자는 표시하되 마우스 입력을 가로채지 않는다.
    RemainingText->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );
}