// A7FieldGuideComponent.cpp

#include "A7FieldGuideComponent.h"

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

    const FA7GuideEntry* FoundEntry = GuideEntries.FindByPredicate(
        [EntryID](const FA7GuideEntry& Entry)
        {
            return Entry.EntryID == EntryID;
        }
    );

    if (FoundEntry == nullptr)
    {
        UE_LOG(LogTemp, Warning,TEXT("[FieldGuide] Unknown Entry: %s"),
            *EntryID.ToString());

        return false;
    }

    // 이미 등록된 항목이면 중복 등록 방지
    if (RegisteredEntries.Contains(EntryID))
    {
        UE_LOG(LogTemp, Log,TEXT("[FieldGuide] Already Registered: %s"),
            *EntryID.ToString());

        return false;
    }

    RegisteredEntries.Add(EntryID);

    UE_LOG(LogTemp, Log,TEXT("[FieldGuide] Registered: %s"),
        *EntryID.ToString());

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
    const FA7GuideEntry* FoundEntry = GuideEntries.FindByPredicate(
        [EntryID](const FA7GuideEntry& Entry)
        {
            return Entry.EntryID == EntryID &&
                Entry.Category == EA7GuideCategory::Monster;
        }
    );

    if (FoundEntry == nullptr)
    {
        UE_LOG(LogTemp, Warning,TEXT("[FieldGuide] Unknown Monster: %s"),
            *EntryID.ToString());

        return;
    }

    int32& KillCount = MonsterKillCounts.FindOrAdd(EntryID);
    ++KillCount;

    // 첫 처치 시 도감 등록
    RegisterEntry(EntryID);

    UE_LOG(LogTemp, Log,TEXT("[FieldGuide] Monster %s Kill Count: %d"),
        *EntryID.ToString(),
        KillCount);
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