#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EndingGameMode.generated.h"

// 엔딩 레벨에서 사용할 기본 클래스와 규칙을 설정한다.
UCLASS()
class PROJECT7_API AEndingGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    // 생성자: 엔딩에 필요한 초기 설정을 적용한다.
    AEndingGameMode();
};