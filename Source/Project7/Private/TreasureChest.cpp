#include "TreasureChest.h"
#include "PotionComponent.h"
#include "StatComponent.h"
#include "A7FieldGuideComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

#define LOCTEXT_NAMESPACE "TreasureChest"

ATreasureChest::ATreasureChest()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(SceneRoot);

	LidMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LidMesh"));
	LidMesh->SetupAttachment(SceneRoot);

	InteractPrompt = LOCTEXT("Open", "열기");
}

bool ATreasureChest::CanInteract_Implementation(AActor* Interactor) const
{
	return !bOpened;
}

FText ATreasureChest::GetInteractPrompt_Implementation() const
{
	return InteractPrompt;
}

void ATreasureChest::Interact_Implementation(AActor* Interactor)
{
	if (bOpened || !IsValid(Interactor))
	{
		return;
	}
	bOpened = true;

	// 포션 보상
	if (UPotionComponent* Potion = Interactor->FindComponentByClass<UPotionComponent>())
	{
		if (RewardPotionCapacity > 0)
		{
			Potion->IncreaseCapacity(RewardPotionCapacity, true);
		}
		if (RewardPotions > 0)
		{
			Potion->AddPotion(RewardPotions);
		}
	}

	// 스탯 보상
	if (!FMath::IsNearlyZero(RewardMaxHP) || !FMath::IsNearlyZero(RewardAttack) || !FMath::IsNearlyZero(RewardDefense))
	{
		if (UStatComponent* Stat = Interactor->FindComponentByClass<UStatComponent>())
		{
			Stat->AddExtraBonus(RewardMaxHP, RewardAttack, RewardDefense);
		}
	}

	// 도감 등록
	if (!GuideEntryID.IsNone())
	{
		if (UA7FieldGuideComponent* Guide = Interactor->FindComponentByClass<UA7FieldGuideComponent>())
		{
			Guide->RegisterEntry(GuideEntryID);
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Chest] %s opened by %s"), *GetName(), *Interactor->GetName());

	OnChestOpened(Interactor);
}

#undef LOCTEXT_NAMESPACE
