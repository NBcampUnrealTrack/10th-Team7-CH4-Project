#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CombatTypes.h"
#include "TimerManager.h"
#include "SkillSlotWidget.generated.h"

class UCombatComponent;
class UProgressBar;
class UTextBlock;

UCLASS()
class PROJECT7_API USkillSlotWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // Q 스킬의 선명한 아이콘을 아래에서 위로 채운다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Skill_Q_Cooldown;

    // E 스킬의 선명한 아이콘을 아래에서 위로 채운다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UProgressBar> PB_Skill_E_Cooldown;

    // 쿨타임 중에만 표시할 남은 시간.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_Q_Num;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Skill_E_Num;

private:
    // 실제 전투 시스템의 현재 쿨타임을 화면에 반영한다.
    void RefreshCooldowns();

    // 스킬 하나의 진행률과 남은 시간을 갱신한다.
    void UpdateSkillDisplay(
        UCombatComponent* Combat,
        EAttackType SkillType,
        UProgressBar* ProgressBar,
        UTextBlock* RemainingText
    );

    FTimerHandle CooldownRefreshTimerHandle;
};