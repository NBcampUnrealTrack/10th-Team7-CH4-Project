#include "PotionChest.h"

#include "A7GameInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PotionComponent.h"
#include "PotionMessageWidget.h"

APotionChest::APotionChest()
{
    PrimaryActorTick.bCanEverTick = false;

    // 상호작용과 물리 충돌에 사용할 영역.
    ChestCollision = CreateDefaultSubobject<UBoxComponent>(
        TEXT("ChestCollision"));

    SetRootComponent(ChestCollision);

    ChestCollision->InitBoxExtent(
        FVector(45.0f, 35.0f, 30.0f));

    ChestCollision->SetCollisionEnabled(
        ECollisionEnabled::QueryAndPhysics);

    ChestCollision->SetCollisionObjectType(ECC_WorldDynamic);
    ChestCollision->SetCollisionResponseToAllChannels(ECR_Block);

    // 카메라가 상자 충돌 때문에 밀리지 않도록 한다.
    ChestCollision->SetCollisionResponseToChannel(
        ECC_Camera, ECR_Ignore);

    TreasureMesh = CreateDefaultSubobject<USkeletalMeshComponent>(
        TEXT("TreasureMesh"));

    TreasureMesh->SetupAttachment(ChestCollision);

    // 실제 충돌은 ChestCollision에서만 처리한다.
    TreasureMesh->SetCollisionEnabled(
        ECollisionEnabled::NoCollision);

    TreasureMesh->SetGenerateOverlapEvents(false);
}

UA7GameInstance* APotionChest::GetA7GameInstance() const
{
    return Cast<UA7GameInstance>(GetGameInstance());
}

void APotionChest::BeginPlay()
{
    Super::BeginPlay();

    // 저장 기록에 있는 상자는 이미 열린 상태로 복원한다.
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

    // 복원할 때는 획득 메시지를 표시하지 않는다.
    if (IsValid(TreasureMesh) && IsValid(OpenAnimation))
    {
        TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);
    }

    UE_LOG(
        LogTemp,
        Warning,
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
        TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);
        TreasureMesh->Stop();

        if (bShouldBeOpened)
        {
            // 열린 상자는 애니메이션의 마지막 자세로 표시한다.
            TreasureMesh->SetPosition(
                OpenAnimation->GetPlayLength(), false);
        }
        else
        {
            // 미획득 상자는 닫힌 자세로 표시한다.
            TreasureMesh->SetPosition(0.0f, false);
        }
    }

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[PotionChest] Refreshed: %s / Opened=%s"),
        *ChestID.ToString(),
        bChestOpened ? TEXT("True") : TEXT("False"));
}

bool APotionChest::CanInteract_Implementation(
    AActor* Interactor) const
{
    // 이미 획득했거나 필요한 설정이 없으면 사용할 수 없다.
    if (bChestOpened ||
        !IsValid(Interactor) ||
        !IsValid(OpenAnimation) ||
        !IsValid(ChestCollision) ||
        ChestID.IsNone())
    {
        return false;
    }

    UA7GameInstance* Instance = GetA7GameInstance();

    if (!IsValid(Instance))
    {
        return false;
    }

    // 저장 기록을 확인하여 중복 획득을 방지한다.
    if (Instance->IsPotionChestOpened(ChestID))
    {
        return false;
    }

    // 플레이어에서 상자 충돌 표면까지의 거리를 확인한다.
    FVector ClosestPoint = FVector::ZeroVector;

    const float Distance =
        ChestCollision->GetClosestPointOnCollision(
            Interactor->GetActorLocation(),
            ClosestPoint);

    if (Distance < 0.0f ||
        Distance > FMath::Max(InteractionDistance, 0.0f))
    {
        return false;
    }

    UPotionComponent* Potion =
        Interactor->FindComponentByClass<UPotionComponent>();

    // 기존 시스템과 동일하게 최대 6개까지 허용한다.
    return IsValid(Potion) && Potion->GetCapacity() < 6;
}

void APotionChest::Interact_Implementation(AActor* Interactor)
{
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

    // 기존 시스템에서 허용한 상자 ID.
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
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[PotionChest] Invalid Chest ID: %s"),
            *ChestID.ToString());

        return;
    }

    // 메시지에 표시할 증가 전 보유량을 기억한다.
    const int32 PreviousCapacity = Potion->GetCapacity();

    // 최대 보유량을 늘리고 증가한 만큼 포션도 지급한다.
    Potion->IncreaseCapacity(1, true);

    if (Potion->GetCapacity() <= PreviousCapacity)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[PotionChest] Capacity Increase Failed: %s"),
            *ChestID.ToString());

        return;
    }

    // 기존 저장 시스템에 획득한 상자를 기록한다.
    if (!Instance->TryRegisterPotionChest(ChestID))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[PotionChest] Registration Failed After Reward: %s"),
            *ChestID.ToString());

        return;
    }

    bChestOpened = true;

    // 변경된 포션 상태를 GameInstance에 반영한다.
    Instance->CapturePotionData(Potion);

    // 상자가 열리는 애니메이션을 시작한다.
    TreasureMesh->PlayAnimation(OpenAnimation.Get(), false);

    // 실제 획득에 성공한 이 위치에서만 메시지를 표시한다.
    ShowPotionMessage(
        Interactor,
        PreviousCapacity,
        Potion->GetCapacity());

    UE_LOG(
        LogTemp,
        Warning,
        TEXT("[PotionChest] Opened And Registered: %s"),
        *ChestID.ToString());
}

FText APotionChest::GetInteractPrompt_Implementation() const
{
    return NSLOCTEXT(
        "PotionChest",
        "OpenPrompt",
        "상자 열기");
}

void APotionChest::ShowPotionMessage(
    AActor* Interactor,
    int32 PreviousCapacity,
    int32 NewCapacity)
{
    // 같은 상자에서 메시지를 중복으로 표시하지 않는다.
    if (IsValid(PotionMessageWidget.Get()) ||
        NewCapacity <= PreviousCapacity)
    {
        return;
    }

    if (!PotionMessageWidgetClass)
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[PotionMessage] Widget Class Missing"));

        return;
    }

    APawn* PlayerPawn = Cast<APawn>(Interactor);

    APlayerController* PC = IsValid(PlayerPawn)
        ? Cast<APlayerController>(PlayerPawn->GetController())
        : nullptr;

    if (!IsValid(PC) || !PC->IsLocalController())
    {
        return;
    }

    PotionMessageWidget = CreateWidget<UPotionMessageWidget>(
        PC,
        PotionMessageWidgetClass);

    if (!IsValid(PotionMessageWidget.Get()))
    {
        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[PotionMessage] Failed To Create Widget"));

        return;
    }

    MessageController = PC;

    // 메시지를 보는 동안 캐릭터의 이동 관성을 제거한다.
    if (UPawnMovementComponent* Movement =
        PlayerPawn->GetMovementComponent())
    {
        Movement->StopMovementImmediately();
    }

    // 퇴장 애니메이션이 모두 끝났을 때 정리하도록 연결한다.
    PotionMessageWidget->OnMessageClosed.AddUniqueDynamic(
        this,
        &APotionChest::HandlePotionMessageClosed);

    PotionMessageWidget->AddToViewport(100);

    // 키보드와 마우스 입력을 메시지 위젯으로 전달한다.
    FInputModeUIOnly InputMode;

    InputMode.SetWidgetToFocus(
        PotionMessageWidget->TakeWidget());

    InputMode.SetLockMouseToViewportBehavior(
        EMouseLockMode::DoNotLock);

    PC->SetInputMode(InputMode);
    PC->bShowMouseCursor = true;

    // 이 메시지에서 직접 건 일시정지만 나중에 해제한다.
    bPausedByPotionMessage = false;

    if (!UGameplayStatics::IsGamePaused(this))
    {
        bPausedByPotionMessage =
            UGameplayStatics::SetGamePaused(this, true);
    }

    // 증가 전·후 숫자를 설정하고 등장 연출을 시작한다.
    PotionMessageWidget->ShowMessage(
        PreviousCapacity,
        NewCapacity);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[PotionMessage] Opened: %d -> %d"),
        PreviousCapacity,
        NewCapacity);
}

void APotionChest::HandlePotionMessageClosed()
{
    // 위젯 내부에서 두 퇴장 애니메이션 완료 후 호출한다.
    CleanupPotionMessage(true);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[PotionMessage] Closed"));
}

void APotionChest::CleanupPotionMessage(bool bRestoreGameplay)
{
    if (IsValid(PotionMessageWidget.Get()))
    {
        PotionMessageWidget->OnMessageClosed.RemoveDynamic(
            this,
            &APotionChest::HandlePotionMessageClosed);

        PotionMessageWidget->RemoveFromParent();
        PotionMessageWidget = nullptr;
    }

    if (bRestoreGameplay)
    {
        // 이 메시지가 직접 일시정지한 경우에만 해제한다.
        if (bPausedByPotionMessage)
        {
            UGameplayStatics::SetGamePaused(this, false);
        }

        if (APlayerController* PC = MessageController.Get())
        {
            // 일시정지가 해제되었다면 플레이 입력으로 복귀한다.
            if (!UGameplayStatics::IsGamePaused(this))
            {
                PC->SetInputMode(FInputModeGameOnly());
                PC->bShowMouseCursor = false;
            }
        }
    }

    bPausedByPotionMessage = false;
    MessageController.Reset();
}

void APotionChest::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    // 레벨 이동 중에는 다음 화면의 입력 설정을 건드리지 않는다.
    // 플레이 도중 상자가 파괴된 경우에는 조작도 복원한다.
    CleanupPotionMessage(
        EndPlayReason == EEndPlayReason::Destroyed);

    Super::EndPlay(EndPlayReason);
}