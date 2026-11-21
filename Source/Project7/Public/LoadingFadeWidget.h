#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LoadingFadeWidget.generated.h"

class UImage;
class UWidgetAnimation;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLoadingFadeFinished);

UCLASS()
class PROJECT7_API ULoadingFadeWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 현재 화면을 검게 가린다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void PlayCover();

    // 맵 이동 후 검은 화면을 즉시 유지할 때 사용한다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void ShowCovered();

    // 준비된 플레이 화면을 보여준다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void PlayReveal();

    // 화면이 완전히 검게 된 시점.
    UPROPERTY(BlueprintAssignable, Category = "Loading|Events")
    FLoadingFadeFinished OnCoverFinished;

    // 종료 애니메이션 세 개가 모두 끝난 시점.
    UPROPERTY(BlueprintAssignable, Category = "Loading|Events")
    FLoadingFadeFinished OnRevealFinished;

protected:
    virtual void OnAnimationFinished_Implementation(
        const UWidgetAnimation* Animation
    ) override;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UImage> IM_Black_Background;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Black_OP;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Character_Idle_Ed;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Black_ED;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_T_Loading_ED;

private:
    void CheckRevealFinished();

    bool bCoverPlaying = false;
    bool bRevealPlaying = false;

    bool bCharacterFinished = false;
    bool bBlackFinished = false;
    bool bTextFinished = false;
};