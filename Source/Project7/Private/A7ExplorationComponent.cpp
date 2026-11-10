// A7ExplorationComponent.cpp


#include "A7ExplorationComponent.h"
#include "A7FieldGuideComponent.h"
#include "A7GuideInteractable.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"

UA7ExplorationComponent::UA7ExplorationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UA7ExplorationComponent::BeginPlay()
{
    Super::BeginPlay();

    // 같은 Actor에 도감 컴포넌트가 있으면 자동 연결
    if (!FieldGuideComponent)
    {
        FieldGuideComponent = GetOwner()->FindComponentByClass<UA7FieldGuideComponent>();
    }
}

void UA7ExplorationComponent::SetFieldGuideComponent(UA7FieldGuideComponent* InFieldGuideComponent)
{
    FieldGuideComponent = InFieldGuideComponent;
}

bool UA7ExplorationComponent::StartExploration(FName EntryID, AActor* TargetActor)
{
    if (EntryID.IsNone() || !IsValid(TargetActor))
    {
        return false;
    }

    if (!IsValid(FieldGuideComponent))
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] FieldGuideComponent not found"));
        return false;
    }

    // 도감에 없는 항목이면 탐사 불가능
    const FA7GuideEntry* FoundEntry = FieldGuideComponent->GuideEntries.FindByPredicate([EntryID](const FA7GuideEntry& Entry)
            {
                return Entry.EntryID == EntryID;
            }
    );

    if (!FoundEntry)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] Unknown Entry: %s"),
            *EntryID.ToString());

        return false;
    }

    // 몬스터는 도감 등록 방식이 다르므로 추적 제외
    // Interactive / Collectible 항목은 탐사 가능
    if (FoundEntry->Category == EA7GuideCategory::Monster)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] Monster tracking is not enabled"));
        return false;
    }

    // 이미 도감에 등록된 대상이면 탐사 불가능
    if (FieldGuideComponent->IsEntryRegistered(EntryID))
    {
        UE_LOG(LogTemp, Log,TEXT("[Exploration] Entry already registered"));

        return false;
    }

    // 다른 대상을 추적 중이었다면 종료
    if (bIsExploring)
    {
        StopExploration();
    }

    CurrentTargetID = EntryID;
    CurrentTargetActor = TargetActor;
    bIsExploring = true;

    UE_LOG(LogTemp, Log,TEXT("[Exploration] Started: %s"),
        *EntryID.ToString());

    OnExplorationStarted.Broadcast(CurrentTargetID);

    return true;
}

bool UA7ExplorationComponent::StartExplorationByID(FName EntryID)
{
    if (EntryID.IsNone() || !GetWorld())
    {
        return false;
    }

    AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return false;
    }

    AA7GuideInteractable* NearestTarget = nullptr;
    float NearestDistanceSquared = TNumericLimits<float>::Max();

    // 현재 월드의 도감 조사 오브젝트 검색
    for (TActorIterator<AA7GuideInteractable> It(GetWorld()); It; ++It)
    {
        AA7GuideInteractable* Candidate = *It;

        if (!IsValid(Candidate) ||
            !Candidate->CanInvestigate() ||
            Candidate->EntryID != EntryID)
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared(
            OwnerActor->GetActorLocation(),
            Candidate->GetActorLocation()
        );

        if (DistanceSquared < NearestDistanceSquared)
        {
            NearestDistanceSquared = DistanceSquared;
            NearestTarget = Candidate;
        }
    }

    if (!NearestTarget)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] No target found for: %s"),
            *EntryID.ToString());
        return false;
    }

    return StartExploration(EntryID, NearestTarget);
}

void UA7ExplorationComponent::StopExploration()
{
    if (!bIsExploring)
    {
        return;
    }

    UE_LOG(LogTemp, Log,TEXT("[Exploration] Stopped: %s"),
        *CurrentTargetID.ToString());

    bIsExploring = false;
    CurrentTargetID = NAME_None;
    CurrentTargetActor.Reset();

    OnExplorationStopped.Broadcast();
}

bool UA7ExplorationComponent::IsExploring() const
{
    return bIsExploring;
}

FName UA7ExplorationComponent::GetCurrentTargetID() const
{
    return CurrentTargetID;
}

float UA7ExplorationComponent::GetDistanceToTarget() const
{
    const AActor* OwnerActor = GetOwner();
    const AActor* TargetActor = CurrentTargetActor.Get();

    if (!bIsExploring ||
        !IsValid(OwnerActor) ||
        !IsValid(TargetActor))
    {
        return -1.0f;
    }

    return FVector::Dist(
        OwnerActor->GetActorLocation(),
        TargetActor->GetActorLocation()
    );
}

FVector UA7ExplorationComponent::GetDirectionToTarget() const
{
    const AActor* OwnerActor = GetOwner();
    const AActor* TargetActor = CurrentTargetActor.Get();

    if (!bIsExploring ||
        !IsValid(OwnerActor) ||
        !IsValid(TargetActor))
    {
        return FVector::ZeroVector;
    }

    return (
        TargetActor->GetActorLocation() -
        OwnerActor->GetActorLocation()
        ).GetSafeNormal();
}

void UA7ExplorationComponent::CheckExplorationCompletion()
{
    if (!bIsExploring)
    {
        return;
    }

    // 추적 대상이 사라졌다면 종료
    if (!CurrentTargetActor.IsValid())
    {
        StopExploration();
        return;
    }

    // 도감에 등록되었다면 탐사 종료
    if (FieldGuideComponent &&
        FieldGuideComponent->IsEntryRegistered(CurrentTargetID))
    {
        UE_LOG(LogTemp, Log,TEXT("[Exploration] Target registered. Exploration completed."));

        StopExploration();
    }
}