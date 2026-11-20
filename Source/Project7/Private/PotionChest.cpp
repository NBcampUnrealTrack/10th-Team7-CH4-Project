#include "PotionChest.h"

#include "A7GameInstance.h"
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

UA7GameInstance* APotionChest::GetA7GameInstance() const
{
    return Cast<UA7GameInstance>(GetGameInstance());
}

void APotionChest::BeginPlay()
{
    Super::BeginPlay();

    RestoreOpenedState();
}

void APotionChest::RestoreOpenedState()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!IsValid(Instance) || ChestID.IsNone())
    {
        return;
    }

    if (!Instance->IsPotionChestOpened(ChestID))
    {
        return;
    }

    bChestOpened = true;

    // 저장된 상자는 열린 모습으로 표시
    if (IsValid(TreasureMesh) && IsValid(OpenAnimation))
    {
        TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);
    }

    UE_LOG(LogTemp, Warning,
        TEXT("[PotionChest] Restored Opened Chest: %s"),
        *ChestID.ToString());
}

void APotionChest::RefreshChestFromSave()
{
    UA7GameInstance* Instance = GetA7GameInstance();

    if (!IsValid(Instance) || ChestID.IsNone())
    {
        return;
    }

    const bool bShouldBeOpened =
        Instance->IsPotionChestOpened(ChestID);

    bChestOpened = bShouldBeOpened;

    if (IsValid(TreasureMesh) && IsValid(OpenAnimation))
    {
        // 애니메이션을 설정한 후 재생을 멈춘다.
        TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);
        TreasureMesh->Stop();

        if (bShouldBeOpened)
        {
            // 저장 당시 열려 있던 상자: 마지막 프레임
            TreasureMesh->SetPosition(
                OpenAnimation->GetPlayLength(), false);
        }
        else
        {
            // 저장 당시 닫혀 있던 상자: 첫 프레임
            TreasureMesh->SetPosition(0.0f, false);
        }
    }

    UE_LOG(LogTemp, Warning,
        TEXT("[PotionChest] Refreshed: %s / Opened=%s"),
        *ChestID.ToString(),
        bChestOpened ? TEXT("True") : TEXT("False"));
}

bool APotionChest::CanInteract_Implementation(
    AActor* Interactor) const
{
    // 이미 열린 상자이거나 필요한 설정이 없으면 사용할 수 없다.
    if (bChestOpened
        || !IsValid(Interactor)
        || !IsValid(OpenAnimation)
        || !IsValid(ChestCollision)
        || ChestID.IsNone())
    {
        return false;
    }

    UA7GameInstance* Instance = GetA7GameInstance();

    if (!IsValid(Instance))
    {
        return false;
    }

    // 저장 기록에 이미 존재하면 재획득 방지
    if (Instance->IsPotionChestOpened(ChestID))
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

    UPotionComponent* Potion =
        Interactor->FindComponentByClass<UPotionComponent>();

    return IsValid(Potion) && Potion->GetCapacity() < 6;
}

void APotionChest::Interact_Implementation(AActor* Interactor)
{
    // 직접 호출되더라도 중복 보상을 막는다.
    if (!CanInteract_Implementation(Interactor))
    {
        return;
    }

    UA7GameInstance* Instance = GetA7GameInstance();

    UPotionComponent* Potion =
        Interactor->FindComponentByClass<UPotionComponent>();

    if (!IsValid(Instance) || !IsValid(Potion))
    {
        return;
    }

    // 허용된 6개 상자 ID인지 확인
    static const TArray<FName> AllowedIDs =
    {
        FName(TEXT("PotionChest_01")),
        FName(TEXT("PotionChest_02")),
        FName(TEXT("PotionChest_03")),
        FName(TEXT("PotionChest_04")),
        FName(TEXT("PotionChest_05")),
        FName(TEXT("PotionChest_06"))
    };

    if (!AllowedIDs.Contains(ChestID))
    {
        UE_LOG(LogTemp, Error,
            TEXT("[PotionChest] Invalid Chest ID: %s"),
            *ChestID.ToString());
        return;
    }

    const int32 PreviousCapacity = Potion->GetCapacity();

    // 기존 포션 지급 함수 유지
    Potion->IncreaseCapacity(1, true);

    // 포션 지급에 실패하면 상자 등록하지 않음
    if (Potion->GetCapacity() <= PreviousCapacity)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("[PotionChest] Capacity Increase Failed: %s"),
            *ChestID.ToString());
        return;
    }

    // 최초 획득 상자 ID 등록
    if (!Instance->TryRegisterPotionChest(ChestID))
    {
        UE_LOG(LogTemp, Error,
            TEXT("[PotionChest] Registration Failed After Reward: %s"),
            *ChestID.ToString());
        return;
    }

    // 이벤트가 처리되는 동안 재진입하지 않도록 먼저 잠근다.
    bChestOpened = true;

    // 현재 포션 수량을 GameInstance에도 반영
    Instance->CapturePotionData(Potion);

    // 기존 상자 열기 애니메이션
    TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);

    UE_LOG(LogTemp, Warning,
        TEXT("[PotionChest] Opened And Registered: %s"),
        *ChestID.ToString());
}

FText APotionChest::GetInteractPrompt_Implementation() const
{
    return NSLOCTEXT(
        "PotionChest",
        "OpenPrompt",
        "상자 열기"
    );

    //임시 저장 테스트
}