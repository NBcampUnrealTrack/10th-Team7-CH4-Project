#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CompassWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;
class UWidget;

UCLASS()
class PROJECT7_API UCompassWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 나중에 도감의 추적 버튼에서도 호출할 함수.
    // 추적 시작에 성공하면 true를 반환한다.
    UFUNCTION(BlueprintCallable, Category = "Compass|Tracking")
    bool StartTrackingEntry(FName EntryID);

    UFUNCTION(BlueprintCallable, Category = "Compass|Tracking")
    void StopTracking();

protected:
    virtual void NativeOnInitialized() override;

    virtual void NativeTick(
        const FGeometry& MyGeometry,
        float InDeltaTime
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UCanvasPanel> CV_Compass;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Compass_Line;

    // 추적 대상 아이콘.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Compass_Dot;

    // 위·아래 표시.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Compass_UpDown;

    // 대상까지 거리.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> T_Compass_Distance;

    UPROPERTY(Transient)
    TObjectPtr<UImage> LeftRepeat;

    UPROPERTY(Transient)
    TObjectPtr<UImage> RightRepeat;

    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout")
    FVector2D StripSize = FVector2D(588.0f, 85.0f);

    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout",
        meta = (ClampMin = "1.0"))
    float RepeatWidth = 533.3333f;

    UPROPERTY(EditDefaultsOnly, Category = "Compass|Layout")
    float NorthOffsetX = -200.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Compass|Direction")
    float NorthYaw = 0.0f;

    // 대상이 플레이어보다 위에 있을 때 사용할 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Tracking")
    TObjectPtr<UTexture2D> UpTexture;

    // 대상이 플레이어보다 아래에 있을 때 사용할 이미지.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Tracking")
    TObjectPtr<UTexture2D> DownTexture;

    // 이 높이 차이보다 작으면 화살표를 숨긴다.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Tracking",
        meta = (ClampMin = "0.0"))
    float HeightThresholdCm = 150.0f;

    // 아이콘 중심을 기준으로 거리 텍스트의 가로 위치.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Tracking")
    float DistanceOffsetX = 12.0f;

    // 아이콘 중심을 기준으로 높이 화살표의 가로 위치.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Tracking")
    float HeightArrowOffsetX = -24.0f;

    // 테스트할 때만 지정한다. 실제 사용 시에는 None으로 둔다.
    UPROPERTY(EditDefaultsOnly, Category = "Compass|Test")
    FName TestTrackingEntryID = NAME_None;

private:
    UImage* CreateRepeatImage();

    void UpdateTracking(float CameraYaw);
    void HideTracking();

    // 세로 배치는 유지하면서 가로 위치만 설정한다.
    void SetTrackingWidgetX(UWidget* Widget, float X);

    bool bTestTrackingAttempted = false;
};