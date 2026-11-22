#include "BasicHUDWidget.h"

#include "PotionSlotWidget.h"
#include "GuideInteractionComponent.h"
#include "Components/Image.h"
#include "HealthComponent.h"
#include "Components/ProgressBar.h"
#include "PotionComponent.h"
#include "InteractionComponent.h"
#include "GameFramework/Actor.h"

#include "Components/CanvasPanel.h"
#include "MonsterBossMage.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"



// 포션 칸을 왼쪽부터 순서대로 배열에 등록한다.
void UBasicHUDWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    PotionSlots =
    {
        PotionSlot_01,
        PotionSlot_02,
        PotionSlot_03,
        PotionSlot_04,
        PotionSlot_05,
        PotionSlot_06
    };

    // 최초 데이터를 받기 전에는 포션 칸을 숨긴다.
    for (UPotionSlotWidget* PotionSlot : PotionSlots)
    {
        if (PotionSlot)
        {
            PotionSlot->SetSlotState(false, false);
        }
    }
}

// 게임 시작, 충전, 최대 횟수 변경 시 포션 상태를 갱신한다.
void UBasicHUDWidget::SetPotionState(
    int32 Remaining,
    int32 Capacity
)
{
    // 최대 횟수는 배치된 포션 칸 수를 넘지 않도록 제한한다.
    LastCapacity = FMath::Clamp(Capacity, 0, PotionSlots.Num());

    // 남은 횟수는 획득한 최대 횟수 안으로 제한한다.
    LastRemaining = FMath::Clamp(Remaining, 0, LastCapacity);

    bPotionStateInitialized = true;

    for (int32 Index = 0; Index < PotionSlots.Num(); ++Index)
    {
        UPotionSlotWidget* PotionSlot = PotionSlots[Index];

        if (!PotionSlot)
        {
            continue;
        }

        // 최대 횟수 안의 칸만 표시한다.
        const bool bUnlocked = Index < LastCapacity;

        // 남은 횟수만큼 왼쪽부터 사용 가능한 상태로 표시한다.
        const bool bAvailable = Index < LastRemaining;

        PotionSlot->SetSlotState(bUnlocked, bAvailable);
    }
}

// 사용 성공 후 남은 횟수를 받아 해당 칸의 사용 연출을 재생한다.
void UBasicHUDWidget::NotifyPotionUsed(int32 RemainingAfterUse)
{
    // 최대 횟수를 알 수 없으므로 최초 상태 설정 전에는 처리하지 않는다.
    if (!bPotionStateInitialized)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("Call SetPotionState before NotifyPotionUsed.")
        );

        return;
    }

    RemainingAfterUse = FMath::Clamp(
        RemainingAfterUse,
        0,
        LastCapacity
    );

    // 같은 사용 결과가 중복 전달되면 무시한다.
    if (RemainingAfterUse == LastRemaining)
    {
        return;
    }

    // 한 칸 소모가 아닌 변경은 연출 없이 전달받은 상태로 맞춘다.
    if (RemainingAfterUse != LastRemaining - 1)
    {
        SetPotionState(RemainingAfterUse, LastCapacity);
        return;
    }

    // 사용 후 남은 횟수가 이번에 소진한 칸의 배열 번호가 된다.
    const int32 UsedSlotIndex = RemainingAfterUse;

    LastRemaining = RemainingAfterUse;

    if (PotionSlots.IsValidIndex(UsedSlotIndex))
    {
        UPotionSlotWidget* UsedSlot = PotionSlots[UsedSlotIndex];

        if (UsedSlot)
        {
            UsedSlot->PlayUseFeedback();
        }
    }
}

void UBasicHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();

    // 기본적으로 보스 UI 전체를 숨긴다.
    if (CV_BOSS_HP)
    {
        CV_BOSS_HP->SetVisibility(ESlateVisibility::Collapsed);
    }

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(BossHealthCheckTimer);

        // 보스룸에서만 보스 검색을 실행한다.
        if (UGameplayStatics::GetCurrentLevelName(this, true)
            == TEXT("boss"))
        {
            World->GetTimerManager().SetTimer(
                BossHealthCheckTimer,
                this,
                &UBasicHUDWidget::FindAndConnectBossHealth,
                0.2f,
                true);

            FindAndConnectBossHealth();
        }
    }

    // 도감 상호작용 이벤트를 다시 연결한다.
    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged);
    }

    // 체력 변경 이벤트를 다시 연결한다.
    if (IsValid(HealthComponent))
    {
        HealthComponent->OnHealthChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleHealthChanged);
    }

    // 현재 체력을 표시한다.
    RefreshHealthBar();

    // 포션 이벤트와 현재 보유량을 연결한다.
    SetPotionComponent(PotionComponent.Get());

    // 일반 상호작용 이벤트 연결과 안내 표시를 갱신한다.
    ConnectGeneralInteraction(GeneralInteractionComponent.Get());
}


void UBasicHUDWidget::NativeDestruct()
{
    // 화면에서 제거된 HUD의 이벤트 연결을 해제한다.
    if (IsValid(GuideInteractionComponent))
    {

        // HUD가 제거될 때 보스 검색과 이벤트 연결을 정리한다.
        if (UWorld* World = GetWorld())
        {
            World->GetTimerManager().ClearTimer(BossHealthCheckTimer);
        }

        if (IsValid(BossHealthComponent.Get()))
        {
            BossHealthComponent->OnHealthChanged.RemoveDynamic(
                this,
                &UBasicHUDWidget::HandleBossHealthChanged);
        }

        BossHealthComponent = nullptr;

        GuideInteractionComponent->OnInteractionTargetChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged
        );
    }

    if (IsValid(HealthComponent))
    {
        HealthComponent->OnHealthChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleHealthChanged
        );
    }

    // 화면에서 제거된 HUD의 포션 이벤트 연결을 해제한다.
    if (IsValid(PotionComponent))
    {
        PotionComponent->OnPotionStateChanged.RemoveDynamic(
            this, &UBasicHUDWidget::SetPotionState);

        PotionComponent->OnPotionUsed.RemoveDynamic(
            this, &UBasicHUDWidget::NotifyPotionUsed);
    }
    
    if (IsValid(GeneralInteractionComponent))
    {
        GeneralInteractionComponent->OnFocusChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleGeneralInteractionFocusChanged);
    }
    Super::NativeDestruct();
}


void UBasicHUDWidget::SetGuideInteractionComponent(
    UGuideInteractionComponent* NewComponent)
{
    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged);
    }

    GuideInteractionComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(GuideInteractionComponent))
    {
        GuideInteractionComponent->OnInteractionTargetChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleInteractionTargetChanged);
    }

    // 같은 캐릭터의 일반 상호작용 컴포넌트도 연결한다.
    AActor* Player = IsValid(GuideInteractionComponent)
        ? GuideInteractionComponent->GetOwner()
        : nullptr;

    ConnectGeneralInteraction(
        IsValid(Player)
        ? Player->FindComponentByClass<UInteractionComponent>()
        : nullptr);
}

void UBasicHUDWidget::HandleInteractionTargetChanged(
    AA7GuideInteractable* NewTarget)
{
    // 이벤트로 전달된 대상 대신 컴포넌트의 현재 상태를 기준으로 갱신한다.
    RefreshInteractionPrompt();
}

void UBasicHUDWidget::RefreshInteractionPrompt()
{
    if (!IsValid(IM_Interaction))
    {
        return;
    }

    // 기존 도감 조사 안내.
    const bool bGuideAvailable =
        IsValid(GuideInteractionComponent)
        && GuideInteractionComponent->CanInteract();

    // 상자 등 일반 상호작용 안내.
    bool bGeneralAvailable = false;

    if (IsValid(GeneralInteractionComponent))
    {
        AActor* Target =
            GeneralInteractionComponent->GetFocusedActor();

        bGeneralAvailable =
            IsValid(Target)
            && GeneralInteractionComponent->IsInteractable(Target);
    }

    IM_Interaction->SetVisibility(
        (bGuideAvailable || bGeneralAvailable)
        ? ESlateVisibility::HitTestInvisible
        : ESlateVisibility::Collapsed);
}

void UBasicHUDWidget::SetHealthComponent(UHealthComponent* NewComponent)
{
    // 이전 캐릭터의 체력 이벤트 연결을 해제한다.
    if (IsValid(HealthComponent))
    {
        HealthComponent->OnHealthChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleHealthChanged
        );
    }

    HealthComponent = IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(HealthComponent))
    {
        HealthComponent->OnHealthChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleHealthChanged
        );
    }

    // 연결하기 전에 변경된 체력도 즉시 반영한다.
    RefreshHealthBar();
}

void UBasicHUDWidget::HandleHealthChanged(
    float CurrentHP,
    float MaxHP,
    float Delta)
{
    RefreshHealthBar();
}

void UBasicHUDWidget::RefreshHealthBar()
{
    if (!IsValid(PB_PlayerHP))
    {
        return;
    }

    // 체력 컴포넌트가 없으면 빈 체력바로 표시한다.
    const float HPRatio = IsValid(HealthComponent)
        ? HealthComponent->GetHPRatio()
        : 0.0f;

    PB_PlayerHP->SetPercent(FMath::Clamp(HPRatio, 0.0f, 1.0f));
}

void UBasicHUDWidget::SetPotionComponent(UPotionComponent* NewComponent)
{
    if (IsValid(PotionComponent))
    {
        PotionComponent->OnPotionStateChanged.RemoveDynamic(
            this, &UBasicHUDWidget::SetPotionState);

        PotionComponent->OnPotionUsed.RemoveDynamic(
            this, &UBasicHUDWidget::NotifyPotionUsed);
    }

    PotionComponent = IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(PotionComponent))
    {
        PotionComponent->OnPotionStateChanged.AddUniqueDynamic(
            this, &UBasicHUDWidget::SetPotionState);

        PotionComponent->OnPotionUsed.AddUniqueDynamic(
            this, &UBasicHUDWidget::NotifyPotionUsed);

        SetPotionState(
            PotionComponent->GetRemaining(),
            PotionComponent->GetCapacity());
    }
    else
    {
        SetPotionState(0, 0);
    }
}

void UBasicHUDWidget::ConnectGeneralInteraction(
    UInteractionComponent* NewComponent)
{
    // 이전 이벤트 연결을 해제한다.
    if (IsValid(GeneralInteractionComponent))
    {
        GeneralInteractionComponent->OnFocusChanged.RemoveDynamic(
            this,
            &UBasicHUDWidget::HandleGeneralInteractionFocusChanged);
    }

    GeneralInteractionComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(GeneralInteractionComponent))
    {
        GeneralInteractionComponent->OnFocusChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleGeneralInteractionFocusChanged);
    }

    RefreshInteractionPrompt();
}

void UBasicHUDWidget::HandleGeneralInteractionFocusChanged(
    AActor* NewTarget,
    const FText& Prompt)
{
    RefreshInteractionPrompt();
}

void UBasicHUDWidget::FindAndConnectBossHealth()
{
    UWorld* World = GetWorld();

    if (!IsValid(World))
    {
        return;
    }

    // 보스룸 밖에서는 배경을 포함한 전체 UI를 숨긴다.
    if (UGameplayStatics::GetCurrentLevelName(this, true)
        != TEXT("boss"))
    {
        if (CV_BOSS_HP)
        {
            CV_BOSS_HP->SetVisibility(ESlateVisibility::Collapsed);
        }
        return;
    }

    // 이미 연결한 보스가 유효하면 현재 상태만 반영한다.
    if (IsValid(BossHealthComponent.Get()))
    {
        RefreshBossHealthBar();
        return;
    }

    // 보스가 없거나 아직 생성되지 않았다면 숨긴다.
    if (CV_BOSS_HP)
    {
        CV_BOSS_HP->SetVisibility(ESlateVisibility::Collapsed);
    }

    // MonsterBossMage와 그 자식 Blueprint를 검색한다.
    for (TActorIterator<AMonsterBossMage> It(World); It; ++It)
    {
        AMonsterBossMage* Boss = *It;

        if (!IsValid(Boss) ||
            Boss->IsActorBeingDestroyed() ||
            !Boss->HasActorBegunPlay())
        {
            continue;
        }

        UHealthComponent* BossHealth =
            Boss->FindComponentByClass<UHealthComponent>();

        if (!IsValid(BossHealth) || BossHealth->IsDead())
        {
            continue;
        }

        BossHealthComponent = BossHealth;

        // 피해·회복 시 실제 체력으로 게이지를 갱신한다.
        BossHealthComponent->OnHealthChanged.AddUniqueDynamic(
            this,
            &UBasicHUDWidget::HandleBossHealthChanged);

        RefreshBossHealthBar();

        UE_LOG(
            LogTemp,
            Log,
            TEXT("[BossHUD] Connected: %s"),
            *Boss->GetName());

        break;
    }
}

void UBasicHUDWidget::HandleBossHealthChanged(
    float CurrentHP,
    float MaxHP,
    float Delta)
{
    RefreshBossHealthBar();
}

void UBasicHUDWidget::RefreshBossHealthBar()
{
    const bool bShowBossHealth =
        UGameplayStatics::GetCurrentLevelName(this, true)
        == TEXT("boss") &&
        IsValid(BossHealthComponent.Get()) &&
        !BossHealthComponent->IsDead();

    if (PB_BOSS_HP_Purple)
    {
        const float Ratio = IsValid(BossHealthComponent.Get())
            ? BossHealthComponent->GetHPRatio()
            : 0.0f;

        PB_BOSS_HP_Purple->SetPercent(
            FMath::Clamp(Ratio, 0.0f, 1.0f));
    }

    if (CV_BOSS_HP)
    {
        // 표시 중에도 체력바가 마우스 입력을 가로채지 않도록 한다.
        CV_BOSS_HP->SetVisibility(
            bShowBossHealth
            ? ESlateVisibility::HitTestInvisible
            : ESlateVisibility::Collapsed);
    }
}