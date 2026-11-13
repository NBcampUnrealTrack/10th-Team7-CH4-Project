#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GuideInteractionComponent.generated.h"

class AA7GuideInteractable;

// 상호작용 대상이 변경되면 HUD에 알린다.
// 대상이 없으면 nullptr을 전달한다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FGuideInteractionTargetChanged,
    AA7GuideInteractable*,
    NewTarget
);

// 플레이어의 도감 상호작용 대상을 관리한다.
// 실제 도감 등록은 기존 Investigate()에서 처리한다.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UGuideInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UGuideInteractionComponent();

    // 대상 변경에 맞춰 HUD의 상호작용 안내를 갱신한다.
    UPROPERTY(BlueprintAssignable, Category = "Guide Interaction|Events")
    FGuideInteractionTargetChanged OnInteractionTargetChanged;

    // 감지 범위에 들어온 오브젝트를 대상으로 지정한다.
    // 이미 등록했거나 조사할 수 없는 오브젝트는 제외한다.
    UFUNCTION(BlueprintCallable, Category = "Guide Interaction")
    void SetInteractionTarget(AA7GuideInteractable* NewTarget);

    // 범위를 벗어난 오브젝트가 현재 대상일 때만 해제한다.
    UFUNCTION(BlueprintCallable, Category = "Guide Interaction")
    void ClearInteractionTarget(AA7GuideInteractable* LeavingTarget);

    // 현재 상호작용 대상을 반환한다.
    UFUNCTION(BlueprintPure, Category = "Guide Interaction")
    AA7GuideInteractable* GetInteractionTarget() const;

    // 현재 대상에 상호작용할 수 있는지 확인한다.
    UFUNCTION(BlueprintPure, Category = "Guide Interaction")
    bool CanInteract() const;

    // F키 입력에서 호출한다.
    // 도감 최초 등록에 성공하면 true를 반환한다.
    UFUNCTION(BlueprintCallable, Category = "Guide Interaction")
    bool TryInteract();

    // 등록 상태 등이 바뀌었을 때 대상과 안내를 다시 확인한다.
    UFUNCTION(BlueprintCallable, Category = "Guide Interaction")
    void RefreshInteractionTarget();

private:
    // 대상이 제거되어도 유효성을 확인할 수 있도록 약한 참조로 보관한다.
    UPROPERTY(Transient)
    TWeakObjectPtr<AA7GuideInteractable> CurrentTarget;

    // 도감 데이터와 등록 여부를 확인해 조사 가능한 대상인지 판단한다.
    bool IsTargetAvailable(AA7GuideInteractable* TargetActor) const;

    // 대상을 변경하고 HUD에 변경 내용을 전달한다.
    void UpdateInteractionTarget(AA7GuideInteractable* NewTarget);

    // 등록 처리 중 이벤트에서 상호작용이 중복 호출되는 것을 막는다.
    bool bInteractionInProgress = false;
};