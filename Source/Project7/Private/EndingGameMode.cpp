#include "EndingGameMode.h"

// 엔딩 레벨에 필요한 기본 설정을 적용한다.
AEndingGameMode::AEndingGameMode()
{
    // 조작용 플레이어 캐릭터가 자동 생성되지 않도록 한다.
    // 컷신용 캐릭터는 별도로 레벨에 배치할 수 있다.
    DefaultPawnClass = nullptr;
}