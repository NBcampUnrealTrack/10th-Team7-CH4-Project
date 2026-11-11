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

DECLARE_DYNAMIC_MULTICAST_DELEGATE(
    FA7ExplorationRangeEvent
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

    // 소리 범위 진입 및 이탈
    UPROPERTY(BlueprintAssignable, Category = "Exploration|Range Events")
    FA7ExplorationRangeEvent OnSoundRangeEntered;

    UPROPERTY(BlueprintAssignable, Category = "Exploration|Range Events")
    FA7ExplorationRangeEvent OnSoundRangeExited;

    // 근접 이펙트 범위 진입 및 이탈
    UPROPERTY(BlueprintAssignable, Category = "Exploration|Range Events")
    FA7ExplorationRangeEvent OnEffectRangeEntered;

    UPROPERTY(BlueprintAssignable, Category = "Exploration|Range Events")
    FA7ExplorationRangeEvent OnEffectRangeExited;

    // 소리 발생 거리: 기본 50m
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Exploration|Range",
        meta = (ClampMin = "0.0"))
    float SoundRangeMeters = 50.0f;

    // 이펙트 발생 거리: 기본 10m
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Exploration|Range",
        meta = (ClampMin = "0.0"))
    float EffectRangeMeters = 10.0f;

    // 거리 확인 주기: 기본 0.2초
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Exploration|Range",
        meta = (ClampMin = "0.01"))
    float RangeCheckInterval = 0.2f;

    UFUNCTION(BlueprintPure, Category = "Exploration|Range")
    bool IsInsideSoundRange() const;

    UFUNCTION(BlueprintPure, Category = "Exploration|Range")
    bool IsInsideEffectRange() const;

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

    // 탐사 대상까지의 거리(m)
    // 탐사 중이 아니면 -1 반환
    UFUNCTION(BlueprintPure, Category = "Exploration|Navigation")
    float GetDistanceToTargetMeters() const;

    // 플레이어 시선 기준 목표물의 좌우 각도
    // 정면 0 / 오른쪽 양수 / 왼쪽 음수
    // 탐사 중이 아니면 0 반환
    UFUNCTION(BlueprintPure, Category = "Exploration|Navigation")
    float GetTargetRelativeAngle() const;

    // 월드 기준 목표물 방향 (N, NE, E 등)
    UFUNCTION(BlueprintPure, Category = "Exploration|Navigation")
    FString GetTargetCardinalDirection() const;

    // 플레이어가 바라보는 월드 방향
    UFUNCTION(BlueprintPure, Category = "Exploration|Navigation")
    FString GetFacingCardinalDirection() const;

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

    // 거리 확인 타이머
    FTimerHandle RangeCheckTimerHandle;

    // 현재 범위 상태
    bool bInsideSoundRange = false;
    bool bInsideEffectRange = false;

    // 일정 주기로 거리 확인
    void CheckExplorationRanges();

    // 탐사 종료 시 범위 상태 정리
    void ResetExplorationRanges();
};