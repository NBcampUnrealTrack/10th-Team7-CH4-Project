#include "PotionChest.h"

#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "PotionComponent.h"

APotionChest::APotionChest()
{
    PrimaryActorTick.bCanEverTick = false;

    // 상자 몸통 크기에 맞춰 BP에서 조절한다.
    ChestCollision = CreateDefaultSubobject<UBoxComponent>(
        TEXT("ChestCollision"));

    SetRootComponent(ChestCollision);
    ChestCollision->InitBoxExtent(FVector(45.0f, 35.0f, 30.0f));

    // 기존 InteractionComponent의 오브젝트 검색 대상에 포함된다.
    ChestCollision->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics);

    ChestCollision->SetCollisionObjectType(ECC_WorldDynamic);
    ChestCollision->SetCollisionResponseToAllChannels(ECR_Block);
    ChestCollision->SetCollisionResponseToChannel(
        ECC_Camera, ECR_Ignore);

    TreasureMesh = CreateDefaultSubobject<USkeletalMeshComponent>(
        TEXT("TreasureMesh"));

    TreasureMesh->SetupAttachment(ChestCollision);

    // 충돌은 ChestCollision에서만 처리한다.
    TreasureMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TreasureMesh->SetGenerateOverlapEvents(false);
}

bool APotionChest::CanInteract_Implementation(
    AActor* Interactor) const
{
    // 이미 열린 상자이거나 필요한 설정이 없으면 사용할 수 없다.
    if (bChestOpened
        || !IsValid(Interactor)
        || !IsValid(OpenAnimation)
        || !IsValid(ChestCollision))
    {
        return false;
    }

    // 플레이어와 가장 가까운 상자 충돌 표면까지의 거리를 구한다.
    FVector ClosestPoint = FVector::ZeroVector;

    const float Distance = ChestCollision->GetClosestPointOnCollision(
        Interactor->GetActorLocation(),
        ClosestPoint
    );

    // 거리 계산 실패 또는 허용 거리 밖이면 상호작용을 막는다.
    if (Distance < 0.0f
        || Distance > FMath::Max(InteractionDistance, 0.0f))
    {
        return false;
    }

    return IsValid(
        Interactor->FindComponentByClass<UPotionComponent>());
}

void APotionChest::Interact_Implementation(AActor* Interactor)
{
    // 직접 호출되더라도 중복 보상을 막는다.
    if (!CanInteract_Implementation(Interactor))
    {
        return;
    }

    UPotionComponent* Potion =
        Interactor->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Potion))
    {
        return;
    }

    const int32 PreviousCapacity = Potion->GetCapacity();

    // 이벤트가 처리되는 동안 재진입하지 않도록 먼저 잠근다.
    bChestOpened = true;

    // 팀원 코드가 최대 한도와 HUD 상태 갱신을 처리한다.
    Potion->IncreaseCapacity(1, true);

    // 이미 최대 한도라 보상을 받지 못했다면 상자를 유지한다.
    if (Potion->GetCapacity() <= PreviousCapacity)
    {
        bChestOpened = false;
        return;
    }

    // 반복 없이 재생한다. 끝난 뒤 열린 마지막 자세를 유지한다.
    TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);
}

FText APotionChest::GetInteractPrompt_Implementation() const
{
    return NSLOCTEXT("PotionChest", "OpenPrompt", "상자 열기");
}