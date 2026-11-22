#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameOverWidget.generated.h"

class UWidgetAnimation;

// 세 애니메이션이 모두 끝났을 때 전달하는 알림.
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FGameOverSequenceFinished);

UCLASS()
class PROJECT7_API UGameOverWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 게임오버 연출을 처음부터 시작한다.
    UFUNCTION(BlueprintCallable, Category = "Game Over")
    void PlayGameOver();

    UPROPERTY(BlueprintAssignable, Category = "Game Over")
    FGameOverSequenceFinished OnSequenceFinished;

protected:
    virtual void OnAnimationFinished_Implementation(
        const UWidgetAnimation* Animation) override;

    // 캐릭터와 GAME OVER 이미지 연출.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Character_OP;

    // 첫 번째 문구 연출.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Coment1_OP;

    // 두 번째 문구 연출.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Coment2_OP;

private:
    // 0: 대기, 1~3: 해당 애니메이션 재생, 4: 완료.
    int32 CurrentStep = 0;

    void PlayCurrentStep();
};