#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CodexMiniMessageWidget.generated.h"

class UA7FieldGuideComponent;
class UWidgetAnimation;

UCLASS()
class PROJECT7_API UCodexMiniMessageWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    // 필요할 때 외부에서도 실제 플레이어의 도감 기록을 연결할 수 있다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Mini Message")
    void SetFieldGuideComponent(
        UA7FieldGuideComponent* NewComponent
    );

    // 메시지 한 회를 예약한다.
    // 이미 표시 중이면 현재 애니메이션 종료 후 이어서 재생한다.
    UFUNCTION(BlueprintCallable, Category = "Codex|Mini Message")
    void ShowMessage();

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // 등장·유지·사라짐이 모두 포함된 기존 애니메이션.
    UPROPERTY(Transient, meta = (BindWidgetAnim))
    TObjectPtr<UWidgetAnimation> AN_Message_CodexMiniOP;

private:
    // 현재 플레이어의 실제 도감 등록 기록.
    UPROPERTY(Transient)
    TObjectPtr<UA7FieldGuideComponent> FieldGuideComponent;

    // 최초 도감 등록 이벤트를 받는다.
    UFUNCTION()
    void HandleGuideEntryRegistered(FName EntryID);

    // 등장부터 사라짐까지 한 회 재생이 끝났을 때 호출된다.
    UFUNCTION()
    void HandleMessageFinished();

    void PlayNextMessage();

    // 아직 재생하지 않은 알림 수.
    int32 PendingMessageCount = 0;

    bool bMessagePlaying = false;
    bool bWidgetReady = false;
};