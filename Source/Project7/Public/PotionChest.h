#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "PotionChest.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UA7GameInstance;

UCLASS()
class PROJECT7_API APotionChest : public AActor, public IInteractable
{
    GENERATED_BODY()

public:
    APotionChest();

    virtual bool CanInteract_Implementation(
        AActor* Interactor) const override;

    virtual void Interact_Implementation(
        AActor* Interactor) override;

    virtual FText GetInteractPrompt_Implementation() const override;

    // 저장된 상자 기록을 기준으로 현재 상자 상태 갱신
    void RefreshChestFromSave();

protected:
    virtual void BeginPlay() override;

    // 캐릭터의 기존 상호작용 검색에 잡히는 충돌 영역.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
    TObjectPtr<UBoxComponent> ChestCollision;

    // 상자 외형. 기존 BP의 ChestMesh와 이름 충돌을 피한다.
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chest")
    TObjectPtr<USkeletalMeshComponent> TreasureMesh;

    // 닫힌 상태에서 열린 상태로 끝나는 애니메이션.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Chest")
    TObjectPtr<UAnimSequence> OpenAnimation;

    // 플레이어 중심에서 상자 충돌 표면까지 허용할 거리(cm).
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chest",
        meta = (ClampMin = "0.0", Units = "cm"))
    float InteractionDistance = 100.0f;

    // 레벨에 배치된 각 상자마다 고유 ID 지정
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Chest|Save")
    FName ChestID = NAME_None;

    // 현재 플레이 중 중복 보상을 방지한다.dl
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Chest")
    bool bChestOpened = false;

private:
    UA7GameInstance* GetA7GameInstance() const;

    // 저장 기록에 있는 상자를 열린 상태로 표시
    void RestoreOpenedState(); 

    //임시 저장 테스트
};