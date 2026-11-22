#include "StageSelectInteractable.h"

#include "StageSelectWidget.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LoadingFadeWidget.h"
#include "LoadingTransitionSubsystem.h"
#include "Engine/GameInstance.h"

#define LOCTEXT_NAMESPACE "StageSelectInteractable"

AStageSelectInteractable::AStageSelectInteractable()
{
    PrimaryActorTick.bCanEverTick = false;

    InteractionCollision =
        CreateDefaultSubobject<UBoxComponent>(
            TEXT("InteractionCollision")
        );

    SetRootComponent(InteractionCollision);

    InteractionCollision->InitBoxExtent(
        FVector(50.0f, 50.0f, 80.0f)
    );

    // 기존 상호작용 검색에 포함되는 WorldDynamic 타입.
    InteractionCollision->SetCollisionEnabled(
        ECollisionEnabled::QueryOnly
    );

    InteractionCollision->SetCollisionObjectType(
        ECC_WorldDynamic
    );

    InteractionCollision->SetCollisionResponseToAllChannels(
        ECR_Overlap
    );

    ObjectMesh =
        CreateDefaultSubobject<UStaticMeshComponent>(
            TEXT("ObjectMesh")
        );

    ObjectMesh->SetupAttachment(InteractionCollision);

    // 우선 감지용 충돌만 사용한다.
    ObjectMesh->SetCollisionEnabled(
        ECollisionEnabled::NoCollision
    );

    ObjectMesh->SetGenerateOverlapEvents(false);

    InteractionPrompt = LOCTEXT(
        "SelectStage",
        "탐험지 선택"
    );
}

bool AStageSelectInteractable::CanInteract_Implementation(
    AActor* Interactor) const
{
    if (!StageSelectWidgetClass)
    {
        return false;
    }

    const APawn* PlayerPawn = Cast<APawn>(Interactor);

    if (!IsValid(PlayerPawn))
    {
        return false;
    }

    const APlayerController* PC =
        Cast<APlayerController>(PlayerPawn->GetController());

    if (!IsValid(PC) || !PC->IsLocalController())
    {
        return false;
    }

    // 성소에서만 사용한다.
    const FString CurrentLevelName =
        UGameplayStatics::GetCurrentLevelName(this, true);

    if (CurrentLevelName != SanctuaryLevelName.ToString())
    {
        return false;
    }

    // 같은 오브젝트에서 창을 중복으로 열지 않는다.
    if (IsValid(StageSelectWidget.Get()) &&
        StageSelectWidget->IsInViewport())
    {
        return false;
    }

    return true;
}

void AStageSelectInteractable::Interact_Implementation(
    AActor* Interactor)
{
    // Blueprint에서 CanInteract를 확장한 경우도 반영한다.
    if (!IInteractable::Execute_CanInteract(this, Interactor))
    {
        return;
    }

    APawn* PlayerPawn = Cast<APawn>(Interactor);

    if (!IsValid(PlayerPawn))
    {
        return;
    }

    APlayerController* PC =
        Cast<APlayerController>(PlayerPawn->GetController());

    if (!IsValid(PC))
    {
        return;
    }

    StageSelectWidget = CreateWidget<UStageSelectWidget>(
        PC,
        StageSelectWidgetClass
    );

    if (!IsValid(StageSelectWidget.Get()))
    {
        UE_LOG(
            LogTemp,
            Error,
            TEXT("[StageSelect] Failed To Create Selection Widget")
        );

        return;
    }

    // 이동 중 상호작용해도 캐릭터가 계속 미끄러지지 않게 한다.
    if (UPawnMovementComponent* Movement =
        PlayerPawn->GetMovementComponent())
    {
        Movement->StopMovementImmediately();
    }

    // 선택 창에서 Yes를 누르면 이동 담당 함수로 전달한다.
    StageSelectWidget->OnStageTravelRequested.AddUniqueDynamic(
        this,
        &AStageSelectInteractable::HandleStageTravelRequested
    );

    // NativeConstruct에서 UI 입력과 포커스를 설정한다.
    StageSelectWidget->AddToViewport(30);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[StageSelect] Selection Widget Opened")
    );
}

FText AStageSelectInteractable::GetInteractPrompt_Implementation()
const
{
    return InteractionPrompt;
}


void AStageSelectInteractable::HandleStageTravelRequested(
    FName LevelName)
{
    UGameInstance* GI = GetGameInstance();

    ULoadingTransitionSubsystem* Loading = GI
        ? GI->GetSubsystem<ULoadingTransitionSubsystem>()
        : nullptr;

    const bool bStarted =
        IsValid(Loading) &&
        Loading->BeginStageTravel(
            LevelName,
            LoadingFadeWidgetClass
        );

    if (!bStarted)
    {
        // 목적지·위젯·기존 시스템 준비에 문제가 있으면
        // 선택 화면을 그대로 유지하고 다시 조작할 수 있게 한다.
        if (IsValid(StageSelectWidget.Get()))
        {
            StageSelectWidget->RestoreAfterTravelFailure();
        }

        UE_LOG(
            LogTemp,
            Warning,
            TEXT("[StageSelect] Could Not Start Stage Travel")
        );

        return;
    }

    // 로딩 화면이 표시된 다음 선택 창을 정리한다.
    if (IsValid(StageSelectWidget.Get()))
    {
        StageSelectWidget->RemoveFromParent();
        StageSelectWidget = nullptr;
    }
}
#undef LOCTEXT_NAMESPACE