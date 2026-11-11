// A7GuideInteractable.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "A7GuideInteractable.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UA7FieldGuideComponent;
class UA7ExplorationComponent;

UCLASS()
class PROJECT7_API AA7GuideInteractable : public AActor
{
    GENERATED_BODY()

public:
    AA7GuideInteractable();

    // 오브젝트가 어떤 도감 항목인지 나타내는 ID
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Field Guide")
    FName EntryID = NAME_None;

    // 조사 가능한 상태인지
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    bool bCanInvestigate = true;

    // 조사 성공 시 발생하는 블루프린트 이벤트
    UFUNCTION(BlueprintImplementableEvent, Category = "Field Guide")
    void OnInvestigationSucceeded();

    // 이미 등록한 오브젝트를 다시 조사했을 때
    UFUNCTION(BlueprintImplementableEvent, Category = "Field Guide")
    void OnAlreadyRegistered();

    // 조사 실행
    UFUNCTION(BlueprintCallable, Category = "Field Guide")
    bool Investigate(AActor* Investigator);

    // 현재 조사 가능한지 확인
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    bool CanInvestigate() const;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> SceneRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<UStaticMeshComponent> ObjectMesh;
};
