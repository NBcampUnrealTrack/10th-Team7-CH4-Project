#pragma once

#include "CoreMinimal.h"
#include "Navigation/NavLinkProxy.h"
#include "JumpNavLink.generated.h"

// 몬스터가 점프해서 건너갈 수 있는 지점에 배치하는 NavLink.
// Smart Link Is Relevant 를 켜고, Smart Link 시작/끝 지점을 NavMesh 위에 맞춰서 사용
UCLASS()
class PROJECT7_API AJumpNavLink : public ANavLinkProxy
{
	GENERATED_BODY()

public:

	AJumpNavLink();

protected:

	virtual void BeginPlay() override;

	// 몬스터가 링크 시작점에 도착하면 호출
	UFUNCTION()
	void HandleSmartLinkReached(AActor* MovingActor, const FVector& DestinationPoint);

	// 점프 궤적 높이 (0에 가까울수록 높게 뜀, 1에 가까울수록 직선에 가까움. 0.5 = 45도)
	UPROPERTY(EditAnywhere, Category = "Jump", meta = (ClampMin = "0.1", ClampMax = "0.9"))
	float ArcParam = 0.5f;
};
