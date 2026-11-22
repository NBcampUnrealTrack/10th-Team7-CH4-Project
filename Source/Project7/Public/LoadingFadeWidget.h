#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LoadingFadeWidget.generated.h"

class UWidget;
class UWidgetAnimation;

// 시작 또는 종료 연출이 모두 끝났을 때 외부에 알린다.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLoadingFadeFinished);

UCLASS()
class PROJECT7_API ULoadingFadeWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // OP 세 개를 동시에 한 번 재생한다.
    // 모두 끝나면 OnCoverFinished를 호출한다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void PlayCover();

    // 애니메이션 없이 완전히 가려진 상태를 만든다.
    // 도착 맵에서 로딩 화면을 다시 구성할 때 사용한다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void ShowCovered();

    // 맵과 플레이어가 준비된 뒤 외부에서 호출한다.
    // ED 세 개를 동시에 한 번 재생한다.
    UFUNCTION(BlueprintCallable, Category = "Loading|Fade")
    void PlayReveal();

    // OP 세 개가 모두 끝나고 화면이 완전히 가려진 시점.
    UPROPERTY(BlueprintAssignable, Category = "Loading|Events")
    FLoadingFadeFinished OnCoverFinished;

    // ED 세 개가 모두 끝나고 화면 전환이 종료된 시점.
    UPROPERTY(BlueprintAssignable, Category = "Loading|Events")
    FLoadingFadeFinished OnRevealFinished;

    // 로딩을 시작하기 전에 위젯과 애니메이션 연결을 검사한다.
    bool IsTransitionReady() const;

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;

    // 개별 애니메이션의 종료를 받아 전체 완료 여부를 확인한다.
    virtual void OnAnimationFinished_Implementation(
        const UWidgetAnimation* Animation
    ) override;

    // UWidget으로 연결하여 이미지 또는 텍스트의
    // 표시 상태와 Render Opacity를 공통으로 제어한다.
    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> IM_Black_Background;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> IM_Character;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> T_Loading;

    // 시작 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Black_OP;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Character_OP;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_T_Loading_OP;

    // 준비 완료 후 종료 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Black_ED;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Character_ED;

    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_T_Loading_ED;

private:
    enum class EFadePhase : uint8
    {
        None,
        Cover,
        Waiting,
        Reveal,
        Finished
    };

    // 현재 진행 단계를 기록한다.
    EFadePhase CurrentPhase = EFadePhase::None;

    // 현재 단계에서 종료를 기다리는 애니메이션.
    // 세 개의 길이가 달라도 마지막 애니메이션까지 기다린다.
    TSet<const UWidgetAnimation*> PendingAnimations;

    // 상태를 먼저 해제한 뒤 애니메이션을 중단한다.
    // StopAllAnimations에 따른 종료 알림을 무시하기 위함이다.
    void StopCurrentAnimations();

    // 위젯 구성요소가 정상적으로 연결되었는지 확인한다.
    bool HasRequiredWidgets() const;

    // 모든 구성요소를 표시 가능한 상태로 설정한다.
    void PrepareVisibleWidgets();

    // 화면을 완전히 가리고 캐릭터와 글자를 표시한다.
    void ApplyCoveredAppearance();

    // 지정한 애니메이션을 한 번 재생한다.
    void PlayOnce(UWidgetAnimation* Animation);
};