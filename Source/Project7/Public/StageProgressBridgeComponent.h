#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "StageProgressBridgeComponent.generated.h"

// 스테이지 GameMode에 붙여 시작 처리와 도감 진행도를 연결한다.
UCLASS(
    ClassGroup = (Custom),
    meta = (BlueprintSpawnableComponent)
)
class PROJECT7_API UStageProgressBridgeComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UStageProgressBridgeComponent();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

private:
    // 플레이어와 복원 데이터가 준비되면 스테이지를 시작한다.
    void TryStartAndSyncStage();

    // 완료되거나 실패하면 확인용 타이머를 정리한다.
    void StopChecking();

    FTimerHandle StageReadyTimerHandle;

    // 준비가 끝나지 않는 경우 무한히 기다리지 않도록 제한한다.
    int32 ReadyCheckCount = 0;

    static constexpr int32 MaxReadyChecks = 300;
};