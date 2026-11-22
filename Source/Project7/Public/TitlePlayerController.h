#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TitlePlayerController.generated.h"

class UTitleWidget;
class ULoadingFadeWidget;
class UWorld;

UCLASS()
class PROJECT7_API ATitlePlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    // WBP_Title을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSubclassOf<UTitleWidget> TitleWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<UTitleWidget> TitleWidget;

    // 새 게임을 시작할 성소 맵을 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSoftObjectPtr<UWorld> InGameLevel;

    // 공통 로딩에 사용할 WBP_LoadingFade를 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Loading")
    TSubclassOf<ULoadingFadeWidget> LoadingFadeWidgetClass;

    UFUNCTION()
    void HandleStartRequested();

    UFUNCTION()
    void HandleQuitRequested();

    // 시작 요청 중복 실행을 막는다.
    bool bLoadingTransition = false;
};