// A7FieldGuideComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CodexTypes.h"
#include "A7FieldGuideComponent.generated.h"

class UFieldGuideData;
class UTexture2D;

UENUM(BlueprintType)
enum class EA7GuideStage : uint8
{
    None UMETA(DisplayName = "None"),
    StageA UMETA(DisplayName = "Stage A"),
    StageB UMETA(DisplayName = "Stage B")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
    FA7GuideEntryRegisteredEvent,
    FName,
    EntryID
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FA7MonsterKillCountChangedEvent,
    FName,
    EntryID,
    int32,
    KillCount
);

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

    // 이 도감 항목이 속한 스테이지
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field Guide")
    EA7GuideStage Stage = EA7GuideStage::None;

    // 발견한 항목이 목록에서 선택되지 않았을 때 사용하는 이미지.
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Field Guide|Images")
    TObjectPtr<UTexture2D> CollectedIcon = nullptr;

    // 발견한 항목이 목록에서 선택되었을 때 사용하는 이미지.
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Field Guide|Images")
    TObjectPtr<UTexture2D> CollectedSelectedIcon = nullptr;

    // 발견 후 상세 화면에 크게 표시하는 이미지.
    // 목록 아이콘과 별도로 지정한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Field Guide|Images")
    TObjectPtr<UTexture2D> DetailImage = nullptr;

    // 상세 화면에 표시할 보너스 스탯 종류.
    // 이 값을 설정하는 것만으로 실제 능력치가 지급되지는 않는다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Field Guide|Bonus")
    ECodexBonusStatType BonusStatType = ECodexBonusStatType::None;

    // 이 도감 오브젝트를 최초 등록했을 때 증가하는 능력치 수치
    // BonusStatType으로 선택한 스탯 한 종류에만 적용한다.
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
        Category = "Field Guide|Bonus",
        meta = (ClampMin = "0.0"))
    float BonusStatAmount = 0.0f;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROJECT7_API UA7FieldGuideComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UA7FieldGuideComponent();

protected:
    // 게임 시작 시 저장된 도감 기록 자동 복원
    virtual void BeginPlay() override;

public:
    // 도감 항목이 최초 등록되었을 때 발생
    UPROPERTY(BlueprintAssignable, Category = "Field Guide|Events")
    FA7GuideEntryRegisteredEvent OnGuideEntryRegistered;

    // 몬스터 처치 횟수가 변경되었을 때 발생
    UPROPERTY(BlueprintAssignable, Category = "Field Guide|Events")
    FA7MonsterKillCountChangedEvent OnMonsterKillCountChanged;

    // 공통 도감 데이터 에셋
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Field Guide")
    TObjectPtr<UFieldGuideData> FieldGuideData;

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

   // EntryID로 도감 항목의 전체 정보를 가져온다.
   // 찾지 못하면 false를 반환한다.
    UFUNCTION(BlueprintCallable, Category = "Field Guide|Info")
    bool GetGuideEntry(
        FName EntryID,
        FA7GuideEntry& OutEntry
    ) const;

    // 도감 항목의 표시 이름
    UFUNCTION(BlueprintPure, Category = "Field Guide|Info")
    FText GetEntryDisplayName(FName EntryID) const;

    // 도감 항목의 설명
    UFUNCTION(BlueprintPure, Category = "Field Guide|Info")
    FText GetEntryDescription(FName EntryID) const;

    // 도감 항목의 환경 힌트
    UFUNCTION(BlueprintPure, Category = "Field Guide|Info")
    FText GetEntryLocationHint(FName EntryID) const;

    // 도감 항목이 존재하는지 확인
    UFUNCTION(BlueprintPure, Category = "Field Guide|Info")
    bool HasGuideEntry(FName EntryID) const;

    // 현재 등록된 도감 ID 목록 가져오기
    UFUNCTION(BlueprintPure, Category = "Field Guide|Save")
    TArray<FName> GetRegisteredGuideEntries() const;

    // 현재 몬스터 처치 기록 가져오기
    UFUNCTION(BlueprintPure, Category = "Field Guide|Save")
    TMap<FName, int32> GetMonsterGuideKillCounts() const;

    // 저장된 도감 데이터 복원
    UFUNCTION(BlueprintCallable, Category = "Field Guide|Save")
    void RestoreGuideData(
        const TArray<FName>& SavedEntries,
        const TMap<FName, int32>& SavedKillCounts
    );

    // 지정한 스테이지의 도감 등록률 (0~100)
    UFUNCTION(BlueprintPure, Category = "Field Guide|Progress")
    float GetStageCollectionProgress(EA7GuideStage Stage) const;

    // 지정한 스테이지의 전체 도감 항목 수
    UFUNCTION(BlueprintPure, Category = "Field Guide|Progress")
    int32 GetStageTotalEntryCount(EA7GuideStage Stage) const;

    // 지정한 스테이지의 등록된 도감 항목 수
    UFUNCTION(BlueprintPure, Category = "Field Guide|Progress")
    int32 GetStageRegisteredEntryCount(EA7GuideStage Stage) const;

   // 현재 스테이지의 도감 진행률을 GameMode에 전달
   // true: 전달 성공 / false: 전달하지 못함
    UFUNCTION(BlueprintCallable, Category = "Field Guide|Integration")
    bool SyncCurrentStageProgress();
};