#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PotionComponent.generated.h"

class UPlayerHealthComponent;

// 남은 개수 / 최대 개수 변경  -> UBasicHUDWidget::SetPotionState(Remaining, Capacity)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPotionStateChanged, int32, Remaining, int32, Capacity);
// 포션 사용 성공          -> UBasicHUDWidget::NotifyPotionUsed(RemainingAfterUse)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPotionUsed, int32, RemainingAfterUse);
// 포션 사용 실패 (이유 텍스트) -> PotionMessageWidget 에 "포션이 없습니다" 등 표시
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPotionUseFailed, const FText&, Reason);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UPotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPotionComponent();

	UPROPERTY(BlueprintAssignable, Category = "Potion|Events")
	FOnPotionStateChanged OnPotionStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Potion|Events")
	FOnPotionUsed OnPotionUsed;

	UPROPERTY(BlueprintAssignable, Category = "Potion|Events")
	FOnPotionUseFailed OnPotionUseFailed;

	// 지금 마실 수 있는지 (개수, 체력 가득 여부 확인). 안 되면 OutReason 에 이유.
	UFUNCTION(BlueprintCallable, Category = "Potion")
	bool CanUsePotion(FText& OutReason) const;

	// 실패 이유를 UI 로 알린다 (캐릭터가 CanUsePotion 실패 시 호출)
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void NotifyUseFailed(const FText& Reason);

	// 포션 1개 소모 + 천천히 회복 시작. 성공하면 true.
	UFUNCTION(BlueprintCallable, Category = "Potion")
	bool UsePotion();

	// 포션 획득 (최대 개수를 넘지 않음)
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void AddPotion(int32 Amount = 1);

	// 최대 보유 개수 증가 (HUD 슬롯 6칸까지)
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void IncreaseCapacity(int32 Amount = 1, bool bAlsoFill = true);

	// 가득 채우기 (부활 / 체크포인트 등)
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void RefillPotions();

	// 저장된 포션 최대 보유량과 남은 수량 복원
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void RestorePotionState(int32 NewCapacity, int32 NewRemaining);

	UFUNCTION(BlueprintPure, Category = "Potion") int32 GetRemaining() const { return Remaining; }
	UFUNCTION(BlueprintPure, Category = "Potion") int32 GetCapacity() const { return Capacity; }

	// 현재 HUD 에 상태를 다시 보내고 싶을 때 (HUD 가 늦게 생성된 경우 등)
	UFUNCTION(BlueprintCallable, Category = "Potion")
	void BroadcastState();

protected:
	virtual void BeginPlay() override;

	// 시작 시 최대 보유 개수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion", meta = (ClampMin = "0", ClampMax = "6"))
	int32 Capacity = 0;

	// 시작 시 보유 개수
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion", meta = (ClampMin = "0", ClampMax = "6"))
	int32 StartCount = 0;

	// HUD 슬롯 수 (BasicHUDWidget 이 6칸)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion", meta = (ClampMin = "1"))
	int32 MaxCapacityLimit = 6;

	// 회복량 = 최대체력 x HealPercentOfMaxHP + HealFlat
	//  -> 도감 보너스로 최대체력이 늘어도 포션 효율이 떨어지지 않도록 비율로 계산
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion|Heal", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HealPercentOfMaxHP = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion|Heal", meta = (ClampMin = "0.0"))
	float HealFlat = 0.0f;

	// 몇 초에 걸쳐 차오를지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion|Heal", meta = (ClampMin = "0.0"))
	float HealDuration = 3.0f;

	// 체력이 가득할 때도 마실 수 있게 할지
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion")
	bool bAllowUseAtFullHP = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Potion")
	int32 Remaining = 0;

private:
	UPlayerHealthComponent* GetHealth() const;
};
