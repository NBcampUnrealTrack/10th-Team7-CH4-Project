#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "TreasureChest.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS()
class PROJECT7_API ATreasureChest : public AActor, public IInteractable
{
	GENERATED_BODY()

public:
	ATreasureChest();

	/* ===== IInteractable ===== */
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual FText GetInteractPrompt_Implementation() const override;

	UFUNCTION(BlueprintPure, Category = "Chest")
	bool IsOpened() const { return bOpened; }

protected:
	// BP 에서 뚜껑 회전 / 사운드 / 이펙트 연출
	UFUNCTION(BlueprintImplementableEvent, Category = "Chest")
	void OnChestOpened(AActor* Opener);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	// 뚜껑 (BP 에서 피벗 기준으로 회전시키면 열리는 연출)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> LidMesh;

	/* ===== 보상 ===== */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward", meta = (ClampMin = "0"))
	int32 RewardPotions = 1;

	// 최대 포션 보유 수 증가
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward", meta = (ClampMin = "0"))
	int32 RewardPotionCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward")
	float RewardMaxHP = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward")
	float RewardAttack = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward")
	float RewardDefense = 0.0f;

	// 비워두면 도감 등록 안 함
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest|Reward")
	FName GuideEntryID = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest")
	FText InteractPrompt;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Chest")
	bool bOpened = false;
};
