#include "InteractionComponent.h"
#include "Interactable.h"
#include "A7GuideInteractable.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "TimerManager.h"
#include "DrawDebugHelpers.h"
#include "A7FieldGuideComponent.h"

#define LOCTEXT_NAMESPACE "Interaction"

UInteractionComponent::UInteractionComponent()
{
	// Tick 대신 타이머로 0.1초마다 검색 (매 프레임 검색할 필요 없음)
	PrimaryComponentTick.bCanEverTick = false;

	GuideInteractPrompt = LOCTEXT("Investigate", "조사하기");
}

void UInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	SetSearchEnabled(true);
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetSearchEnabled(false);
	Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::SetSearchEnabled(bool bEnabled)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (bEnabled)
	{
		World->GetTimerManager().SetTimer(SearchTimerHandle, this,
			&UInteractionComponent::SearchForInteractable, SearchInterval, true);
	}
	else
	{
		World->GetTimerManager().ClearTimer(SearchTimerHandle);
		SetFocusedActor(nullptr);
	}
}

// 현재 플레이어가 실제로 상호작용할 수 있는 대상인지 확인한다.
bool UInteractionComponent::IsInteractable(AActor* Target) const
{
	AActor* OwnerActor = GetOwner();

	if (!IsValid(OwnerActor) ||
		!IsValid(Target) ||
		Target == OwnerActor)
	{
		return false;
	}

	// 도감 조사 오브젝트는 등록 여부를 먼저 확인한다.
	// 인터페이스도 구현한 오브젝트가 이 검사를 건너뛰지 않게 한다.
	if (const AA7GuideInteractable* Guide =
		Cast<AA7GuideInteractable>(Target))
	{
		if (!Guide->CanInvestigate())
		{
			return false;
		}

		const UA7FieldGuideComponent* FieldGuide =
			OwnerActor->FindComponentByClass<UA7FieldGuideComponent>();

		// 도감 정보가 없거나 이미 등록한 대상이면 안내하지 않는다.
		if (!IsValid(FieldGuide) ||
			!FieldGuide->HasGuideEntry(Guide->EntryID) ||
			FieldGuide->IsEntryRegistered(Guide->EntryID))
		{
			return false;
		}

		// BP에서 추가 상호작용 조건을 설정했다면 함께 확인한다.
		if (Target->GetClass()->ImplementsInterface(
			UInteractable::StaticClass()))
		{
			return IInteractable::Execute_CanInteract(
				Target,
				OwnerActor
			);
		}

		return true;
	}

	// 상자 등 다른 상호작용 대상은 기존 조건을 유지한다.
	if (Target->GetClass()->ImplementsInterface(
		UInteractable::StaticClass()))
	{
		return IInteractable::Execute_CanInteract(
			Target,
			OwnerActor
		);
	}

	return false;
}

FText UInteractionComponent::GetPromptFor(AActor* Target) const
{
	if (!IsValid(Target))
	{
		return FText::GetEmpty();
	}

	if (Target->GetClass()->ImplementsInterface(UInteractable::StaticClass()))
	{
		return IInteractable::Execute_GetInteractPrompt(Target);
	}

	return GuideInteractPrompt;
}

void UInteractionComponent::SearchForInteractable()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return;
	}

	const FVector Origin = Owner->GetActorLocation();

	// 구 범위 안의 모든 오브젝트 검색 (스태틱/다이나믹/폰/물리 오브젝트 전부)
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_PhysicsBody);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(InteractionSearch), false, Owner);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(SearchRadius), QueryParams);

	if (bDrawDebug)
	{
		DrawDebugSphere(World, Origin, SearchRadius, 16, FColor::Cyan, false, SearchInterval);
	}

	// 점수 계산: 가까울수록 + 정면일수록 높음
	const FVector Forward = Owner->GetActorForwardVector();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(MaxAngleDegrees));

	AActor* BestActor = nullptr;
	float BestScore = -FLT_MAX;
	TSet<AActor*> Checked;

	for (const FOverlapResult& Result : Overlaps)
	{
		AActor* Candidate = Result.GetActor();
		if (!Candidate || Checked.Contains(Candidate))
		{
			continue;   // 한 액터에 컴포넌트가 여러 개면 중복으로 잡히므로 한 번만
		}
		Checked.Add(Candidate);

		if (!IsInteractable(Candidate))
		{
			continue;
		}

		FVector ToTarget = Candidate->GetActorLocation() - Origin;
		ToTarget.Z = 0.0f;
		const float Distance = ToTarget.Size();
		const float Dot = Distance > KINDA_SMALL_NUMBER
			? FVector::DotProduct(Forward, ToTarget / Distance)
			: 1.0f;

		if (Dot < MinDot)
		{
			continue;   // 등 뒤에 있는 건 제외
		}

		// 거리 점수(0~1) 와 각도 점수(-1~1) 를 섞는다
		const float DistanceScore = 1.0f - FMath::Clamp(Distance / SearchRadius, 0.0f, 1.0f);
		const float Score = DistanceScore + Dot * 0.5f;

		if (Score > BestScore)
		{
			BestScore = Score;
			BestActor = Candidate;
		}
	}

	SetFocusedActor(BestActor);
}

void UInteractionComponent::SetFocusedActor(AActor* NewTarget)
{
	if (FocusedActor.Get() == NewTarget)
	{
		return;   // 같은 대상이면 이벤트를 다시 보내지 않는다
	}

	FocusedActor = NewTarget;
	OnFocusChanged.Broadcast(NewTarget, GetPromptFor(NewTarget));
}

bool UInteractionComponent::InteractWith(AActor* Target)
{
	if (!IsInteractable(Target))
	{
		return false;
	}

	bool bSuccess = false;

	if (Target->GetClass()->ImplementsInterface(UInteractable::StaticClass()))
	{
		IInteractable::Execute_Interact(Target, GetOwner());
		bSuccess = true;
	}
	else if (AA7GuideInteractable* Guide = Cast<AA7GuideInteractable>(Target))
	{
		// 도감 등록은 팀원 코드(Investigate)가 처리한다
		bSuccess = Guide->Investigate(GetOwner());
	}

	if (bSuccess)
	{
		OnInteracted.Broadcast(Target);
	}

	// 상호작용 후 상태가 바뀌었을 수 있으니 (상자가 열림 등) 바로 다시 검색
	//  -> 더 이상 상호작용 불가하면 다른 대상 또는 nullptr 로 바뀌면서 UI 가 갱신된다
	SearchForInteractable();

	return bSuccess;
}

#undef LOCTEXT_NAMESPACE
