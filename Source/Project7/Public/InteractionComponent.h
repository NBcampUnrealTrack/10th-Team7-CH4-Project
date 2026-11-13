#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

// 포커스 대상 변경 (NewTarget 이 nullptr 이면 안내 UI 숨기기)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractFocusChanged, AActor*, NewTarget, const FText&, Prompt);
// 상호작용 실행됨
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteracted, AActor*, Target);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnInteractFocusChanged OnFocusChanged;

	UPROPERTY(BlueprintAssignable, Category = "Interaction|Events")
	FOnInteracted OnInteracted;

	// 현재 포커스된 대상
	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	// 대상이 지금 상호작용 가능한지
	UFUNCTION(BlueprintPure, Category = "Interaction")
	bool IsInteractable(AActor* Target) const;

	// 대상과 상호작용 실행. 성공하면 true.
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool InteractWith(AActor* Target);

	// 검색 일시 정지 (사망, 컷신 등)
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetSearchEnabled(bool bEnabled);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 검색 반경 (cm). 여자아이~청소년 체형 기준 팔 길이 + 여유
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "10.0"))
	float SearchRadius = 180.0f;

	// 검색 주기 (초)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.02"))
	float SearchInterval = 0.1f;

	// 정면에서 몇 도까지 인정할지 (90 = 앞쪽 반원)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxAngleDegrees = 100.0f;

	// 검색 범위 디버그 표시
	UPROPERTY(EditAnywhere, Category = "Interaction|Debug")
	bool bDrawDebug = false;

	// AA7GuideInteractable 용 기본 안내 문구
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FText GuideInteractPrompt;

private:
	void SearchForInteractable();
	void SetFocusedActor(AActor* NewTarget);
	FText GetPromptFor(AActor* Target) const;

	TWeakObjectPtr<AActor> FocusedActor;
	FTimerHandle SearchTimerHandle;
};
