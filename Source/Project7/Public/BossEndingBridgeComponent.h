#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "BossEndingBridgeComponent.generated.h"

class UHealthComponent;
class AController;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UBossEndingBridgeComponent
    : public UActorComponent
{
    GENERATED_BODY()

public:
    UBossEndingBridgeComponent();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason) override;

    // 실제 엔딩 맵 경로.
    UPROPERTY(EditAnywhere, Category = "Boss|Ending")
    FName EndingLevelName = TEXT("/Game/UI/Level/L_Ending");

    // 보스 사망 연출을 보여준 뒤 엔딩으로 이동한다.
    UPROPERTY(EditAnywhere, Category = "Boss|Ending",
        meta = (ClampMin = "0.1"))
    float EndingDelay = 2.0f;

private:
    UPROPERTY(Transient)
    TObjectPtr<UHealthComponent> BossHealth;

    FTimerHandle ConnectTimer;
    FTimerHandle EndingTimer;

    bool bEndingRequested = false;

    // 플레이어 복원과 보스 준비를 기다린 뒤 연결한다.
    void TryConnectBoss();

    UFUNCTION()
    void HandleBossDeath(AController* Killer);

    void OpenEnding();
};