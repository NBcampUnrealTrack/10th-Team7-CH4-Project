// A7GuideInteractable.cpp

#include "A7GuideInteractable.h"
#include "A7FieldGuideComponent.h"
#include "A7ExplorationComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"

AA7GuideInteractable::AA7GuideInteractable()
{
    PrimaryActorTick.bCanEverTick = false;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    ObjectMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ObjectMesh"));
    ObjectMesh->SetupAttachment(SceneRoot);
}

bool AA7GuideInteractable::CanInvestigate() const
{
    return bCanInvestigate && !EntryID.IsNone();
}

bool AA7GuideInteractable::Investigate(AActor* Investigator)
{
    // 조사 가능 상태 확인
    if (!CanInvestigate())
    {
        UE_LOG(LogTemp, Warning,TEXT("[GuideInteractable] Investigation disabled or invalid ID"));
        return false;
    }

    if (!IsValid(Investigator))
    {
        UE_LOG(LogTemp, Warning,TEXT("[GuideInteractable] Invalid investigator"));
        return false;
    }

    // 조사하는 Actor에 도감 컴포넌트가 있는지 확인
    UA7FieldGuideComponent* FieldGuide =
        Investigator->FindComponentByClass<UA7FieldGuideComponent>();

    if (!FieldGuide)
    {
        UE_LOG(LogTemp, Warning, TEXT("[GuideInteractable] FieldGuideComponent not found"));
        return false;
    }

    // 이미 등록된 항목이라면 중복 등록 방지
    if (FieldGuide->IsEntryRegistered(EntryID))
    {
        UE_LOG(LogTemp, Log,TEXT("[GuideInteractable] Already registered: %s"),
            *EntryID.ToString());

        OnAlreadyRegistered();
        return false;
    }

    // 도감에 최초 등록
    const bool bRegistered = FieldGuide->RegisterEntry(EntryID);

    if (!bRegistered)
    {
        UE_LOG(LogTemp, Warning,TEXT("[GuideInteractable] Registration failed: %s"),
            *EntryID.ToString());
        return false;
    }

    UE_LOG(LogTemp, Log,TEXT("[GuideInteractable] Investigation succeeded: %s"),
        *EntryID.ToString());

    // 현재 탐사 대상이라면 탐사 완료 여부 확인
    UA7ExplorationComponent* Exploration =
        Investigator->FindComponentByClass<UA7ExplorationComponent>();

    if (Exploration)
    {
        Exploration->CheckExplorationCompletion();
    }

    // 블루프린트에서 이펙트나 UI를 실행할 수 있음
    OnInvestigationSucceeded();

    return true;
}