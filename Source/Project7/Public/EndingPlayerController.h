#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "EndingPlayerController.generated.h"

// 엔딩 UI 클래스의 전방 선언.
// 실제 헤더는 cpp에서 포함한다.
class UEndingWidget;

// 돌아갈 레벨을 지정하기 위한 클래스의 전방 선언.
class UWorld;

// 엔딩 UI 생성과 타이틀 복귀 흐름을 조율한다.
// 이후 배경 컷신 제어도 이 클래스에 연결한다.
UCLASS()
class PROJECT7_API AEndingPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    // 엔딩 UI를 생성하고 이벤트와 입력을 설정한다.
    virtual void BeginPlay() override;

    // 에디터에서 WBP_Ending을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Ending")
    TSubclassOf<UEndingWidget> EndingWidgetClass;

    // 실제 생성한 엔딩 위젯을 보관한다.
    UPROPERTY(Transient)
    TObjectPtr<UEndingWidget> EndingWidget;

    // 엔딩 완료 또는 스킵 후 돌아갈 타이틀 레벨.
    // 에디터에서 L_Title을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Ending")
    TSoftObjectPtr<UWorld> TitleLevel;

    // 크레딧과 마무리 연출이 모두 완료되면 호출된다.
    UFUNCTION()
    void HandleEndingFinished();

    // 스킵 버튼 클릭 요청을 받으면 호출된다.
    UFUNCTION()
    void HandleSkipRequested();

    // 엔딩 UI를 정리하고 타이틀 레벨로 이동한다.
    void ReturnToTitle();

    // 완료와 스킵 요청으로 이동이 중복 실행되는 것을 막는다.
    bool bIsReturningToTitle = false;
};