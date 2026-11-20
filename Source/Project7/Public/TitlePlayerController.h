#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TitlePlayerController.generated.h"


// 타이틀 UI 클래스의 전방 선언.
// 실제 헤더는 cpp에서 포함하고, 여기서는 클래스 이름만 알린다.
class UTitleWidget;

// 로딩 화면 UI 클래스의 전방 선언.
class ULoadingFadeWidget;

// 이동할 레벨을 나타내는 UWorld 클래스의 전방 선언.
// 헤더 전체를 포함하지 않고 클래스 이름을 사용할 수 있게 한다.
class UWorld;

// 타이틀 화면의 UI 표시와 입력을 관리한다.
UCLASS()
class PROJECT7_API ATitlePlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    // 플레이 시작 시 위젯 생성과 입력 설정을 진행한다.
    virtual void BeginPlay() override;

    // 생성할 타이틀 위젯 클래스.
    // 이후 에디터에서 WBP_Title을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSubclassOf<UTitleWidget> TitleWidgetClass;

    // 실제로 생성한 위젯을 보관한다.
    // UPROPERTY로 관리해서 사용 중인 위젯의 참조를 유지한다.
    UPROPERTY(Transient)
    TObjectPtr<UTitleWidget> TitleWidget;

    // 위젯의 시작 요청을 받아 게임 시작 흐름을 처리한다.
    UFUNCTION()
    void HandleStartRequested();

    // 위젯의 종료 요청을 받아 실제 게임을 종료한다.
    UFUNCTION()
    void HandleQuitRequested();

    // 시작 애니메이션 완료 후 이동할 레벨.
    // BP_TitlePlayerController에서 이동할 레벨 에셋을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSoftObjectPtr<UWorld> InGameLevel;

    // 타이틀에서 사용할 로딩 화면.
    UPROPERTY(EditDefaultsOnly, Category = "Loading")
    TSubclassOf<ULoadingFadeWidget> LoadingFadeWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<ULoadingFadeWidget> LoadingFadeWidget;

    // 화면이 완전히 검게 되면 맵을 이동한다.
    UFUNCTION()
    void HandleLoadingCoverFinished();

    // 중복 이동 요청을 막는다.
    bool bLoadingTransition = false;
};