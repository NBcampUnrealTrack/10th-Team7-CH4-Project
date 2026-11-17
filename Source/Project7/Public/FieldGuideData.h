#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "A7FieldGuideComponent.h"
#include "FieldGuideData.generated.h"

// 도감 항목의 이름, 설명, 분류 등 기본 정보를 보관한다.
// 발견 여부와 처치 횟수는 기존 저장 시스템에서 관리한다.
UCLASS(BlueprintType)
class PROJECT7_API UFieldGuideData : public UDataAsset
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Field Guide")
    TArray<FA7GuideEntry> Entries;
};