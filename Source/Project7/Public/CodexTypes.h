#pragma once

#include "CoreMinimal.h"
#include "CodexTypes.generated.h"

// 도감 데이터와 상세 위젯이 공통으로 사용하는 보너스 종류.
// 실제 능력치 지급이 아니라 도감에 표시할 종류를 정의한다.
UENUM(BlueprintType)
enum class ECodexBonusStatType : uint8
{
    None    UMETA(DisplayName = "None"),
    Health  UMETA(DisplayName = "Health"),
    Attack  UMETA(DisplayName = "Attack"),
    Defense UMETA(DisplayName = "Defense")
};