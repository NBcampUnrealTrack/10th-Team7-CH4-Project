#include "CodexWidget.h"

#include "A7FieldGuideComponent.h"
#include "A7ExplorationComponent.h"
#include "CodexDetailWidget.h"
#include "CodexEntrySlotWidget.h"

#include "Components/SizeBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"
#include "Input/Reply.h"

#include "A7GameMode.h"
#include "A7GuideInteractable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/Button.h"

void UCodexWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // 도감에서 키보드 입력을 받을 수 있도록 한다.
    SetIsFocusable(true);

    if (UI_CodexDetail)
    {
        // 상세 화면의 추적 버튼 연결.
        UI_CodexDetail->OnGuideRequested.AddUniqueDynamic(
            this,
            &UCodexWidget::HandleGuideRequested
        );
    }

    if (BTN_ESC)
    {
        // 오른쪽 위 닫기 버튼 연결.
        BTN_ESC->OnClicked.AddUniqueDynamic(
            this,
            &UCodexWidget::RequestClose
        );
    }
}

void UCodexWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bScreenConstructed = true;
    bCloseRequested = false;
    RefreshElapsed = 0.0f;

    // 이전에 선택했던 항목을 그대로 이어받지 않는다.
    SelectedEntryID = NAME_None;

    if (!PendingOpenEntryID.IsNone())
    {
        // 최초 수집으로 자동 열리는 경우 수집한 항목을 우선한다.
        SelectedEntryID = PendingOpenEntryID;
    }
    else if (APawn* Pawn = GetOwningPlayerPawn())
    {
        UA7ExplorationComponent* Exploration =
            Pawn->FindComponentByClass<UA7ExplorationComponent>();

        if (IsValid(Exploration))
        {
            // 이미 완료된 추적 상태가 남아 있으면 정리한다.
            Exploration->CheckExplorationCompletion();

            if (Exploration->IsExploring())
            {
                // 일반 열기에서는 현재 추적 중인 항목을 선택한다.
                SelectedEntryID = Exploration->GetCurrentTargetID();
            }
        }
    }

    PendingOpenEntryID = NAME_None;

    BindGuideEvents();

    // 선택 ID가 없거나 목록에 없으면 기존 코드가 첫 항목을 선택한다.
    RebuildEntryList();
}

void UCodexWidget::NativeDestruct()
{
    bScreenConstructed = false;

    // 닫힌 화면이 등록 이벤트를 받지 않도록 해제한다.
    UnbindGuideEvents();

    Super::NativeDestruct();
}

void UCodexWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    // 방향계 등에서 추적 상태가 변경되어도 표시를 맞춘다.
    // 목록 자체를 다시 생성하지 않고 상태만 갱신한다.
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
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }
}

void UCodexWidget::UnbindGuideEvents()
{
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }
}

void UCodexWidget::SetFieldGuideComponent(
    UA7FieldGuideComponent* NewComponent
)
{
    UnbindGuideEvents();

    FieldGuideComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    BindGuideEvents();

    // 화면 생성 전 전달받았다면 NativeConstruct에서 목록을 만든다.
    if (bScreenConstructed)
    {
        RebuildEntryList();
    }
}

void UCodexWidget::RebuildEntryList()
{
    if (!bScreenConstructed || !UG_Entries)
    {
        return;
    }

    // 기존 슬롯의 클릭 연결부터 정리한다.
    for (const auto& Pair : EntrySlots)
    {
        if (IsValid(Pair.Value.Get()))
        {
            Pair.Value->OnEntryClicked.RemoveDynamic(
                this,
                &UCodexWidget::HandleEntryClicked
            );
        }
    }

    UG_Entries->ClearChildren();
    EntrySlots.Empty();

    if (UI_CodexDetail)
    {
        UI_CodexDetail->SetSelectedEntryTracking(false);
        UI_CodexDetail->SetVisibility(ESlateVisibility::Hidden);
    }

    if (!IsValid(FieldGuideComponent) ||
        !EntrySlotClass ||
        !GetOwningPlayer())
    {
        return;
    }

    // 좌우 여백은 4, 위아래 여백은 0.
    UG_Entries->SetSlotPadding(
        FMargin(4.0f, 0.0f, 4.0f, 0.0f)
    );

    const int32 SafeColumnCount = FMath::Max(1, ColumnCount);
    int32 DisplayIndex = 0;
    FName FirstEntryID = NAME_None;

    // 현재는 전체 항목을 DA에 입력한 순서대로 생성한다.
    for (const FA7GuideEntry& Entry :
        FieldGuideComponent->GuideEntries)
    {
        // ID가 없거나 중복된 항목은 생성하지 않는다.
        if (Entry.EntryID.IsNone() ||
            EntrySlots.Contains(Entry.EntryID))
        {
            continue;
        }

        UCodexEntrySlotWidget* EntryWidget =
            CreateWidget<UCodexEntrySlotWidget>(
                GetOwningPlayer(),
                EntrySlotClass
            );

        if (!EntryWidget)
        {
            continue;
        }

        // 디자이너 미리보기 크기와 별도로 실제 슬롯 크기를 지정한다.
        USizeBox* SizeBox = NewObject<USizeBox>(this);
        SizeBox->SetWidthOverride(125.0f);
        SizeBox->SetHeightOverride(150.0f);
        SizeBox->AddChild(EntryWidget);

        UUniformGridSlot* GridSlot =
            UG_Entries->AddChildToUniformGrid(
                SizeBox,
                DisplayIndex / SafeColumnCount,
                DisplayIndex % SafeColumnCount
            );

        if (GridSlot)
        {
            GridSlot->SetHorizontalAlignment(HAlign_Center);
            GridSlot->SetVerticalAlignment(VAlign_Top);
        }

        // 항목별 발견 후 아이콘은 DA에서 전달한다.
        EntryWidget->SetupEntry(
            Entry.EntryID,
            Entry.Category,
            Entry.CollectedIcon.Get(),
            Entry.CollectedSelectedIcon.Get()
        );

        EntryWidget->OnEntryClicked.AddUniqueDynamic(
            this,
            &UCodexWidget::HandleEntryClicked
        );

        EntrySlots.Add(Entry.EntryID, EntryWidget);

        if (FirstEntryID.IsNone())
        {
            FirstEntryID = Entry.EntryID;
        }

        ++DisplayIndex;
    }

    // 기존 선택이 유효하면 유지하고, 없으면 첫 항목을 선택한다.
    if (!EntrySlots.Contains(SelectedEntryID))
    {
        SelectedEntryID = FirstEntryID;
    }

    RefreshEntry();
}

void UCodexWidget::HandleEntryClicked(FName EntryID)
{
    if (!EntrySlots.Contains(EntryID))
    {
        return;
    }

    SelectedEntryID = EntryID;

    // 선택 변경은 기존 추적 대상을 중지하지 않는다.
    RefreshEntry();
}

void UCodexWidget::RefreshEntry()
{
    if (!bScreenConstructed)
    {
        return;
    }

    if (!IsValid(FieldGuideComponent))
    {
        if (UI_CodexDetail)
        {
            UI_CodexDetail->SetSelectedEntryTracking(false);
            UI_CodexDetail->SetVisibility(ESlateVisibility::Hidden);
        }
        return;
    }

    // 기존 방향계와 같은 플레이어의 탐사 컴포넌트를 읽는다.
    // 여기서는 새로운 추적을 시작하거나 중지하지 않는다.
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

    // 목록의 발견 여부·선택 여부·추적 여부를 갱신한다.
    for (const auto& Pair : EntrySlots)
    {
        if (!IsValid(Pair.Value.Get()))
        {
            continue;
        }

        const bool bCollected =
            FieldGuideComponent->IsEntryRegistered(Pair.Key);

        Pair.Value->SetEntryState(
            bCollected,
            Pair.Key == SelectedEntryID,
            !TrackingID.IsNone() && Pair.Key == TrackingID
        );
    }


    // 목록 아이콘 상태를 갱신한 뒤 거리도 반영한다.
    RefreshEntryDistances();


    if (!UI_CodexDetail)
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!FieldGuideComponent->GetGuideEntry(
        SelectedEntryID,
        EntryData))
    {
        UI_CodexDetail->SetSelectedEntryTracking(false);
        UI_CodexDetail->SetVisibility(ESlateVisibility::Hidden);
        return;
    }

    const bool bCollected =
        FieldGuideComponent->IsEntryRegistered(SelectedEntryID);

    // 상세 위젯 자체는 클릭을 막지 않고 내부 버튼은 입력받게 한다.
    UI_CodexDetail->SetVisibility(
        ESlateVisibility::SelfHitTestInvisible
    );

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
            // 추적 대상이 등록되면 즉시 추적을 종료한다.
            Exploration->StopExploration();
        }
    }

    RefreshEntry();
}

// 도감이 열린 상태에서 C를 다시 누르면 닫는다.
// 자식 버튼에 포커스가 있어도 먼저 입력을 확인한다.
FReply UCodexWidget::NativeOnPreviewKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent
)
{
    if (InKeyEvent.GetKey() == EKeys::C)
    {
        // 열기 키를 누른 채 유지할 때 발생하는 반복 입력은 무시한다.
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

// 선택한 오브젝트의 추적을 시작하거나 중지한다.
void UCodexWidget::HandleGuideRequested()
{
    if (!IsValid(FieldGuideComponent))
    {
        return;
    }

    FA7GuideEntry EntryData;

    if (!FieldGuideComponent->GetGuideEntry(
        SelectedEntryID,
        EntryData))
    {
        return;
    }

    // 미발견 오브젝트만 추적할 수 있다.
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

    // 방향계와 동일한 탐사 컴포넌트를 사용한다.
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
        // 추적 중지는 화면을 닫지 않고 버튼 상태만 갱신한다.
        Exploration->StopExploration();
        RefreshEntry();
        return;
    }

    const bool bStarted =
        Exploration->StartExplorationByID(SelectedEntryID);

    // 실제 탐사 상태까지 확인한 경우에만 화면을 닫는다.
    const bool bTrackingStarted =
        bStarted &&
        Exploration->IsExploring() &&
        Exploration->GetCurrentTargetID() == SelectedEntryID;

    RefreshEntry();

    if (bTrackingStarted)
    {
        // 기존 BP가 화면 제거, 게임 입력 복귀, 커서 숨김을 처리한다.
        RequestClose();
    }
    else
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[Codex] Unable to track entry: %s"),
            *SelectedEntryID.ToString()
        );
    }
}

// 현재 레벨의 조사 가능한 오브젝트까지 거리를 계산한다.
// 같은 Entry ID가 여러 개면 가장 가까운 대상의 거리를 사용한다.
void UCodexWidget::RefreshEntryDistances()
{
    UWorld* World = GetWorld();
    APawn* Pawn = GetOwningPlayerPawn();

    // 계산할 수 없는 상태에서는 이전 거리 대신 -m을 전달한다.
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

    // 현재 게임의 실제 스테이지를 확인한다.
    // UI에서 선택한 스테이지와는 별개의 값이다.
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

    // 각 항목이 현재 레벨에서 거리 계산 가능한지 기록한다.
    TMap<FName, bool> SameStageByID;
    TSet<FName> SearchEntryIDs;

    for (const auto& Pair : EntrySlots)
    {
        FA7GuideEntry EntryData;

        if (!FieldGuideComponent->GetGuideEntry(
            Pair.Key,
            EntryData))
        {
            continue;
        }

        // Stage가 None인 항목은 테스트용으로 현재 월드에서 검색한다.
        // Stage A/B가 지정된 항목은 실제 현재 스테이지와 같아야 한다.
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

    // ID별 가장 가까운 거리의 제곱을 저장한다.
    // 최종 표시할 때만 제곱근과 m 변환을 수행한다.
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

            // 방향계와 동일하게 플레이어와 대상의 직선거리를 사용한다.
            const float DistanceSquared = FVector::DistSquared(
                PlayerLocation,
                Candidate->GetActorLocation()
            );

            if (!FMath::IsFinite(DistanceSquared))
            {
                continue;
            }

            float* ExistingDistance =
                NearestDistanceSquaredByID.Find(Candidate->EntryID);

            if (!ExistingDistance)
            {
                NearestDistanceSquaredByID.Add(
                    Candidate->EntryID,
                    DistanceSquared
                );
            }
            else if (DistanceSquared < *ExistingDistance)
            {
                *ExistingDistance = DistanceSquared;
            }
        }
    }

    // 계산한 거리를 각 슬롯에 전달한다.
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
                // 언리얼 기본 거리 단위 cm를 m로 변환한다.
                DistanceMeters =
                    FMath::Sqrt(*DistanceSquared) / 100.0f;
            }
        }

        // 대상 없음 또는 다른 스테이지이면 슬롯에서 -m을 표시한다.
        // 발견 완료·수집품·몬스터는 기존 슬롯 코드가 거리를 숨긴다.
        Pair.Value->SetEntryDistance(
            bSameStage,
            DistanceMeters
        );
    }
}

// 키보드와 버튼의 닫기 요청을 한곳에서 처리한다.
void UCodexWidget::RequestClose()
{
    // 닫기 요청이 중복 실행되지 않도록 한다.
    if (!bScreenConstructed || bCloseRequested)
    {
        return;
    }

    bCloseRequested = true;

    // 기존 BP에서 화면 제거와 게임 입력 복귀를 처리한다.
    OnCloseRequested.Broadcast();
}

// 자동 열기에서 선택할 항목을 전달받는다.
void UCodexWidget::SelectEntryForOpen(FName EntryID)
{
    if (!bScreenConstructed)
    {
        // Add to Viewport 전에 호출하면 화면 구성 시 사용한다.
        PendingOpenEntryID = EntryID;
        return;
    }

    // 이미 도감이 열려 있다면 해당 항목으로 선택만 변경한다.
    if (!EntryID.IsNone() && EntrySlots.Contains(EntryID))
    {
        SelectedEntryID = EntryID;
        RefreshEntry();
    }
}