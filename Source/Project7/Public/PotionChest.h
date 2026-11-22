#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable.h"
#include "PotionChest.generated.h"

class UBoxComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class UA7GameInstance;
class UPotionMessageWidget;
class APlayerController;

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

    // 포션 획득 메시지로 사용할 WBP_MessagePotion을 지정한다.
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Chest|UI")
    TSubclassOf<UPotionMessageWidget> PotionMessageWidgetClass;

    // 레벨 이동 등으로 상자가 제거될 때 메시지도 정리한다.
    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

private:
    UA7GameInstance* GetA7GameInstance() const;

    // 저장 기록에 있는 상자를 열린 상태로 표시
    void RestoreOpenedState(); 

    //임시 저장 테스트

        // 현재 표시 중인 획득 메시지.
    UPROPERTY(Transient)
    TObjectPtr<UPotionMessageWidget> PotionMessageWidget;

    // 메시지를 표시한 플레이어 컨트롤러.
    TWeakObjectPtr<APlayerController> MessageController;

    // 이 메시지에서 직접 일시정지했는지 기록한다.
    bool bPausedByPotionMessage = false;

    // 획득에 성공했을 때 증가 전·후 보유량을 표시한다.
    void ShowPotionMessage(
        AActor* Interactor,
        int32 PreviousCapacity,
        int32 NewCapacity
    );

    // 퇴장 애니메이션이 모두 끝났을 때 호출된다.
    UFUNCTION()
    void HandlePotionMessageClosed();

    // 메시지 제거 및 입력 복원.
    void CleanupPotionMessage(bool bRestoreGameplay);
};