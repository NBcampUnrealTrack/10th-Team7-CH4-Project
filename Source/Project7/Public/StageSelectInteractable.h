#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "StageSelectInteractable.generated.h"

class UBoxComponent;
class UStaticMeshComponent;
class UStageSelectWidget;

UCLASS()
class PROJECT7_API AStageSelectInteractable
    : public AActor,
    public IInteractable
{
    GENERATED_BODY()

public:
    AStageSelectInteractable();

    virtual bool CanInteract_Implementation(
        AActor* Interactor
    ) const override;

    virtual void Interact_Implementation(
        AActor* Interactor
    ) override;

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

    UPROPERTY(EditAnywhere, Category = "Stage Select|Interaction")
    FText InteractionPrompt;

    // 이 오브젝트를 사용할 성소 맵.
    UPROPERTY(EditDefaultsOnly, Category = "Stage Select|Interaction")
    FName SanctuaryLevelName = TEXT("holyplace");

private:
    UPROPERTY(Transient)
    TObjectPtr<UStageSelectWidget> StageSelectWidget;
};