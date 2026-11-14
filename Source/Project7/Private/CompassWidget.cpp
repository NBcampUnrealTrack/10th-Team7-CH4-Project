#include "CompassWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "GameFramework/PlayerController.h"

void UCompassWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    if (!CV_Compass || !IM_Compass_Line || !WidgetTree)
    {
        return;
    }

    // 움직이는 이미지가 방향계 표시 영역 밖으로 나가지 않도록 한다.
    CV_Compass->SetClipping(EWidgetClipping::ClipToBoundsAlways);

    if (UCanvasPanelSlot* ImageSlot =
        Cast<UCanvasPanelSlot>(IM_Compass_Line->Slot))
    {
        ImageSlot->SetAnchors(FAnchors(0.5f, 0.5f));
        ImageSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        ImageSlot->SetPosition(FVector2D::ZeroVector);
        ImageSlot->SetAutoSize(false);
        ImageSlot->SetSize(StripSize);
    }

    LeftRepeat = CreateRepeatImage();
    RightRepeat = CreateRepeatImage();
}

UImage* UCompassWidget::CreateRepeatImage()
{
    UImage* NewImage = WidgetTree->ConstructWidget<UImage>(
        UImage::StaticClass()
    );

    if (!NewImage)
    {
        return nullptr;
    }

    NewImage->SetBrush(IM_Compass_Line->GetBrush());
    NewImage->SetColorAndOpacity(
        IM_Compass_Line->GetColorAndOpacity()
    );

    NewImage->SetVisibility(
        ESlateVisibility::HitTestInvisible
    );

    UCanvasPanelSlot* NewSlot =
        CV_Compass->AddChildToCanvas(NewImage);

    NewSlot->SetAnchors(FAnchors(0.5f, 0.5f));
    NewSlot->SetAlignment(FVector2D(0.5f, 0.5f));
    NewSlot->SetPosition(FVector2D::ZeroVector);
    NewSlot->SetAutoSize(false);
    NewSlot->SetSize(StripSize);

    if (const UCanvasPanelSlot* OriginalSlot =
        Cast<UCanvasPanelSlot>(IM_Compass_Line->Slot))
    {
        NewSlot->SetZOrder(OriginalSlot->GetZOrder());
    }

    return NewImage;
}

void UCompassWidget::NativeTick(
    const FGeometry& MyGeometry,
    float InDeltaTime
)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    APlayerController* PC = GetOwningPlayer();

    if (!PC || !PC->PlayerCameraManager ||
        !IM_Compass_Line || !LeftRepeat || !RightRepeat)
    {
        return;
    }

    const float Period = FMath::Max(RepeatWidth, 1.0f);

    const float CameraYaw =
        PC->PlayerCameraManager->GetCameraRotation().Yaw;

    const float RelativeYaw =
        FRotator::NormalizeAxis(CameraYaw - NorthYaw);

    // 북쪽을 바라보면 N이 중앙에 오도록 맞춘다.
    float OffsetX =
        -NorthOffsetX - (RelativeYaw / 360.0f) * Period;

    // 반복 경계에서 좌우 이미지가 같은 위치를 이어받는다.
    OffsetX = FMath::Fmod(
        OffsetX + Period * 0.5f,
        Period
    );

    if (OffsetX < 0.0f)
    {
        OffsetX += Period;
    }

    OffsetX -= Period * 0.5f;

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