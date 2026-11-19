#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimAttackHit.generated.h"

// 공격 몽타주에서 "때리는 순간"에 넣는 알림. 재생되면 몬스터의 PerformAttackHit() 를 호출
UCLASS()
class PROJECT7_API UAnimAttackHit : public UAnimNotify
{
	GENERATED_BODY()

public:

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;
};
