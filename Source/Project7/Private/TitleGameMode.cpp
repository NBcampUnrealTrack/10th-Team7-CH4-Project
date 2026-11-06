#include "TitleGameMode.h"
#include "TitlePlayerController.h"

// 생성자 구현: 타이틀 레벨에 필요한 기본 설정을 적용.
ATitleGameMode::ATitleGameMode()
{
    // 타이틀에서는 기본 플레이어 캐릭터를 생성하지 않는다.
    DefaultPawnClass = nullptr;

    // 타이틀 전용 컨트롤러를 사용한다.
    PlayerControllerClass = ATitlePlayerController::StaticClass();
}