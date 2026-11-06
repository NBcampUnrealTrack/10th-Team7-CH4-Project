#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EndingPlayerController.generated.h"

// 엔딩 UI, 컷신 진행과 타이틀 복귀 흐름을 조율한다.
UCLASS()
class PROJECT7_API AEndingPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    // 엔딩 레벨의 플레이 시작 시 초기 설정을 적용한다.
    virtual void BeginPlay() override;
};