// A7ExplorationComponent.cpp


#include "A7ExplorationComponent.h"
#include "GameFramework/Pawn.h"
#include "A7FieldGuideComponent.h"
#include "A7GuideInteractable.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UA7ExplorationComponent::UA7ExplorationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UA7ExplorationComponent::BeginPlay()
{
    Super::BeginPlay();

    // 같은 Actor에 도감 컴포넌트가 있으면 자동 연결
    if (!FieldGuideComponent)
    {
        FieldGuideComponent = GetOwner()->FindComponentByClass<UA7FieldGuideComponent>();
    }
}

void UA7ExplorationComponent::SetFieldGuideComponent(UA7FieldGuideComponent* InFieldGuideComponent)
{
    FieldGuideComponent = InFieldGuideComponent;
}

bool UA7ExplorationComponent::StartExploration(FName EntryID, AActor* TargetActor)
{
    if (EntryID.IsNone() || !IsValid(TargetActor))
    {
        return false;
    }

    if (!IsValid(FieldGuideComponent))
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] FieldGuideComponent not found"));
        return false;
    }

    // 도감에 없는 항목이면 탐사 불가능
    const FA7GuideEntry* FoundEntry = FieldGuideComponent->GuideEntries.FindByPredicate([EntryID](const FA7GuideEntry& Entry)
            {
                return Entry.EntryID == EntryID;
            }
    );

    if (!FoundEntry)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] Unknown Entry: %s"),
            *EntryID.ToString());

        return false;
    }

    // 몬스터는 도감 등록 방식이 다르므로 추적 제외
    // Interactive / Collectible 항목은 탐사 가능
    if (FoundEntry->Category == EA7GuideCategory::Monster)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] Monster tracking is not enabled"));
        return false;
    }

    // 이미 도감에 등록된 대상이면 탐사 불가능
    if (FieldGuideComponent->IsEntryRegistered(EntryID))
    {
        UE_LOG(LogTemp, Log,TEXT("[Exploration] Entry already registered"));

        return false;
    }

    // 다른 대상을 추적 중이었다면 종료
    if (bIsExploring)
    {
        StopExploration();
    }

    CurrentTargetID = EntryID;
    CurrentTargetActor = TargetActor;
    bIsExploring = true;

    // 탐사 시작 시 이전 범위 상태 초기화
    bInsideSoundRange = false;
    bInsideEffectRange = false;

    // 타이머를 시작하기 전에 월드 확인
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(RangeCheckTimerHandle);

        // 일정 주기로 거리 판정
        World->GetTimerManager().SetTimer(
            RangeCheckTimerHandle,
            this,
            &UA7ExplorationComponent::CheckExplorationRanges,
            FMath::Max(0.01f, RangeCheckInterval),
            true
        );
    }

    // 탐사 시작 직후에도 한 번 검사
    CheckExplorationRanges();

    UE_LOG(LogTemp, Log,TEXT("[Exploration] Started: %s"),
        *EntryID.ToString());

    OnExplorationStarted.Broadcast(CurrentTargetID);

    return true;
}

bool UA7ExplorationComponent::StartExplorationByID(FName EntryID)
{
    if (EntryID.IsNone() || !GetWorld())
    {
        return false;
    }

    AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return false;
    }

    AA7GuideInteractable* NearestTarget = nullptr;
    float NearestDistanceSquared = TNumericLimits<float>::Max();

    // 현재 월드의 도감 조사 오브젝트 검색
    for (TActorIterator<AA7GuideInteractable> It(GetWorld()); It; ++It)
    {
        AA7GuideInteractable* Candidate = *It;

        if (!IsValid(Candidate) ||
            !Candidate->CanInvestigate() ||
            Candidate->EntryID != EntryID)
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared(
            OwnerActor->GetActorLocation(),
            Candidate->GetActorLocation()
        );

        if (DistanceSquared < NearestDistanceSquared)
        {
            NearestDistanceSquared = DistanceSquared;
            NearestTarget = Candidate;
        }
    }

    if (!NearestTarget)
    {
        UE_LOG(LogTemp, Warning,TEXT("[Exploration] No target found for: %s"),
            *EntryID.ToString());
        return false;
    }

    return StartExploration(EntryID, NearestTarget);
}

void UA7ExplorationComponent::StopExploration()
{
    if (!bIsExploring)
    {
        return;
    }

    UE_LOG(LogTemp, Log,TEXT("[Exploration] Stopped: %s"),
        *CurrentTargetID.ToString());

    // 거리 검사 타이머 중지
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(RangeCheckTimerHandle);
    }

    // 활성화된 소리/이펙트 범위 종료 알림
    ResetExplorationRanges();

    bIsExploring = false;
    CurrentTargetID = NAME_None;
    CurrentTargetActor.Reset();

    OnExplorationStopped.Broadcast();
}

bool UA7ExplorationComponent::IsExploring() const
{
    return bIsExploring;
}

FName UA7ExplorationComponent::GetCurrentTargetID() const
{
    return CurrentTargetID;
}

float UA7ExplorationComponent::GetDistanceToTarget() const
{
    const AActor* OwnerActor = GetOwner();
    const AActor* TargetActor = CurrentTargetActor.Get();

    if (!bIsExploring ||
        !IsValid(OwnerActor) ||
        !IsValid(TargetActor))
    {
        return -1.0f;
    }

    return FVector::Dist(
        OwnerActor->GetActorLocation(),
        TargetActor->GetActorLocation()
    );
}

FVector UA7ExplorationComponent::GetDirectionToTarget() const
{
    const AActor* OwnerActor = GetOwner();
    const AActor* TargetActor = CurrentTargetActor.Get();

    if (!bIsExploring ||
        !IsValid(OwnerActor) ||
        !IsValid(TargetActor))
    {
        return FVector::ZeroVector;
    }

    return (
        TargetActor->GetActorLocation() -
        OwnerActor->GetActorLocation()
        ).GetSafeNormal();
}

void UA7ExplorationComponent::CheckExplorationCompletion()
{
    if (!bIsExploring)
    {
        return;
    }

    // 추적 대상이 사라졌다면 종료
    if (!CurrentTargetActor.IsValid())
    {
        StopExploration();
        return;
    }

    // 도감에 등록되었다면 탐사 종료
    if (FieldGuideComponent &&
        FieldGuideComponent->IsEntryRegistered(CurrentTargetID))
    {
        UE_LOG(LogTemp, Log,TEXT("[Exploration] Target registered. Exploration completed."));

        StopExploration();
    }
}

float UA7ExplorationComponent::GetDistanceToTargetMeters() const
{
    const float DistanceCm = GetDistanceToTarget();

    if (DistanceCm < 0.0f)
    {
        return -1.0f;
    }

    // 언리얼 기본 거리 단위: cm
    return DistanceCm / 100.0f;
}

float UA7ExplorationComponent::GetTargetRelativeAngle() const
{
    if (!bIsExploring || !CurrentTargetActor.IsValid())
    {
        return 0.0f;
    }

    const AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return 0.0f;
    }

    // 기본적으로 Actor 회전을 사용
    FRotator ViewRotation = OwnerActor->GetActorRotation();

    // 플레이어 Pawn이라면 컨트롤러의 시점 회전을 우선 사용
    const APawn* OwnerPawn = Cast<APawn>(OwnerActor);

    if (IsValid(OwnerPawn))
    {
        ViewRotation = OwnerPawn->GetViewRotation();
    }

    // 플레이어 위치에서 목표물까지의 방향
    const FVector ToTarget =
        CurrentTargetActor->GetActorLocation()
        - OwnerActor->GetActorLocation();

    // 높이 차이는 제외하고 수평 방향만 계산
    const FVector FlatDirection(
        ToTarget.X,
        ToTarget.Y,
        0.0f
    );

    if (FlatDirection.IsNearlyZero())
    {
        return 0.0f;
    }

    const float TargetYaw = FlatDirection.Rotation().Yaw;

    // -180 ~ +180 범위로 정규화
    return FMath::FindDeltaAngleDegrees(
        ViewRotation.Yaw,
        TargetYaw
    );
}

FString UA7ExplorationComponent::GetTargetCardinalDirection() const
{
    if (!bIsExploring || !CurrentTargetActor.IsValid())
    {
        return TEXT("None");
    }

    const AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return TEXT("None");
    }

    const FVector ToTarget =
        CurrentTargetActor->GetActorLocation()
        - OwnerActor->GetActorLocation();

    const FVector FlatDirection(ToTarget.X, ToTarget.Y, 0.0f);

    if (FlatDirection.IsNearlyZero())
    {
        return TEXT("None");
    }

    // 언리얼 기본 좌표 기준:
    // +X = 북쪽, +Y = 동쪽
    const float Yaw = FlatDirection.Rotation().Yaw;
    const float NormalizedYaw = FRotator::NormalizeAxis(Yaw);

    if (NormalizedYaw >= -22.5f && NormalizedYaw < 22.5f)
        return TEXT("N");

    if (NormalizedYaw >= 22.5f && NormalizedYaw < 67.5f)
        return TEXT("NE");

    if (NormalizedYaw >= 67.5f && NormalizedYaw < 112.5f)
        return TEXT("E");

    if (NormalizedYaw >= 112.5f && NormalizedYaw < 157.5f)
        return TEXT("SE");

    if (NormalizedYaw >= 157.5f || NormalizedYaw < -157.5f)
        return TEXT("S");

    if (NormalizedYaw >= -157.5f && NormalizedYaw < -112.5f)
        return TEXT("SW");

    if (NormalizedYaw >= -112.5f && NormalizedYaw < -67.5f)
        return TEXT("W");

    return TEXT("NW");
}

FString UA7ExplorationComponent::GetFacingCardinalDirection() const
{
    const AActor* OwnerActor = GetOwner();

    if (!IsValid(OwnerActor))
    {
        return TEXT("None");
    }

    FRotator ViewRotation = OwnerActor->GetActorRotation();

    const APawn* OwnerPawn = Cast<APawn>(OwnerActor);

    if (IsValid(OwnerPawn))
    {
        ViewRotation = OwnerPawn->GetViewRotation();
    }

    const float Yaw = FRotator::NormalizeAxis(ViewRotation.Yaw);

    if (Yaw >= -22.5f && Yaw < 22.5f)
        return TEXT("N");

    if (Yaw >= 22.5f && Yaw < 67.5f)
        return TEXT("NE");

    if (Yaw >= 67.5f && Yaw < 112.5f)
        return TEXT("E");

    if (Yaw >= 112.5f && Yaw < 157.5f)
        return TEXT("SE");

    if (Yaw >= 157.5f || Yaw < -157.5f)
        return TEXT("S");

    if (Yaw >= -157.5f && Yaw < -112.5f)
        return TEXT("SW");

    if (Yaw >= -112.5f && Yaw < -67.5f)
        return TEXT("W");

    return TEXT("NW");
}

bool UA7ExplorationComponent::IsInsideSoundRange() const
{
    return bInsideSoundRange;
}

bool UA7ExplorationComponent::IsInsideEffectRange() const
{
    return bInsideEffectRange;
}

void UA7ExplorationComponent::CheckExplorationRanges()
{
    if (!bIsExploring)
    {
        return;
    }

    // 대상이 사라졌거나 도감 등록이 끝났는지 확인
    CheckExplorationCompletion();

    if (!bIsExploring)
    {
        return;
    }

    const float DistanceMeters = GetDistanceToTargetMeters();

    if (DistanceMeters < 0.0f)
    {
        return;
    }

    const bool bNewSoundRange = DistanceMeters <= SoundRangeMeters;

    const bool bNewEffectRange = DistanceMeters <= EffectRangeMeters;

    // 소리 범위 상태 변경
    if (bNewSoundRange != bInsideSoundRange)
    {
        bInsideSoundRange = bNewSoundRange;

        if (bInsideSoundRange)
        {
            UE_LOG(LogTemp, Log, TEXT("[Exploration] Entered sound range"));

            OnSoundRangeEntered.Broadcast();
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("[Exploration] Exited sound range"));

            OnSoundRangeExited.Broadcast();
        }
    }

    // 이벤트에서 탐사가 종료되었을 가능성 확인
    if (!bIsExploring)
    {
        return;
    }

    // 이펙트 범위 상태 변경
    if (bNewEffectRange != bInsideEffectRange)
    {
        bInsideEffectRange = bNewEffectRange;

        if (bInsideEffectRange)
        {
            UE_LOG(LogTemp, Log, TEXT("[Exploration] Entered effect range"));

            OnEffectRangeEntered.Broadcast();
        }
        else
        {
            UE_LOG(LogTemp, Log, TEXT("[Exploration] Exited effect range"));

            OnEffectRangeExited.Broadcast();
        }
    }
}

void UA7ExplorationComponent::ResetExplorationRanges()
{
    if (bInsideSoundRange)
    {
        bInsideSoundRange = false;
        OnSoundRangeExited.Broadcast();
    }

    if (bInsideEffectRange)
    {
        bInsideEffectRange = false;
        OnEffectRangeExited.Broadcast();
    }
}