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

    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSubclassOf<UTitleWidget> TitleWidgetClass;

    UPROPERTY(Transient)
    TObjectPtr<UTitleWidget> TitleWidget;

    // New Start로 이동할 성소 맵.
    UPROPERTY(EditDefaultsOnly, Category = "Title")
    TSoftObjectPtr<UWorld> InGameLevel;

    UPROPERTY(EditDefaultsOnly, Category = "Loading")
    TSubclassOf<ULoadingFadeWidget> LoadingFadeWidgetClass;

    UFUNCTION()
    void HandleStartRequested();

    UFUNCTION()
    void HandleContinueRequested();

    UFUNCTION()
    void HandleQuitRequested();

private:
    // 요청 결과에 따라 타이틀을 제거하거나 입력을 복구한다.
    void FinishTitleRequest(bool bStarted);

    bool bLoadingTransition = false;
};