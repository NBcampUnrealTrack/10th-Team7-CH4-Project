#include "CodexEntrySlotWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

// 처음 생성될 때 버튼 클릭 이벤트를 연결한다.
void UCodexEntrySlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (BTN_Entry)
    {
        BTN_Entry->OnClicked.AddUniqueDynamic(
            this,
            &UCodexEntrySlotWidget::HandleEntryClicked
        );
    }

    if (IM_Icon_Rotation)
    {
        // 애니메이션이 이미지 자신의 중심을 기준으로 회전하도록 한다.
        IM_Icon_Rotation->SetRenderTransformPivot(
            FVector2D(0.5f, 0.5f)
        );
    }
}

// 디자이너와 게임 화면에 현재 상태를 반영한다.
void UCodexEntrySlotWidget::NativePreConstruct()
{
    Super::NativePreConstruct();

    RefreshVisuals();
}

// 부모 도감이 목록을 만들 때 항목 정보를 전달한다.
void UCodexEntrySlotWidget::SetupEntry(
    FName NewEntryID,
    EA7GuideCategory NewCategory,
    UTexture2D* NewCollectedTexture,
    UTexture2D* NewCollectedSelectedTexture
)
{
    EntryID = NewEntryID;
    EntryCategory = NewCategory;

    CollectedTexture = NewCollectedTexture;
    CollectedSelectedTexture = NewCollectedSelectedTexture;

    // 다른 항목으로 재사용할 때 이전 상태가 남지 않도록 초기화한다.
    bCollected = false;
    bSelected = false;
    bTracking = false;
    bSameStage = false;
    DistanceMeters = -1.0f;

    RefreshVisuals();
}

// 발견·선택·추적 상태를 부모 화면에서 전달받는다.
// 선택과 추적을 별도로 관리하므로 다른 항목을 선택해도 추적은 유지된다.
void UCodexEntrySlotWidget::SetEntryState(
    bool bNewCollected,
    bool bNewSelected,
    bool bNewTracking
)
{
    bCollected = bNewCollected;
    bSelected = bNewSelected;
    bTracking = bNewTracking;

    RefreshVisuals();
}

// 부모 화면이 계산한 거리 정보를 전달받는다.
void UCodexEntrySlotWidget::SetEntryDistance(
    bool bNewSameStage,
    float NewDistanceMeters
)
{
    bSameStage = bNewSameStage;
    DistanceMeters = NewDistanceMeters;

    RefreshDistance();
}

// 클릭한 항목의 ID를 부모 도감으로 전달한다.
// 실제 선택 변경과 상세 화면 갱신은 부모 도감에서 처리한다.
void UCodexEntrySlotWidget::HandleEntryClicked()
{
    if (EntryID.IsNone())
    {
        return;
    }

    OnEntryClicked.Broadcast(EntryID);
}

// 추적 표시는 미발견 조사 오브젝트에만 허용한다.
bool UCodexEntrySlotWidget::ShouldShowTracking() const
{
    return
        EntryCategory == EA7GuideCategory::Interactive &&
        !bCollected &&
        bTracking;
}

// 현재 상태에 맞게 기본 이미지, 선택 핀, 추적 애니메이션을 갱신한다.
void UCodexEntrySlotWidget::RefreshVisuals()
{
    const bool bIsObject =
        EntryCategory == EA7GuideCategory::Interactive;

    const bool bShowTracking = ShouldShowTracking();

    UTexture2D* DisplayTexture = nullptr;

    if (bCollected)
    {
        // 발견한 항목은 해당 항목의 실제 이미지를 사용한다.
        DisplayTexture = bSelected
            ? CollectedSelectedTexture.Get()
            : CollectedTexture.Get();

        // 선택 이미지가 지정되지 않았다면 일반 이미지로 표시한다.
        if (!DisplayTexture)
        {
            DisplayTexture = CollectedTexture.Get();
        }
    }
    else if (bIsObject)
    {
        if (bShowTracking)
        {
            // 선택 여부와 관계없이 추적 중이면 파란색을 유지한다.
            // 선택 핀은 기존 코드에서 별도로 처리한다.
            DisplayTexture =
                UnknownObjectTrackingSelectedTexture.Get();
        }
        else if (bSelected)
        {
            // 선택되어 있지만 추적 중이지 않은 미발견 오브젝트.
            DisplayTexture =
                UnknownObjectSelectedTexture.Get();
        }
        else
        {
            // 선택하지 않은 미발견 오브젝트.
            // 추적 중이면 회전 이미지를 별도로 표시한다.
            DisplayTexture =
                UnknownObjectTexture.Get();
        }

        // 해당 상태의 이미지가 없으면 일반 이미지로 표시한다.
        if (!DisplayTexture)
        {
            DisplayTexture = UnknownObjectTexture.Get();
        }
    }
    else
    {
        // 미발견 수집품과 몬스터는 공통 물음표 이미지를 사용한다.
        DisplayTexture = bSelected
            ? UnknownSelectedTexture.Get()
            : UnknownTexture.Get();

        if (!DisplayTexture)
        {
            DisplayTexture = UnknownTexture.Get();
        }
    }

    // 기본 아이콘 이미지 적용.
    if (IM_Icon)
    {
        if (DisplayTexture)
        {
            // 디자이너에서 지정한 위젯 크기는 유지한다.
            IM_Icon->SetBrushFromTexture(
                DisplayTexture,
                false
            );

            // 이미지가 버튼 클릭을 가로채지 않도록 한다.
            IM_Icon->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );
        }
        else
        {
            // 설정이 빠졌을 때 이전 이미지가 남지 않도록 숨긴다.
            IM_Icon->SetVisibility(
                ESlateVisibility::Hidden
            );
        }
    }

    // 핀은 현재 선택한 항목에만 표시한다.
    if (IM_Icon_Pin)
    {
        IM_Icon_Pin->SetVisibility(
            bSelected
            ? ESlateVisibility::HitTestInvisible
            : ESlateVisibility::Hidden
        );
    }

    // 추적 상태에 따라 위젯 애니메이션을 재생하거나 정지한다.
    if (IM_Icon_Rotation)
    {
        if (bShowTracking)
        {
            // 선택하지 않은 항목이라도 추적 중이면 표시한다.
            IM_Icon_Rotation->SetVisibility(
                ESlateVisibility::HitTestInvisible
            );

            // 이미 재생 중이면 유지한다.
            // 상태 갱신 때마다 애니메이션이 처음부터 시작되는 것을 막는다.
            if (AN_Guide_Icon_Rotation &&
                !IsDesignTime() &&
                !IsAnimationPlaying(AN_Guide_Icon_Rotation))
            {
                // 시작 시간: 0초
                // 반복 횟수: 0 = 무한 반복
                // 재생 방향: 정방향
                // 재생 속도: 1배
                // 종료 시: 재생 전 상태로 복원
                PlayAnimation(
                    AN_Guide_Icon_Rotation,
                    0.0f,
                    0,
                    EUMGSequencePlayMode::Forward,
                    1.0f,
                    true
                );
            }
        }
        else
        {
            // 추적이 끝났거나 발견 완료되면 애니메이션을 정지한다.
            if (AN_Guide_Icon_Rotation &&
                IsAnimationPlaying(AN_Guide_Icon_Rotation))
            {
                StopAnimation(AN_Guide_Icon_Rotation);
            }

            // 정지 후 숨겨서 애니메이션 상태 복원의 영향을 피한다.
            IM_Icon_Rotation->SetVisibility(
                ESlateVisibility::Hidden
            );
        }
    }

    RefreshDistance();
}

// 미발견 오브젝트에만 거리 텍스트를 표시한다.
void UCodexEntrySlotWidget::RefreshDistance()
{
    if (!T_Icon_Distance)
    {
        return;
    }

    const bool bShowDistance =
        EntryCategory == EA7GuideCategory::Interactive &&
        !bCollected;

    if (!bShowDistance)
    {
        // 발견한 오브젝트와 수집품·몬스터는 거리를 표시하지 않는다.
        T_Icon_Distance->SetVisibility(
            ESlateVisibility::Hidden
        );

        return;
    }

    T_Icon_Distance->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    if (!bSameStage ||
        !FMath::IsFinite(DistanceMeters) ||
        DistanceMeters < 0.0f)
    {
        // 다른 스테이지 또는 현재 위치를 알 수 없는 대상.
        T_Icon_Distance->SetText(
            FText::FromString(TEXT("-m"))
        );

        return;
    }

    // 전달받은 m 단위 거리를 정수로 반올림한다.
    const int32 RoundedMeters =
        FMath::RoundToInt(DistanceMeters);

    T_Icon_Distance->SetText(
        FText::Format(
            NSLOCTEXT("Codex", "EntryDistanceMeters", "{0}m"),
            FText::AsNumber(RoundedMeters)
        )
    );
}