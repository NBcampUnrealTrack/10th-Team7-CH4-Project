#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "StageSelectInteractable.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UStageSelectWidget;
class ULoadingFadeWidget;

UCLASS()
class PROJECT7_API AStageSelectInteractable
    : public AActor,
    public IInteractable
{
    GENERATED_BODY()

public:
    AStageSelectInteractable();

    // 현재 플레이어가 상호작용할 수 있는지 확인한다.
    virtual bool CanInteract_Implementation(
        AActor* Interactor
    ) const override;

    // 상호작용하면 스테이지 선택 창을 연다.
    virtual void Interact_Implementation(
        AActor* Interactor
    ) override;

    // 기존 상호작용 UI에 표시할 안내 문구.
    virtual FText GetInteractPrompt_Implementation()
        const override;

protected:
    // 기존 InteractionComponent가 감지할 충돌 영역.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
        Category = "Stage Select|Components")
    TObjectPtr<UBoxComponent> InteractionCollision;

    // 성소에서 표시할 오브젝트.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
        Category = "Stage Select|Components")
    TObjectPtr<UStaticMeshComponent> ObjectMesh;

    // WBP_StageSelect를 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|UI")
    TSubclassOf<UStageSelectWidget> StageSelectWidgetClass;

    // 오브젝트 근처에서 표시할 상호작용 문구.
    UPROPERTY(EditAnywhere, Category = "Stage Select|Interaction")
    FText InteractionPrompt;

    // 이 오브젝트를 사용할 성소 맵.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Interaction")
    FName SanctuaryLevelName = TEXT("holyplace");

    // 이동 시 사용할 WBP_LoadingFade를 지정한다.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Loading")
    TSubclassOf<ULoadingFadeWidget> LoadingFadeWidgetClass;

private:
    // 현재 열려 있는 스테이지 선택 창.
    UPROPERTY(Transient)
    TObjectPtr<UStageSelectWidget> StageSelectWidget;

    // 선택 팝업에서 Yes를 누르면 이동 요청을 처리한다.
    UFUNCTION()
    void HandleStageTravelRequested(FName LevelName);
};