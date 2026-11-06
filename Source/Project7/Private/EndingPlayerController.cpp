#include "EndingPlayerController.h"

// 엔딩 화면에서 사용할 입력을 설정한다.
void AEndingPlayerController::BeginPlay()
{
    // 부모 컨트롤러의 기본 시작 처리를 먼저 실행한다.
    Super::BeginPlay();

    // 이 컴퓨터에서 입력을 받는 컨트롤러에만 적용한다.
    if (!IsLocalController())
    {
        return;
    }

    // 스킵 버튼을 클릭할 수 있도록 마우스 커서를 표시한다.
    bShowMouseCursor = true;

    // 캐릭터 조작 대신 UI에서 입력을 처리한다.
    FInputModeUIOnly InputMode;
    SetInputMode(InputMode);
}