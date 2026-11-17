#include "JumpNavLink.h"
#include "MonsterBase.h"

AJumpNavLink::AJumpNavLink()
{
	// 기본으로 들어있는 Point Link 는 점프 없이 걸어서 통과하려고 하므로 제거 (Smart Link만 사용)
	PointLinks.Empty();
}

void AJumpNavLink::BeginPlay()
{
	Super::BeginPlay();

	OnSmartLinkReached.AddUniqueDynamic(this, &AJumpNavLink::HandleSmartLinkReached);
}

void AJumpNavLink::HandleSmartLinkReached(AActor* MovingActor, const FVector& DestinationPoint)
{
	if (AMonsterBase* Monster = Cast<AMonsterBase>(MovingActor))
	{
		// 점프 후 착지하면 Monster 가 ResumePathFollowing 호출
		Monster->StartLinkJump(this, DestinationPoint, ArcParam);
	}
	else
	{
		// 몬스터가 아니면 점프 없이 경로 이동만 재개
		ResumePathFollowing(MovingActor);
	}
}
