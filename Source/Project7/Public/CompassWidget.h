#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CompassWidget.generated.h"

class UCanvasPanel;
class UImage;

UCLASS()
class PROJECT7_API UCompassWidget : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> CV_Compass;

    // 디자이너에 배치한 NESW 이미지.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Compass_Line;

    // 양옆에 반복해서 표시할 이미지.
    UPROPERTY(Transient)
    TObjectPtr<UImage> LeftRepeat;

    UPROPERTY(Transient)
    TObjectPtr<UImage> RightRepeat;

    // 이미지 전체 크기. 현재 디자이너 설정과 맞춘다.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout")
    FVector2D StripSize = FVector2D(588.0f, 85.0f);

    // N에서 다음 N까지의 가로 이동 거리.
    // 이미지 양쪽 여백 때문에 전체 이미지 폭과 다를 수 있다.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout",
        meta = (ClampMin = "1.0"))
    float RepeatWidth = 533.3333f;

    // 이미지 중심을 기준으로 N이 있는 가로 위치.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout")
    float NorthOffsetX = -200.0f;

    // 월드에서 북쪽으로 취급할 카메라 Yaw.
    // 0이면 +X가 북쪽, +Y가 동쪽이다.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Direction")
    float NorthYaw = 0.0f;

private:
    UImage* CreateRepeatImage();
};