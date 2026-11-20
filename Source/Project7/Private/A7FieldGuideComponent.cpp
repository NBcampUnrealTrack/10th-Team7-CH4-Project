// A7FieldGuideComponent.cpp

#include "A7FieldGuideComponent.h"
#include "A7GameMode.h"
#include "A7GameInstance.h"
#include "FieldGuideData.h"
#include "StatComponent.h"
#include "GameFramework/Actor.h"

UA7FieldGuideComponent::UA7FieldGuideComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

// 도감 최초 등록
bool UA7FieldGuideComponent::RegisterEntry(FName EntryID)
{
    if (EntryID.IsNone())
    {
        return false;
    }

    // 실제 도감에 존재하는 ID인지 확인
    const FA7GuideEntry* FoundEntry =
        GuideEntries.FindByPredicate(
            [EntryID](const FA7GuideEntry& Entry)
            {
                return Entry.EntryID == EntryID;
            }
    );

    if (!FoundEntry)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] Unknown EntryID: %s"),
            *EntryID.ToString());

        return false;
    }

    // 이미 등록한 항목이면 중복 등록하지 않음
    if (RegisteredEntries.Contains(EntryID))
    {
        return false;
    }

    // 도감 등록
    RegisteredEntries.Add(EntryID);

    // 현재 등록된 도감 항목들의 스탯 보너스 합계를 계산한다.
   // 몬스터는 보너스 계산에서 제외한다.
    if (AActor* Owner = GetOwner())
    {
        if (UStatComponent* Stat =
            Owner->FindComponentByClass<UStatComponent>())
        {
            float TotalMaxHP = 0.0f;
            float TotalAttack = 0.0f;
            float TotalDefense = 0.0f;

            for (const FA7GuideEntry& Entry : GuideEntries)
            {
                // 등록되지 않은 항목은 제외
                if (!RegisteredEntries.Contains(Entry.EntryID))
                {
                    continue;
                }

                // 몬스터는 보너스 지급 대상이 아님
                if (Entry.Category == EA7GuideCategory::Monster)
                {
                    continue;
                }

                const float Amount =
                    FMath::Max(Entry.BonusStatAmount, 0.0f);

                switch (Entry.BonusStatType)
                {
                case ECodexBonusStatType::Health:
                    TotalMaxHP += Amount;
                    break;

                case ECodexBonusStatType::Attack:
                    TotalAttack += Amount;
                    break;

                case ECodexBonusStatType::Defense:
                    TotalDefense += Amount;
                    break;

                case ECodexBonusStatType::None:
                default:
                    break;
                }
            }

            // 기존 도감 보너스를 누적하지 않고 합계로 교체
            Stat->SetFieldGuideBonuses(
                TotalMaxHP,
                TotalAttack,
                TotalDefense
            );

            UE_LOG(
                LogTemp,
                Log,
                TEXT("[FieldGuide] Bonuses HP=%.1f ATK=%.1f DEF=%.1f"),
                TotalMaxHP,
                TotalAttack,
                TotalDefense
            );
        }
    }

    // GameInstance에도 등록 기록 보관
    if (UWorld* World = GetWorld())
    {
        if (UA7GameInstance* Instance =
            Cast<UA7GameInstance>(World->GetGameInstance()))
        {
            Instance->RememberGuideEntry(EntryID);
        }
    }

    UE_LOG(LogTemp, Log, TEXT("[FieldGuide] Registered: %s"),
        *EntryID.ToString());

    // 도감 최초 등록 이벤트
    OnGuideEntryRegistered.Broadcast(EntryID);

    // 현재 스테이지 진행률 갱신
    SyncCurrentStageProgress();

    return true;
}

// 등록 여부 확인
bool UA7FieldGuideComponent::IsEntryRegistered(FName EntryID) const
{
    return RegisteredEntries.Contains(EntryID);
}

// 전체 수집 대상 종류 수
int32 UA7FieldGuideComponent::GetTotalCollectibleCount() const
{
    TSet<FName> UniqueIDs;

    for (const FA7GuideEntry& Entry : GuideEntries)
    {
        if (Entry.EntryID.IsNone())
        {
            continue;
        }

        // 몬스터는 수집률에서 제외
        if (Entry.Category == EA7GuideCategory::Monster)
        {
            continue;
        }

        if (Entry.bCountsForProgress)
        {
            UniqueIDs.Add(Entry.EntryID);
        }
    }

    return UniqueIDs.Num();
}

// 등록된 수집 대상 종류 수
int32 UA7FieldGuideComponent::GetRegisteredCollectibleCount() const
{
    TSet<FName> UniqueIDs;

    for (const FA7GuideEntry& Entry : GuideEntries)
    {
        if (Entry.EntryID.IsNone())
        {
            continue;
        }

        if (Entry.Category == EA7GuideCategory::Monster)
        {
            continue;
        }

        if (Entry.bCountsForProgress &&
            RegisteredEntries.Contains(Entry.EntryID))
        {
            UniqueIDs.Add(Entry.EntryID);
        }
    }

    return UniqueIDs.Num();
}

// 수집률 계산
float UA7FieldGuideComponent::GetCollectionProgress() const
{
    const int32 TotalCount = GetTotalCollectibleCount();

    if (TotalCount <= 0)
    {
        return 0.0f;
    }

    const int32 RegisteredCount = GetRegisteredCollectibleCount();

    const float Progress =
        (static_cast<float>(RegisteredCount) /
            static_cast<float>(TotalCount)) * 100.0f;

    return FMath::Clamp(Progress, 0.0f, 100.0f);
}

// 몬스터 처치 기록
void UA7FieldGuideComponent::RecordMonsterKill(FName EntryID)
{
    if (EntryID.IsNone())
    {
        return;
    }

    // 도감 항목 검색
    const FA7GuideEntry* FoundEntry =
        GuideEntries.FindByPredicate(
            [EntryID](const FA7GuideEntry& Entry)
            {
                return Entry.EntryID == EntryID;
            }
    );

    if (!FoundEntry)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] Unknown Monster EntryID: %s"),
            *EntryID.ToString());

        return;
    }

    // 몬스터 카테고리만 처치 횟수 기록
    if (FoundEntry->Category != EA7GuideCategory::Monster)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] Entry is not Monster: %s"),
            *EntryID.ToString());

        return;
    }

    // 첫 처치라면 도감에 등록
    if (!RegisteredEntries.Contains(EntryID))
    {
        RegisterEntry(EntryID);
    }

    // 기존 처치 횟수 가져오기
    int32& KillCount = MonsterKillCounts.FindOrAdd(EntryID);

    // 처치 횟수 증가
    ++KillCount;

    // GameInstance에 최신 몬스터 처치 횟수 보관
    if (UWorld* World = GetWorld())
    {
        if (UA7GameInstance* Instance =
            Cast<UA7GameInstance>(World->GetGameInstance()))
        {
            Instance->RememberMonsterKillCount(
                EntryID,
                KillCount
            );
        }
    }

    UE_LOG(LogTemp, Log,
        TEXT("[FieldGuide] Monster %s KillCount: %d"),
        *EntryID.ToString(),
        KillCount);

    // 신규: 몬스터 처치 횟수 변경 이벤트 발생
    OnMonsterKillCountChanged.Broadcast(EntryID, KillCount);
}

// 몬스터 처치 횟수 확인
int32 UA7FieldGuideComponent::GetMonsterKillCount(FName EntryID) const
{
    const int32* FoundCount = MonsterKillCounts.Find(EntryID);

    if (FoundCount == nullptr)
    {
        return 0;
    }

    return *FoundCount;
}

bool UA7FieldGuideComponent::GetGuideEntry(FName EntryID,FA7GuideEntry& OutEntry) const
{
    const FA7GuideEntry* FoundEntry =
        GuideEntries.FindByPredicate(
            [EntryID](const FA7GuideEntry& Entry)
            {
                return Entry.EntryID == EntryID;
            }
    );

    if (!FoundEntry)
    {
        return false;
    }

    OutEntry = *FoundEntry;
    return true;
}

FText UA7FieldGuideComponent::GetEntryDisplayName(FName EntryID) const
{
    FA7GuideEntry FoundEntry;

    if (GetGuideEntry(EntryID, FoundEntry))
    {
        return FoundEntry.DisplayName;
    }

    return FText::GetEmpty();
}

FText UA7FieldGuideComponent::GetEntryDescription(FName EntryID) const
{
    FA7GuideEntry FoundEntry;

    if (GetGuideEntry(EntryID, FoundEntry))
    {
        return FoundEntry.Description;
    }

    return FText::GetEmpty();
}

FText UA7FieldGuideComponent::GetEntryLocationHint(FName EntryID) const
{
    FA7GuideEntry FoundEntry;

    if (GetGuideEntry(EntryID, FoundEntry))
    {
        return FoundEntry.LocationHint;
    }

    return FText::GetEmpty();
}

bool UA7FieldGuideComponent::HasGuideEntry(FName EntryID) const
{
    return GuideEntries.ContainsByPredicate(
        [EntryID](const FA7GuideEntry& Entry)
        {
            return Entry.EntryID == EntryID;
        }
    );
}

TArray<FName> UA7FieldGuideComponent::GetRegisteredGuideEntries() const
{
    return RegisteredEntries.Array();
}

TMap<FName, int32> UA7FieldGuideComponent::GetMonsterGuideKillCounts() const
{
    return MonsterKillCounts;
}

void UA7FieldGuideComponent::RestoreGuideData(
    const TArray<FName>& SavedEntries,
    const TMap<FName, int32>& SavedKillCounts
)
{
    // 기존 등록 상태 초기화
    RegisteredEntries.Empty();
    MonsterKillCounts.Empty();

    // 현재 도감 데이터에 존재하는 ID만 복원
    for (const FName& EntryID : SavedEntries)
    {
        if (HasGuideEntry(EntryID))
        {
            RegisteredEntries.Add(EntryID);
        }
    }

    // 몬스터 처치 기록 복원
    for (const TPair<FName, int32>& Pair : SavedKillCounts)
    {
        FA7GuideEntry Entry;

        if (GetGuideEntry(Pair.Key, Entry) &&
            Entry.Category == EA7GuideCategory::Monster &&
            Pair.Value > 0)
        {
            MonsterKillCounts.Add(Pair.Key, Pair.Value);

            // 처치 기록이 있다면 도감 등록 상태도 유지
            RegisteredEntries.Add(Pair.Key);
        }
    }

    UE_LOG(LogTemp, Log,
        TEXT("[FieldGuide] Restored %d entries, %d monster records"),
        RegisteredEntries.Num(),
        MonsterKillCounts.Num()
    );
}

int32 UA7FieldGuideComponent::GetStageTotalEntryCount(EA7GuideStage Stage) const
{
    if (Stage == EA7GuideStage::None)
    {
        return 0;
    }

    int32 TotalCount = 0;

    for (const FA7GuideEntry& Entry : GuideEntries)
    {
        // 해당 스테이지의 진행률 계산 대상만 포함
        if (Entry.Stage == Stage &&
            Entry.Category != EA7GuideCategory::Monster &&
            Entry.bCountsForProgress)
        {
            ++TotalCount;
        }
    }

    return TotalCount;
}

int32 UA7FieldGuideComponent::GetStageRegisteredEntryCount(EA7GuideStage Stage) const
{
    if (Stage == EA7GuideStage::None)
    {
        return 0;
    }

    int32 RegisteredCount = 0;

    for (const FA7GuideEntry& Entry : GuideEntries)
    {
        if (Entry.Stage == Stage &&
            Entry.Category != EA7GuideCategory::Monster &&
            Entry.bCountsForProgress &&
            RegisteredEntries.Contains(Entry.EntryID))
        {
            ++RegisteredCount;
        }
    }

    return RegisteredCount;
}

float UA7FieldGuideComponent::GetStageCollectionProgress(EA7GuideStage Stage) const
{
    const int32 TotalCount =
        GetStageTotalEntryCount(Stage);

    if (TotalCount <= 0)
    {
        return 0.0f;
    }

    const int32 RegisteredCount =
        GetStageRegisteredEntryCount(Stage);

    return
        (static_cast<float>(RegisteredCount) /
            static_cast<float>(TotalCount)) * 100.0f;
}

bool UA7FieldGuideComponent::SyncCurrentStageProgress()
{
    UWorld* World = GetWorld();

    if (!World)
    {
        return false;
    }

    // 현재 게임의 A7GameMode 가져오기
    AA7GameMode* GameMode =
        Cast<AA7GameMode>(World->GetAuthGameMode());

    if (!GameMode)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] A7GameMode Not Found"));

        return false;
    }

    EA7GuideStage GuideStage = EA7GuideStage::None;

    // GameMode의 스테이지 종류를 도감 스테이지로 변환
    switch (GameMode->CurrentStage)
    {
    case EA7StageType::StageA:
        GuideStage = EA7GuideStage::StageA;
        break;

    case EA7StageType::StageB:
        GuideStage = EA7GuideStage::StageB;
        break;

    default:
        return false;
    }

    // 아직 도감 항목이 설정되지 않은 경우 전달하지 않음
    if (GetStageTotalEntryCount(GuideStage) <= 0)
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] No Entries For Current Stage"));

        return false;
    }

    // 현재 스테이지의 도감 등록률 계산
    const float Progress =
        GetStageCollectionProgress(GuideStage);

    // 현재 스테이지가 Playing 또는 Cleared인지 확인
    if (!GameMode->IsStagePlaying() &&
        !GameMode->IsStageCompleted(GameMode->CurrentStage))
    {
        UE_LOG(LogTemp, Warning, TEXT("[FieldGuide] Stage Is Not Playing"));

        return false;
    }

    // 기존 GameMode의 도감 진행률 처리 함수 호출
    GameMode->ReceiveEncyclopediaProgress(Progress);

    UE_LOG(LogTemp, Log, TEXT("[FieldGuide] Stage Progress Sent: %.1f%%"), Progress);

    return true;
}

void UA7FieldGuideComponent::BeginPlay()
{
    Super::BeginPlay();

    if (FieldGuideData)
    {
        GuideEntries = FieldGuideData->Entries;
    }

    UWorld* World = GetWorld();

    if (!World)
    {
        return;
    }

    UA7GameInstance* Instance =
        Cast<UA7GameInstance>(World->GetGameInstance());

    if (!Instance)
    {
        return;
    }

    Instance->ApplyFieldGuideData(this);

    UE_LOG(
        LogTemp,
        Log,
        TEXT("[FieldGuide] Auto Restore Completed")
    );
}