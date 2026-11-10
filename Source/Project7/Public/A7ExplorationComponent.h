// A7ExplorationComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "A7ExplorationComponent.generated.h"

class UA7FieldGuideComponent;
class AActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FA7ExplorationTargetChanged,
    FName,
    TargetEntryID
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FA7ExplorationStopped
);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UA7ExplorationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UA7ExplorationComponent();

    // 탐사 시작 시 발생하는 이벤트
    UPROPERTY(BlueprintAssignable, Category = "Exploration|Events")
    FA7ExplorationTargetChanged OnExplorationStarted;

    // 탐사 종료 시 발생하는 이벤트
    UPROPERTY(BlueprintAssignable, Category = "Exploration|Events")
    FA7ExplorationStopped OnExplorationStopped;

    // 도감 컴포넌트 연결
    UFUNCTION(BlueprintCallable, Category = "Exploration")
    void SetFieldGuideComponent(
        UA7FieldGuideComponent* InFieldGuideComponent
    );

    // 탐사 시작
    UFUNCTION(BlueprintCallable, Category = "Exploration")
    bool StartExploration(
        FName EntryID,
        AActor* TargetActor
    );
    // 신규: ID만으로 맵에서 탐사 대상 검색
    UFUNCTION(BlueprintCallable, Category = "Exploration")
    bool StartExplorationByID(FName EntryID);

    // 탐사 종료
    UFUNCTION(BlueprintCallable, Category = "Exploration")
    void StopExploration();

    // 탐사 중인지 확인
    UFUNCTION(BlueprintPure, Category = "Exploration")
    bool IsExploring() const;

    // 현재 탐사 대상 ID
    UFUNCTION(BlueprintPure, Category = "Exploration")
    FName GetCurrentTargetID() const;

    // 대상까지 거리(cm)
    UFUNCTION(BlueprintPure, Category = "Exploration")
    float GetDistanceToTarget() const;

    // 대상 방향(월드 좌표)
    UFUNCTION(BlueprintPure, Category = "Exploration")
    FVector GetDirectionToTarget() const;

    // 도감 등록 여부를 확인하고 필요하면 탐사 종료
    UFUNCTION(BlueprintCallable, Category = "Exploration")
    void CheckExplorationCompletion();

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

    UPROPERTY()
    TWeakObjectPtr<AActor> CurrentTargetActor;

    UPROPERTY()
    FName CurrentTargetID = NAME_None;

    UPROPERTY()
    bool bIsExploring = false;
};