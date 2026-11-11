// A7FieldGuideComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "A7FieldGuideComponent.generated.h"

// 도감 항목 종류
UENUM(BlueprintType)
enum class EA7GuideCategory : uint8
{
    Interactive UMETA(DisplayName = "Interactive Object"),
    Collectible UMETA(DisplayName = "Field Collectible"),
    Monster UMETA(DisplayName = "Monster")
};

// 도감 항목 데이터
USTRUCT(BlueprintType)
struct FA7GuideEntry
{
    GENERATED_BODY()

    // 도감 항목 고유 ID
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    FName EntryID = NAME_None;

    // 도감에 표시할 이름
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    FText DisplayName;

    // 도감 설명
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    FText Description;

    // 위치 힌트
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    FText LocationHint;

    // 도감 항목 종류
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    EA7GuideCategory Category = EA7GuideCategory::Interactive;

    // 수집률 계산에 포함할지
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    bool bCountsForProgress = true;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UA7FieldGuideComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UA7FieldGuideComponent();

    // 현재 컴포넌트가 관리하는 도감 항목 목록
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Field Guide")
    TArray<FA7GuideEntry> GuideEntries;

    // 등록된 도감 ID 목록
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Field Guide")
    TSet<FName> RegisteredEntries;

    // 몬스터별 누적 처치 횟수
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Field Guide")
    TMap<FName, int32> MonsterKillCounts;

    // 도감 최초 등록
    UFUNCTION(BlueprintCallable, Category = "Field Guide")
    bool RegisterEntry(FName EntryID);

    // 이미 등록된 도감인지 확인
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    bool IsEntryRegistered(FName EntryID) const;

    // 수집률 반환 (0~100)
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    float GetCollectionProgress() const;

    // 등록된 수집 대상 종류 수
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    int32 GetRegisteredCollectibleCount() const;

    // 전체 수집 대상 종류 수
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    int32 GetTotalCollectibleCount() const;

    // 몬스터 처치 기록
    UFUNCTION(BlueprintCallable, Category = "Field Guide")
    void RecordMonsterKill(FName EntryID);

    // 몬스터 누적 처치 횟수 확인
    UFUNCTION(BlueprintPure, Category = "Field Guide")
    int32 GetMonsterKillCount(FName EntryID) const;
};