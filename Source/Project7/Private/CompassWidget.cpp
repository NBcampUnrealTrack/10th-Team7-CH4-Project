#include "CompassWidget.h"

#include "A7ExplorationComponent.h"
#include "A7FieldGuideComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

// 위젯이 처음 초기화될 때 방향계 이미지와 반복 이미지를 준비한다.
void UCompassWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // 추적을 시작하기 전에는 대상 관련 표시를 숨긴다.
    HideTracking();

    if (!CV_Compass || !IM_Compass_Line || !WidgetTree)
    {
        return;
    }

    // 움직이는 이미지가 방향계 표시 영역 밖으로 나오지 않도록 자른다.
    CV_Compass->SetClipping(
        EWidgetClipping::ClipToBoundsAlways
    );

    // NESW 이미지를 중앙 앵커, 중앙 정렬 기준으로 배치한다.
    if (UCanvasPanelSlot* ImageSlot =
        Cast<UCanvasPanelSlot>(IM_Compass_Line->Slot))
    {
        ImageSlot->SetAnchors(FAnchors(0.5f, 0.5f));
        ImageSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        ImageSlot->SetPosition(FVector2D::ZeroVector);
        ImageSlot->SetAutoSize(false);
        ImageSlot->SetSize(StripSize);
    }

    // W 다음에 다시 N이 이어지도록 좌우 반복 이미지를 만든다.
    LeftRepeat = CreateRepeatImage();
    RightRepeat = CreateRepeatImage();
}

// 원본 NESW 이미지와 동일한 이미지를 만들어 캔버스에 추가한다.
UImage* UCompassWidget::CreateRepeatImage()
{
    UImage* NewImage = WidgetTree->ConstructWidget<UImage>(
        UImage::StaticClass()
    );

    if (!NewImage)
    {
        return nullptr;
    }

    // 원본의 이미지와 색상 설정을 복사한다.
    NewImage->SetBrush(IM_Compass_Line->GetBrush());
    NewImage->SetColorAndOpacity(
        IM_Compass_Line->GetColorAndOpacity()
    );

    // 화면에는 표시하지만 마우스 입력을 가로채지 않도록 한다.
    NewImage->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    UCanvasPanelSlot* NewSlot =
        CV_Compass->AddChildToCanvas(NewImage);

    // 원본과 동일한 중앙 기준 및 크기를 사용한다.
    NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
    NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
    NewSlot->SetPosition(FVector2D::ZeroVector);
    NewSlot->SetAutoSize(false);
    NewSlot->SetSize(StripSize);

    // 원본과 같은 그리기 순서를 사용한다.
    if (const UCanvasPanelSlot* OriginalSlot =
        Cast<UCanvasPanelSlot>(IM_Compass_Line->Slot))
    {
        NewSlot->SetZOrder(OriginalSlot->GetZOrder());
    }

    return NewImage;
}

// 도감 ID로 조사 오브젝트 추적을 시작한다.
// 나중에 도감의 추적 버튼에서도 이 함수를 호출할 수 있다.
bool UCompassWidget::StartTrackingEntry(FName EntryID)
{
    APawn* PlayerPawn = GetOwningPlayerPawn();

    if (!IsValid(PlayerPawn) || EntryID.IsNone())
    {
        return false;
    }

    // 플레이어가 사용하는 실제 도감 컴포넌트를 찾는다.
    UA7FieldGuideComponent* FieldGuide =
        PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>();

    if (!IsValid(FieldGuide))
    {
        return false;
    }

    FA7GuideEntry Entry;

    // 도감에 존재하는 미등록 조사 오브젝트만 추적한다.
    // 수집품과 몬스터는 이 함수에서 추적을 시작할 수 없다.
    if (!FieldGuide->GetGuideEntry(EntryID, Entry) ||
        Entry.Category != EA7GuideCategory::Interactive ||
        FieldGuide->IsEntryRegistered(EntryID))
    {
        return false;
    }

    // 이미 탐사 컴포넌트가 있다면 그대로 재사용한다.
    UA7ExplorationComponent* Exploration =
        PlayerPawn->FindComponentByClass<UA7ExplorationComponent>();

    // 탐사 컴포넌트가 없는 경우에만 실행 중 플레이어에 추가한다.
    // BP_PlayerCharacter 에셋 자체를 수정하는 것은 아니다.
    if (!IsValid(Exploration))
    {
        Exploration = NewObject<UA7ExplorationComponent>(
            PlayerPawn
        );

        if (!Exploration)
        {
            return false;
        }

        PlayerPawn->AddInstanceComponent(Exploration);

        // 컴포넌트 등록 전에 도감 연결을 준비한다.
        Exploration->SetFieldGuideComponent(FieldGuide);
        Exploration->RegisterComponent();
    }

    // 기존 컴포넌트를 재사용하는 경우에도 현재 도감을 연결한다.
    Exploration->SetFieldGuideComponent(FieldGuide);

    // 기존 탐사 시스템이 같은 ID의 가장 가까운 조사 대상을 찾는다.
    return Exploration->StartExplorationByID(EntryID);
}

// 현재 탐사를 종료하고 방향계의 대상 표시를 숨긴다.
void UCompassWidget::StopTracking()
{
    APawn* PlayerPawn = GetOwningPlayerPawn();

    if (IsValid(PlayerPawn))
    {
        UA7ExplorationComponent* Exploration =
            PlayerPawn->FindComponentByClass<UA7ExplorationComponent>();

        if (IsValid(Exploration))
        {
            Exploration->StopExploration();
        }
    }

    HideTracking();
}

// 매 프레임 실제 카메라 회전에 맞춰 방향계와 추적 표시를 갱신한다.
void UCompassWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    APlayerController* PC = GetOwningPlayer();

    if (!PC || !PC->PlayerCameraManager)
    {
        HideTracking();
        return;
    }

    // 캐릭터 몸의 회전이 아니라 실제 카메라의 좌우 회전을 사용한다.
    const float CameraYaw =
        PC->PlayerCameraManager->GetCameraRotation().Yaw;

    // 원본과 좌우 반복 이미지가 준비되었으면 NESW를 이동한다.
    if (IM_Compass_Line && LeftRepeat && RightRepeat)
    {
        const float Period = FMath::Max(RepeatWidth, 1.0f);

        // 지정된 북쪽 방향을 기준으로 카메라 각도를 계산한다.
        const float RelativeYaw =
            FRotator::NormalizeAxis(CameraYaw - NorthYaw);

        // 북쪽을 바라보면 N이 화면 중앙에 오도록 보정한다.
        // 카메라가 오른쪽으로 돌면 이미지가 왼쪽으로 이동한다.
        float OffsetX =
            -NorthOffsetX - (RelativeYaw / 360.0f) * Period;

        // 이동값을 한 주기 안으로 되돌려 무한히 이어지는 것처럼 만든다.
        OffsetX = FMath::Fmod(
            OffsetX + Period * 0.5f,
            Period
        );

        if (OffsetX < 0.0f)
        {
            OffsetX += Period;
        }

        OffsetX -= Period * 0.5f;

        // 중앙 이미지와 좌우 이미지를 한 주기 간격으로 배치한다.
        IM_Compass_Line->SetRenderTranslation(
            FVector2D(OffsetX, 0.0f)
        );

        LeftRepeat->SetRenderTranslation(
            FVector2D(OffsetX - Period, 0.0f)
        );

        RightRepeat->SetRenderTranslation(
            FVector2D(OffsetX + Period, 0.0f)
        );
    }

    // 도감의 추적 버튼 제작 전, 지정한 ID로 시험하기 위한 처리다.
    APawn* PlayerPawn = GetOwningPlayerPawn();

    // 플레이어의 BeginPlay가 끝나고 도감 컴포넌트가 준비되면
    // 위젯 인스턴스당 한 번만 테스트 추적을 시도한다.
    if (!bTestTrackingAttempted &&
        !TestTrackingEntryID.IsNone() &&
        IsValid(PlayerPawn) &&
        PlayerPawn->HasActorBegunPlay() &&
        PlayerPawn->FindComponentByClass<UA7FieldGuideComponent>())
    {
        bTestTrackingAttempted = true;

        if (!StartTrackingEntry(TestTrackingEntryID))
        {
            UE_LOG(
                LogTemp,
                Warning,
                TEXT("[Compass] Tracking failed: %s. Check entry category, registration and world target."),
                *TestTrackingEntryID.ToString()
            );
        }
    }

    // 같은 카메라 각도를 사용해 추적 아이콘과 거리도 갱신한다.
    UpdateTracking(CameraYaw);
}

// 기존 탐사 컴포넌트의 정보를 읽어 아이콘, 거리, 높이 표시를 갱신한다.
void UCompassWidget::UpdateTracking(float CameraYaw)
{
    APawn* PlayerPawn = GetOwningPlayerPawn();

    if (!IsValid(PlayerPawn) ||
        !IM_Compass_Dot ||
        !IM_Compass_UpDown ||
        !T_Compass_Distance)
    {
        HideTracking();
        return;
    }

    UA7ExplorationComponent* Exploration =
        PlayerPawn->FindComponentByClass<UA7ExplorationComponent>();

    // 추적 중인 대상이 없으면 이전 표시가 남지 않도록 숨긴다.
    if (!IsValid(Exploration) || !Exploration->IsExploring())
    {
        HideTracking();
        return;
    }

    // 기존 탐사 시스템에서 대상까지의 실제 거리를 가져온다.
    // 유효한 대상이 없으면 음수가 반환된다.
    const float DistanceCm =
        Exploration->GetDistanceToTarget();

    if (DistanceCm < 0.0f)
    {
        HideTracking();
        return;
    }

    // 정규화된 방향에 거리를 곱해 대상까지의 위치 차이를 구한다.
    // Z값은 대상과 플레이어의 높이 차이가 된다.
    const FVector ToTarget =
        Exploration->GetDirectionToTarget() * DistanceCm;

    float RelativeAngle = 0.0f;

    // 대상이 바로 위나 아래에 있으면 좌우 방향은 중앙으로 처리한다.
    // 그 외에는 카메라 정면 기준의 좌우 각도를 계산한다.
    if (!FVector(ToTarget.X, ToTarget.Y, 0.0f).IsNearlyZero())
    {
        RelativeAngle = FMath::FindDeltaAngleDegrees(
            CameraYaw,
            ToTarget.Rotation().Yaw
        );
    }

    // NESW와 동일한 각도 배율로 대상의 가로 위치를 계산한다.
    // 정면은 0, 오른쪽은 양수, 왼쪽은 음수다.
    const float MarkerX =
        (RelativeAngle / 360.0f) *
        FMath::Max(RepeatWidth, 1.0f);

    // 아이콘, 거리, 화살표를 같은 대상 위치를 기준으로 이동한다.
    SetTrackingWidgetX(IM_Compass_Dot, MarkerX);

    SetTrackingWidgetX(
        T_Compass_Distance,
        MarkerX + DistanceOffsetX
    );

    SetTrackingWidgetX(
        IM_Compass_UpDown,
        MarkerX + HeightArrowOffsetX
    );

    IM_Compass_Dot->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    T_Compass_Distance->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    // 언리얼의 cm 단위를 m로 바꾸고 정수로 반올림한다.
    const int32 DistanceMeters =
        FMath::RoundToInt(DistanceCm / 100.0f);

    T_Compass_Distance->SetText(
        FText::Format(
            NSLOCTEXT("Compass", "DistanceMeters", "{0}m"),
            FText::AsNumber(DistanceMeters)
        )
    );

    // 높이 차이가 기준보다 클 때만 위·아래 화살표를 표시한다.
    UTexture2D* HeightTexture = nullptr;

    if (ToTarget.Z > HeightThresholdCm)
    {
        HeightTexture = UpTexture.Get();
    }
    else if (ToTarget.Z < -HeightThresholdCm)
    {
        HeightTexture = DownTexture.Get();
    }

    if (HeightTexture)
    {
        // 디자이너에서 정한 이미지 크기는 그대로 유지한다.
        IM_Compass_UpDown->SetBrushFromTexture(
            HeightTexture,
            false
        );

        IM_Compass_UpDown->SetVisibility(
            ESlateVisibility::HitTestInvisible
        );
    }
    else
    {
        // 높이가 비슷하거나 사용할 이미지가 없으면 숨긴다.
        IM_Compass_UpDown->SetVisibility(
            ESlateVisibility::Hidden
        );
    }
}

// 디자이너에서 지정한 세로 배치를 유지하면서 가로 위치만 변경한다.
// 대상 위젯은 CV_Compass 캔버스의 직접 자식이어야 한다.
void UCompassWidget::SetTrackingWidgetX(
    UWidget* Widget,
    float X
)
{
    if (!Widget)
    {
        return;
    }

    UCanvasPanelSlot* CanvasSlot =
        Cast<UCanvasPanelSlot>(Widget->Slot);

    if (!CanvasSlot)
    {
        return;
    }

    // 가로 앵커만 중앙으로 맞추고 세로 앵커는 유지한다.
    FAnchors Anchors = CanvasSlot->GetAnchors();
    Anchors.Minimum.X = 0.5f;
    Anchors.Maximum.X = 0.5f;
    CanvasSlot->SetAnchors(Anchors);

    // 위젯의 가로 중심이 계산된 위치에 오도록 정렬한다.
    FVector2D Alignment = CanvasSlot->GetAlignment();
    Alignment.X = 0.5f;
    CanvasSlot->SetAlignment(Alignment);

    // 기존 Y 위치와 크기는 바꾸지 않고 X 위치만 갱신한다.
    FVector2D Position = CanvasSlot->GetPosition();
    Position.X = X;
    CanvasSlot->SetPosition(Position);

    // 추적 표시가 NESW 이미지 위에 그려지도록 한다.
    CanvasSlot->SetZOrder(10);
}

// 추적 대상이 없거나 탐사가 종료되었을 때 대상 표시를 숨긴다.
// NESW 이미지와 고정 가로선은 계속 표시한다.
void UCompassWidget::HideTracking()
{
    if (IM_Compass_Dot)
    {
        IM_Compass_Dot->SetVisibility(
            ESlateVisibility::Hidden
        );
    }

    if (IM_Compass_UpDown)
    {
        IM_Compass_UpDown->SetVisibility(
            ESlateVisibility::Hidden
        );
    }

    if (T_Compass_Distance)
    {
        T_Compass_Distance->SetVisibility(
            ESlateVisibility::Hidden
        );
    }
}