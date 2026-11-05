#include "MonsterBase.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"



AMonsterBase::AMonsterBase()
{

	PrimaryActorTick.bCanEverTick = true;

	//김성민- 레벨에 임의로 배치하거나 스폰 시켰을때 AI 컨트롤러가 자동으로 부착된다네요
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();

}


void AMonsterBase::BeginPlay()
{
	Super::BeginPlay();

}

void AMonsterBase::UpdateAI()
{
}

void AMonsterBase::MoveRandomPoint()
{
}

APawn* AMonsterBase::FindNearestPlayer(float& OutDistance) const
{
	return nullptr;
}

