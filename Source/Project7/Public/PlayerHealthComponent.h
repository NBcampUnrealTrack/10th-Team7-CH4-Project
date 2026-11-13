#pragma once

#include "CoreMinimal.h"
#include "HealthComponent.h"
#include "PlayerHealthComponent.generated.h"

// 천천히 회복 시작 / 끝 (체력바 반짝임 등 연출용)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHealOverTimeStateChanged, bool, bIsHealing);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UPlayerHealthComponent : public UHealthComponent
{
	GENERATED_BODY()

public:
	UPlayerHealthComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(BlueprintAssignable, Category = "Health|Events")
	FOnHealOverTimeStateChanged OnHealOverTimeStateChanged;

	/* ================= 천천히 회복 ================= */

	// Amount 만큼을 Duration 초에 걸쳐 천천히 회복한다.
	// 회복 중에 또 호출하면 남은 양에 더해지고, 다시 Duration 초에 걸쳐 나눠서 회복한다.
	UFUNCTION(BlueprintCallable, Category = "Health|Heal")
	void StartHealOverTime(float Amount, float Duration);

	UFUNCTION(BlueprintCallable, Category = "Health|Heal")
	void CancelHealOverTime();

	UFUNCTION(BlueprintPure, Category = "Health|Heal")
	bool IsHealingOverTime() const { return PendingHeal > 0.0f; }

	// 앞으로 더 차오를 체력 양 (체력바에 "회복 예정" 구간 표시용)
	UFUNCTION(BlueprintPure, Category = "Health|Heal")
	float GetPendingHeal() const { return PendingHeal; }

	/* ================= 최대체력 보너스 ================= */

	// 최대체력 = BP 에 설정한 MaxHP(기본값) + Bonus
	// 최대체력이 늘어나면 늘어난 만큼 현재 체력도 채워준다.
	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetBonusMaxHP(float Bonus);

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetBaseMaxHP() const { return BaseMaxHP; }

	/* ================= 부활 ================= */

	// 사망 상태 해제 + 체력을 최대체력 x HPRatio 로
	UFUNCTION(BlueprintCallable, Category = "Health")
	void Revive(float HPRatio = 1.0f);

protected:
	virtual void BeginPlay() override;

private:
	void BroadcastHealthChanged(float OldHP);

	// BP 에서 설정한 MaxHP (보너스 적용 전 기본값)
	float BaseMaxHP = 0.0f;
	bool bBaseMaxHPCaptured = false;

	// 천천히 회복: 남은 회복량과 초당 회복량
	float PendingHeal = 0.0f;
	float HealPerSecond = 0.0f;
};
