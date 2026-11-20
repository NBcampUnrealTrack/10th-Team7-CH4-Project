#include "CodexWidget.h"

#include "A7ExplorationComponent.h"
#include "A7GameMode.h"
#include "A7GuideInteractable.h"
#include "CodexDetailWidget.h"
#include "CodexEntrySlotWidget.h"

#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"

#include "Engine/Texture2D.h"
#include "Styling/SlateTypes.h"

// 버튼 이벤트는 위젯 초기화 시 한 번 연결한다.
void UCodexWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    SetIsFocusable(true);

    if (UI_CodexDetail)
    {
        UI_CodexDetail->OnGuideRequested.AddUniqueDynamic(
            this, &UCodexWidget::HandleGuideRequested);
    }

    if (BTN_ESC)
    {
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::RequestClose);
    }

    if (BTN_StageA)
    {
        BTN_StageA->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleStageAClicked);
    }

    if (BTN_StageB)
    {
        BTN_StageB->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleStageBClicked);
    }

    if (BTN_CategoryAll)
    {
        BTN_CategoryAll->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleCategoryAllClicked);
    }

    if (BTN_CategoryObject)
    {
        BTN_CategoryObject->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleCategoryObjectClicked);
    }

    if (BTN_CategoryCollectible)
    {
        BTN_CategoryCollectible->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleCategoryCollectibleClicked);
    }

    if (BTN_CategoryMonster)
    {
        BTN_CategoryMonster->OnClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleCategoryMonsterClicked);
    }
}

void UCodexWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bScreenConstructed = true;
    bCloseRequested = false;
    RefreshElapsed = 0.0f;

    SelectedEntryID = NAME_None;
    SelectedCategory = ECodexCategoryFilter::All;
    SelectedStage = EA7GuideStage::StageA;

    // 일반 열기는 현재 플레이 중인 스테이지를 기본으로 한다.
    if (UWorld* World = GetWorld())
    {
        const AA7GameMode* GameMode =
            Cast<AA7GameMode>(World->GetAuthGameMode());

        if (GameMode &&
            GameMode->CurrentStage == EA7StageType::StageB)
        {
            SelectedStage = EA7GuideStage::StageB;
        }
    }

    if (!PendingOpenEntryID.IsNone())
    {
        // 최초 수집으로 자동 열릴 때는 수집한 항목을 우선한다.
        SelectedEntryID = PendingOpenEntryID;
    }
    else if (APawn* Pawn = GetOwningPlayerPawn())
    {
        UA7ExplorationComponent* Exploration =
            Pawn->FindComponentByClass<UA7ExplorationComponent>();

        if (IsValid(Exploration))
        {
            Exploration->CheckExplorationCompletion();

            if (Exploration->IsExploring())
            {
                SelectedEntryID = Exploration->GetCurrentTargetID();
            }
        }
    }

    PendingOpenEntryID = NAME_None;

    // 자동 열기·추적 대상의 스테이지와 전체 필터로 맞춘다.
    PrepareFilterForEntry(SelectedEntryID);

    BindGuideEvents();
    RebuildEntryList();
    ScrollToSelectedEntry();
}

void UCodexWidget::NativeDestruct()
{
    bScreenConstructed = false;
    UnbindGuideEvents();

    Super::NativeDestruct();
}

void UCodexWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    if (!bScreenConstructed)
    {
        return;
    }

    // 목록을 재생성하지 않고 발견·선택·추적·거리만 갱신한다.
    RefreshElapsed += InDeltaTime;

    if (RefreshElapsed >= 0.2f)
    {
        RefreshElapsed = 0.0f;
        RefreshEntry();
    }
}

void UCodexWidget::BindGuideEvents()
{
    if (bScreenConstructed && IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.AddUniqueDynamic(
            this, &UCodexWidget::HandleGuideEntryRegistered);
    }
}

void UCodexWidget::UnbindGuideEvents()
{
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this, &UCodexWidget::HandleGuideEntryRegistered);
    }
}

void UCodexWidget::SetFieldGuideComponent(
    UA7FieldGuideComponent* NewComponent)
{
    UnbindGuideEvents();

    FieldGuideComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    BindGuideEvents();

    if (bScreenConstructed)
    {
        PrepareFilterForEntry(SelectedEntryID);
        RebuildEntryList();
    }
}

// Stage가 지정되지 않은 기존 테스트 항목은 숲속 길에 표시한다.
EA7GuideStage UCodexWidget::GetDisplayStage(
    EA7GuideStage EntryStage) const
{
    return EntryStage == EA7GuideStage::None
        ? EA7GuideStage::StageA
        : EntryStage;
}

// 선택한 스테이지와 종류에 해당하는 항목만 통과시킨다.
bool UCodexWidget::MatchesCurrentFilter(
    const FA7GuideEntry& Entry) const
{
    if (GetDisplayStage(Entry.Stage) != SelectedStage)
    {
        return false;
    }

    switch (SelectedCategory)
    {
    case ECodexCategoryFilter::All:
        return true;

    case ECodexCategoryFilter::Interactive:
        return Entry.Category == EA7GuideCategory::Interactive;

    case ECodexCategoryFilter::Collectible:
        return Entry.Category == EA7GuideCategory::Collectible;

    case ECodexCategoryFilter::Monster:
        return Entry.Category == EA7GuideCategory::Monster;

    default:
        return false;
    }
}

// 특정 항목을 선택해 열 때 해당 항목이 목록에 나타나도록 한다.
void UCodexWidget::PrepareFilterForEntry(FName EntryID)
{
    if (!IsValid(FieldGuideComponent) || EntryID.IsNone())
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (FieldGuideComponent->GetGuideEntry(EntryID, EntryData))
    {
        SelectedStage = GetDisplayStage(EntryData.Stage);
        SelectedCategory = ECodexCategoryFilter::All;
    }
}

void UCodexWidget::RebuildEntryList()
{
    if (!bScreenConstructed || !UG_Entries)
    {
        return;
    }

    RefreshFilterButtons();

    // 기존 슬롯의 클릭 이벤트부터 정리한다.
    for (const auto& Pair : EntrySlots)
    {
        if (IsValid(Pair.Value.Get()))
        {
            Pair.Value->OnEntryClicked.RemoveDynamic(
                this, &UCodexWidget::HandleEntryClicked);
        }
    }

    UG_Entries->ClearChildren();
    EntrySlots.Empty();

    if (SB_Entries)
    {
        SB_Entries->ScrollToStart();
    }

    if (UI_CodexDetail)
    {
        // 상단 스테이지 정보는 빈 목록에서도 표시한다.
        UI_CodexDetail->SetVisibility(
            ESlateVisibility::SelfHitTestInvisible
        );

        const float ProgressPercent = IsValid(FieldGuideComponent)
            ? FieldGuideComponent->GetStageCollectionProgress(SelectedStage)
            : 0.0f;

        UI_CodexDetail->SetStageProgress(
            SelectedStage,
            ProgressPercent
        );

        // 목록을 다시 만드는 동안 항목 상세 영역만 숨긴다.
        UI_CodexDetail->SetHasEntryContent(false);
    }

    if (!IsValid(FieldGuideComponent) ||
        !EntrySlotClass ||
        !GetOwningPlayer())
    {
        return;
    }

    // 기존 슬롯 크기와 간격을 유지한다.
    UG_Entries->SetSlotPadding(FMargin(4.0f, 0.0f, 4.0f, 0.0f));

    const int32 SafeColumnCount = FMath::Max(1, ColumnCount);
    int32 DisplayIndex = 0;
    FName FirstEntryID = NAME_None;

    // 필터를 통과한 항목을 DA 배열 순서대로 배치한다.
    for (const FA7GuideEntry& Entry :
        FieldGuideComponent->GuideEntries)
    {
        if (Entry.EntryID.IsNone() ||
            EntrySlots.Contains(Entry.EntryID) ||
            !MatchesCurrentFilter(Entry))
        {
            continue;
        }

        UCodexEntrySlotWidget* EntryWidget =
            CreateWidget<UCodexEntrySlotWidget>(
                GetOwningPlayer(), EntrySlotClass);

        if (!EntryWidget)
        {
            continue;
        }

        USizeBox* SizeBox = NewObject<USizeBox>(this);
        SizeBox->SetWidthOverride(125.0f);
        SizeBox->SetHeightOverride(150.0f);
        SizeBox->AddChild(EntryWidget);

        UUniformGridSlot* GridSlot =
            UG_Entries->AddChildToUniformGrid(
                SizeBox,
                DisplayIndex / SafeColumnCount,
                DisplayIndex % SafeColumnCount);

        if (GridSlot)
        {
            GridSlot->SetHorizontalAlignment(HAlign_Center);
            GridSlot->SetVerticalAlignment(VAlign_Top);
        }

        EntryWidget->SetupEntry(
            Entry.EntryID,
            Entry.Category,
            Entry.CollectedIcon.Get(),
            Entry.CollectedSelectedIcon.Get());

        EntryWidget->OnEntryClicked.AddUniqueDynamic(
            this, &UCodexWidget::HandleEntryClicked);

        EntrySlots.Add(Entry.EntryID, EntryWidget);

        if (FirstEntryID.IsNone())
        {
            FirstEntryID = Entry.EntryID;
        }

        ++DisplayIndex;
    }

    // 이전 선택이 필터에 가려졌으면 새 목록의 첫 항목을 선택한다.
    // 목록이 비었다면 NAME_None이 되어 상세 화면을 숨긴다.
    if (!EntrySlots.Contains(SelectedEntryID))
    {
        SelectedEntryID = FirstEntryID;
    }

    RefreshEntry();
}

void UCodexWidget::ChangeStage(EA7GuideStage NewStage)
{
    if (SelectedStage == NewStage)
    {
        return;
    }

    SelectedStage = NewStage;

    // 종류 필터와 실제 추적 상태는 유지한다.
    RebuildEntryList();
}

void UCodexWidget::ChangeCategory(
    ECodexCategoryFilter NewCategory)
{
    if (SelectedCategory == NewCategory)
    {
        return;
    }

    SelectedCategory = NewCategory;
    RebuildEntryList();
}

void UCodexWidget::HandleStageAClicked()
{
    ChangeStage(EA7GuideStage::StageA);
}

void UCodexWidget::HandleStageBClicked()
{
    ChangeStage(EA7GuideStage::StageB);
}

void UCodexWidget::HandleCategoryAllClicked()
{
    ChangeCategory(ECodexCategoryFilter::All);
}

void UCodexWidget::HandleCategoryObjectClicked()
{
    ChangeCategory(ECodexCategoryFilter::Interactive);
}

void UCodexWidget::HandleCategoryCollectibleClicked()
{
    ChangeCategory(ECodexCategoryFilter::Collectible);
}

void UCodexWidget::HandleCategoryMonsterClicked()
{
    ChangeCategory(ECodexCategoryFilter::Monster);
}

// 선택 상태에 맞춰 버튼 이미지를 교체한다.
// 선택 여부에 따른 투명도·색상 변화는 사용하지 않는다.
void UCodexWidget::RefreshFilterButtons()
{
    const auto ApplyButtonImage =
        [](UButton* Button,
            bool bSelected,
            UTexture2D* NormalTexture,
            UTexture2D* SelectedTexture)
    {
        if (!Button)
        {
            return;
        }

        // 이전 코드에서 적용한 반투명 상태를 해제한다.
        Button->SetRenderOpacity(1.0f);
        Button->SetBackgroundColor(FLinearColor::White);
        Button->SetColorAndOpacity(FLinearColor::White);

        UTexture2D* DesiredTexture = bSelected
            ? SelectedTexture
            : NormalTexture;

        // 이미지가 지정되지 않았다면 기존 버튼 스타일을 유지한다.
        if (!IsValid(DesiredTexture))
        {
            return;
        }

        // 기존 버튼의 여백과 사운드 등은 유지한다.
        FButtonStyle ButtonStyle = Button->GetStyle();

        const auto UpdateBrush =
            [DesiredTexture](FSlateBrush& Brush)
        {
            Brush.SetResourceObject(DesiredTexture);
            Brush.DrawAs = ESlateBrushDrawType::Image;

            // 원본 이미지 색상을 그대로 사용한다.
            Brush.TintColor =
                FSlateColor(FLinearColor::White);
        };

        // 마우스를 올리거나 누를 때도 현재 선택 이미지를 유지한다.
        UpdateBrush(ButtonStyle.Normal);
        UpdateBrush(ButtonStyle.Hovered);
        UpdateBrush(ButtonStyle.Pressed);
        UpdateBrush(ButtonStyle.Disabled);

        Button->SetStyle(ButtonStyle);
    };

    // 스테이지 선택 이미지.
    ApplyButtonImage(
        BTN_StageA.Get(),
        SelectedStage == EA7GuideStage::StageA,
        StageANormalTexture.Get(),
        StageASelectedTexture.Get()
    );

    ApplyButtonImage(
        BTN_StageB.Get(),
        SelectedStage == EA7GuideStage::StageB,
        StageBNormalTexture.Get(),
        StageBSelectedTexture.Get()
    );

    // 전체 카테고리 선택 이미지.
    ApplyButtonImage(
        BTN_CategoryAll.Get(),
        SelectedCategory == ECodexCategoryFilter::All,
        AllNormalTexture.Get(),
        AllSelectedTexture.Get()
    );

    // 오브젝트 카테고리 선택 이미지.
    ApplyButtonImage(
        BTN_CategoryObject.Get(),
        SelectedCategory == ECodexCategoryFilter::Interactive,
        ObjectNormalTexture.Get(),
        ObjectSelectedTexture.Get()
    );

    // 수집품 카테고리 선택 이미지.
    ApplyButtonImage(
        BTN_CategoryCollectible.Get(),
        SelectedCategory == ECodexCategoryFilter::Collectible,
        CollectibleNormalTexture.Get(),
        CollectibleSelectedTexture.Get()
    );

    // 몬스터 카테고리 선택 이미지.
    ApplyButtonImage(
        BTN_CategoryMonster.Get(),
        SelectedCategory == ECodexCategoryFilter::Monster,
        MonsterNormalTexture.Get(),
        MonsterSelectedTexture.Get()
    );
}
// 선택된 항목이 스크롤 영역 안에 보이도록 이동한다.
void UCodexWidget::ScrollToSelectedEntry()
{
    if (!SB_Entries)
    {
        return;
    }

    const TObjectPtr<UCodexEntrySlotWidget>* EntrySlotPtr =
        EntrySlots.Find(SelectedEntryID);

    if (EntrySlotPtr && IsValid(EntrySlotPtr->Get()))
    {
        // 레이아웃이 계산된 뒤 대상 슬롯이 보이도록 이동한다.
        SB_Entries->ScrollWidgetIntoView(
            EntrySlotPtr->Get(),
            false
        );
    }
}

void UCodexWidget::HandleEntryClicked(FName EntryID)
{
    if (!EntrySlots.Contains(EntryID))
    {
        return;
    }

    SelectedEntryID = EntryID;

    // 선택만 변경하고 추적 대상은 유지한다.
    RefreshEntry();
}

// 현재 목록 상태, 스테이지 수집률, 선택 항목을 갱신한다.
void UCodexWidget::RefreshEntry()
{
    if (!bScreenConstructed)
    {
        return;
    }

    // 선택한 스테이지 전체의 수집률을 사용한다.
    // 종류 필터나 선택한 개별 항목에는 영향을 받지 않는다.
    if (UI_CodexDetail)
    {
        UI_CodexDetail->SetVisibility(
            ESlateVisibility::SelfHitTestInvisible
        );

        const float ProgressPercent = IsValid(FieldGuideComponent)
            ? FieldGuideComponent->GetStageCollectionProgress(SelectedStage)
            : 0.0f;

        UI_CodexDetail->SetStageProgress(
            SelectedStage,
            ProgressPercent
        );
    }

    if (!IsValid(FieldGuideComponent))
    {
        if (UI_CodexDetail)
        {
            UI_CodexDetail->SetHasEntryContent(false);
        }

        return;
    }

    UA7ExplorationComponent* Exploration = nullptr;

    if (APawn* Pawn = GetOwningPlayerPawn())
    {
        Exploration =
            Pawn->FindComponentByClass<UA7ExplorationComponent>();
    }

    const FName TrackingID =
        IsValid(Exploration) && Exploration->IsExploring()
        ? Exploration->GetCurrentTargetID()
        : NAME_None;

    // 목록의 발견·선택·추적 상태를 갱신한다.
    for (const auto& Pair : EntrySlots)
    {
        if (!IsValid(Pair.Value.Get()))
        {
            continue;
        }

        Pair.Value->SetEntryState(
            FieldGuideComponent->IsEntryRegistered(Pair.Key),
            Pair.Key == SelectedEntryID,
            !TrackingID.IsNone() && Pair.Key == TrackingID
        );
    }

    RefreshEntryDistances();

    if (!UI_CodexDetail)
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!EntrySlots.Contains(SelectedEntryID) ||
        !FieldGuideComponent->GetGuideEntry(
            SelectedEntryID,
            EntryData))
    {
        // 목록이 비어도 상단 제목과 게이지는 유지한다.
        UI_CodexDetail->SetHasEntryContent(false);
        return;
    }

    const bool bCollected =
        FieldGuideComponent->IsEntryRegistered(SelectedEntryID);

    UI_CodexDetail->SetEntryContent(
        EntryData,
        bCollected
    );

    const bool bSelectedTracking =
        EntryData.Category == EA7GuideCategory::Interactive &&
        !bCollected &&
        !TrackingID.IsNone() &&
        SelectedEntryID == TrackingID;

    UI_CodexDetail->SetSelectedEntryTracking(
        bSelectedTracking
    );

    UI_CodexDetail->SetHasEntryContent(true);
}

void UCodexWidget::HandleGuideEntryRegistered(FName EntryID)
{
    if (APawn* Pawn = GetOwningPlayerPawn())
    {
        UA7ExplorationComponent* Exploration =
            Pawn->FindComponentByClass<UA7ExplorationComponent>();

        if (IsValid(Exploration) &&
            Exploration->IsExploring() &&
            Exploration->GetCurrentTargetID() == EntryID)
        {
            Exploration->StopExploration();
        }
    }

    RefreshEntry();
}

// C 키를 다시 누르면 도감을 닫는다.
FReply UCodexWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::C)
    {
        if (!InKeyEvent.IsRepeat())
        {
            RequestClose();
        }

        return FReply::Handled();
    }

    return Super::NativeOnPreviewKeyDown(
        InGeometry, InKeyEvent);
}

// 추적 시작에 성공하면 닫고, 추적 중지는 화면을 유지한다.
void UCodexWidget::HandleGuideRequested()
{
    if (!IsValid(FieldGuideComponent))
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!FieldGuideComponent->GetGuideEntry(
        SelectedEntryID, EntryData))
    {
        return;
    }

    if (EntryData.Category != EA7GuideCategory::Interactive ||
        FieldGuideComponent->IsEntryRegistered(SelectedEntryID))
    {
        RefreshEntry();
        return;
    }

    APawn* Pawn = GetOwningPlayerPawn();

    if (!IsValid(Pawn))
    {
        return;
    }

    UA7ExplorationComponent* Exploration =
        Pawn->FindComponentByClass<UA7ExplorationComponent>();

    if (!IsValid(Exploration))
    {
        Exploration = NewObject<UA7ExplorationComponent>(Pawn);

        if (!Exploration)
        {
            return;
        }

        Pawn->AddInstanceComponent(Exploration);
        Exploration->SetFieldGuideComponent(FieldGuideComponent);
        Exploration->RegisterComponent();
    }

    Exploration->SetFieldGuideComponent(FieldGuideComponent);

    const bool bAlreadyTrackingSelected =
        Exploration->IsExploring() &&
        Exploration->GetCurrentTargetID() == SelectedEntryID;

    if (bAlreadyTrackingSelected)
    {
        Exploration->StopExploration();
        RefreshEntry();
        return;
    }

    const bool bStarted =
        Exploration->StartExplorationByID(SelectedEntryID);

    const bool bTrackingStarted =
        bStarted &&
        Exploration->IsExploring() &&
        Exploration->GetCurrentTargetID() == SelectedEntryID;

    RefreshEntry();

    if (bTrackingStarted)
    {
        RequestClose();
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Codex] Unable to track entry: %s"),
            *SelectedEntryID.ToString());
    }
}

// 현재 레벨의 미발견 오브젝트까지 직선거리를 계산한다.
void UCodexWidget::RefreshEntryDistances()
{
    UWorld* World = GetWorld();
    APawn* Pawn = GetOwningPlayerPawn();

    if (!World || !IsValid(Pawn) || !IsValid(FieldGuideComponent))
    {
        for (const auto& Pair : EntrySlots)
        {
            if (IsValid(Pair.Value.Get()))
            {
                Pair.Value->SetEntryDistance(false, -1.0f);
            }
        }
        return;
    }

    // 목록에서 선택한 스테이지가 아닌 실제 플레이 스테이지.
    EA7GuideStage CurrentGuideStage = EA7GuideStage::None;

    const AA7GameMode* GameMode =
        Cast<AA7GameMode>(World->GetAuthGameMode());

    if (GameMode)
    {
        switch (GameMode->CurrentStage)
        {
        case EA7StageType::StageA:
            CurrentGuideStage = EA7GuideStage::StageA;
            break;

        case EA7StageType::StageB:
            CurrentGuideStage = EA7GuideStage::StageB;
            break;

        default:
            break;
        }
    }

    TMap<FName, bool> SameStageByID;
    TSet<FName> SearchEntryIDs;

    for (const auto& Pair : EntrySlots)
    {
        FA7GuideEntry EntryData;

        if (!FieldGuideComponent->GetGuideEntry(Pair.Key, EntryData))
        {
            continue;
        }

        // None은 기존 테스트 동작대로 현재 월드에서 검색한다.
        const bool bSameStage =
            EntryData.Stage == EA7GuideStage::None ||
            (
                CurrentGuideStage != EA7GuideStage::None &&
                EntryData.Stage == CurrentGuideStage
                );

        SameStageByID.Add(Pair.Key, bSameStage);

        const bool bCanShowDistance =
            EntryData.Category == EA7GuideCategory::Interactive &&
            !FieldGuideComponent->IsEntryRegistered(Pair.Key);

        if (bSameStage && bCanShowDistance)
        {
            SearchEntryIDs.Add(Pair.Key);
        }
    }

    TMap<FName, float> NearestDistanceSquaredByID;
    const FVector PlayerLocation = Pawn->GetActorLocation();

    if (SearchEntryIDs.Num() > 0)
    {
        for (TActorIterator<AA7GuideInteractable> It(World); It; ++It)
        {
            AA7GuideInteractable* Candidate = *It;

            if (!IsValid(Candidate) ||
                !Candidate->CanInvestigate() ||
                !SearchEntryIDs.Contains(Candidate->EntryID))
            {
                continue;
            }

            const float DistanceSquared = FVector::DistSquared(
                PlayerLocation, Candidate->GetActorLocation());

            if (!FMath::IsFinite(DistanceSquared))
            {
                continue;
            }

            float* ExistingDistance =
                NearestDistanceSquaredByID.Find(Candidate->EntryID);

            if (!ExistingDistance)
            {
                NearestDistanceSquaredByID.Add(
                    Candidate->EntryID, DistanceSquared);
            }
            else if (DistanceSquared < *ExistingDistance)
            {
                *ExistingDistance = DistanceSquared;
            }
        }
    }

    for (const auto& Pair : EntrySlots)
    {
        if (!IsValid(Pair.Value.Get()))
        {
            continue;
        }

        const bool* SameStage = SameStageByID.Find(Pair.Key);
        const bool bSameStage = SameStage && *SameStage;

        float DistanceMeters = -1.0f;

        if (bSameStage)
        {
            const float* DistanceSquared =
                NearestDistanceSquaredByID.Find(Pair.Key);

            if (DistanceSquared)
            {
                DistanceMeters =
                    FMath::Sqrt(*DistanceSquared) / 100.0f;
            }
        }

        // 다른 스테이지·대상 없음은 -m.
        // 발견 완료·수집품·몬스터는 슬롯에서 거리를 숨긴다.
        Pair.Value->SetEntryDistance(bSameStage, DistanceMeters);
    }
}

void UCodexWidget::RequestClose()
{
    if (!bScreenConstructed || bCloseRequested)
    {
        return;
    }

    bCloseRequested = true;

    // BP의 기존 화면 제거·게임 입력 복귀 흐름을 사용한다.
    OnCloseRequested.Broadcast();
}

void UCodexWidget::SelectEntryForOpen(FName EntryID)
{
    if (!bScreenConstructed)
    {
        PendingOpenEntryID = EntryID;
        return;
    }

    if (!IsValid(FieldGuideComponent) || EntryID.IsNone())
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!FieldGuideComponent->GetGuideEntry(EntryID, EntryData))
    {
        return;
    }

    // 이미 열려 있어도 필터 밖의 항목으로 이동할 수 있게 한다.
    SelectedEntryID = EntryID;
    PrepareFilterForEntry(EntryID);
    RebuildEntryList();
    ScrollToSelectedEntry();
}