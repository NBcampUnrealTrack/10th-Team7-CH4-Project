#include "GuideInteractionComponent.h"

#include "A7FieldGuideComponent.h"
#include "A7GuideInteractable.h"
#include "GameFramework/Actor.h"

UGuideInteractionComponent::UGuideInteractionComponent()
{
    // 접근과 입력 이벤트로 처리하므로 매 프레임 실행하지 않는다.
    PrimaryComponentTick.bCanEverTick = false;
}

void UGuideInteractionComponent::SetInteractionTarget(
    AA7GuideInteractable* NewTarget)
{
    // 등록된 오브젝트나 조사할 수 없는 대상은 선택하지 않는다.
    if (!IsTargetAvailable(NewTarget))
    {
        RefreshInteractionTarget();
        return;
    }

    UpdateInteractionTarget(NewTarget);
}

void UGuideInteractionComponent::ClearInteractionTarget(
    AA7GuideInteractable* LeavingTarget)
{
    // 다른 오브젝트의 범위 이탈로 현재 대상이 지워지는 것을 막는다.
    if (IsValid(LeavingTarget) && CurrentTarget.Get() == LeavingTarget)
    {
        UpdateInteractionTarget(nullptr);
    }
}

AA7GuideInteractable*
UGuideInteractionComponent::GetInteractionTarget() const
{
    return CurrentTarget.Get();
}

bool UGuideInteractionComponent::CanInteract() const
{
    return !bInteractionInProgress
        && IsTargetAvailable(CurrentTarget.Get());
}

bool UGuideInteractionComponent::TryInteract()
{
    // 등록 과정에서 발생한 이벤트가 다시 이 함수를 호출하는 것을 막는다.
    if (bInteractionInProgress)
    {
        return false;
    }

    AA7GuideInteractable* TargetActor = CurrentTarget.Get();

    if (!IsTargetAvailable(TargetActor))
    {
        UpdateInteractionTarget(nullptr);
        return false;
    }

    // 함수가 끝나면 이전 값으로 자동 복원된다.
    TGuardValue<bool> InteractionGuard(bInteractionInProgress, true);

    // 이 컴포넌트를 가진 플레이어를 조사자로 전달한다.
    // 실제 등록과 진행률 갱신은 기존 코드에서 처리한다.
    const bool bRegistrationSucceeded =
        TargetActor->Investigate(GetOwner());

    if (bRegistrationSucceeded)
    {
        // 등록 이벤트 중 다른 대상이 선택되었다면 그 대상은 유지한다.
        if (CurrentTarget.Get() == TargetActor || !CurrentTarget.IsValid())
        {
            UpdateInteractionTarget(nullptr);
        }
    }
    else
    {
        // 실패 과정에서 대상 상태가 바뀌었을 수 있으므로 다시 확인한다.
        RefreshInteractionTarget();
    }

    return bRegistrationSucceeded;
}

void UGuideInteractionComponent::RefreshInteractionTarget()
{
    // 대상이 사라졌거나 이미 등록되었다면 안내를 해제한다.
    if (!IsTargetAvailable(CurrentTarget.Get()))
    {
        UpdateInteractionTarget(nullptr);
    }
}

bool UGuideInteractionComponent::IsTargetAvailable(
    AA7GuideInteractable* TargetActor) const
{
    if (!IsValid(TargetActor) || !TargetActor->CanInvestigate())
    {
        return false;
    }

    AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return false;
    }

    // Investigate()와 동일하게 플레이어 Actor의 도감 컴포넌트를 사용한다.
    const UA7FieldGuideComponent* FieldGuide =
        OwnerActor->FindComponentByClass<UA7FieldGuideComponent>();

    if (!IsValid(FieldGuide))
    {
        return false;
    }

    // 도감 목록에 없는 ID는 등록할 수 없다.
    if (!FieldGuide->HasGuideEntry(TargetActor->EntryID))
    {
        return false;
    }

    return !FieldGuide->IsEntryRegistered(TargetActor->EntryID);
}

void UGuideInteractionComponent::UpdateInteractionTarget(
    AA7GuideInteractable* NewTarget)
{
    // 제거된 Actor는 대상으로 보관하지 않는다.
    if (!IsValid(NewTarget))
    {
        NewTarget = nullptr;
    }

    // 같은 대상이면 변경 이벤트를 반복해서 보내지 않는다.
    // 기존 대상이 파괴된 경우에는 nullptr 변경을 알려야 한다.
    if (CurrentTarget.Get() == NewTarget && !CurrentTarget.IsStale())
    {
        return;
    }

    CurrentTarget = NewTarget;

    // HUD는 대상이 있으면 안내를 표시하고, 없으면 숨긴다.
    OnInteractionTargetChanged.Broadcast(NewTarget);
}