#include "CodexWidget.h"

#include "A7FieldGuideComponent.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "Input/Reply.h"

void UCodexWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    // 도감이 키보드 포커스를 받아 ESC를 처리할 수 있게 한다.
    SetIsFocusable(true);
}

void UCodexWidget::NativeConstruct()
{
    Super::NativeConstruct();

    bCloseRequested = false;

    // 다시 열어도 등록 이벤트가 중복 연결되지 않도록 한다.
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.AddUniqueDynamic(
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }

    RefreshEntry();
}

void UCodexWidget::NativeDestruct()
{
    // 닫힌 도감이 등록 이벤트를 받지 않도록 연결을 해제한다.
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }

    Super::NativeDestruct();
}

void UCodexWidget::SetFieldGuideComponent(
    UA7FieldGuideComponent* NewComponent)
{
    // 이전 도감 컴포넌트와의 이벤트 연결을 해제한다.
    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.RemoveDynamic(
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }

    FieldGuideComponent =
        IsValid(NewComponent) ? NewComponent : nullptr;

    if (IsValid(FieldGuideComponent))
    {
        FieldGuideComponent->OnGuideEntryRegistered.AddUniqueDynamic(
            this,
            &UCodexWidget::HandleGuideEntryRegistered
        );
    }

    // 화면을 열기 전에 등록한 기록도 바로 반영한다.
    RefreshEntry();
}

void UCodexWidget::RefreshEntry()
{
    if (!IsValid(IM_CodexEntry)
        || !IsValid(T_DisplayName)
        || !IsValid(T_Description)
        || !IsValid(T_LocationHint))
    {
        return;
    }

    // 이전에 표시한 내용이 남지 않도록 초기화한다.
    T_DisplayName->SetText(FText::GetEmpty());
    T_Description->SetText(FText::GetEmpty());
    T_LocationHint->SetText(FText::GetEmpty());

    FA7GuideEntry EntryData;

    // 기존 도감 컴포넌트에서 선택한 항목의 정보를 가져온다.
    const bool bHasEntry =
        IsValid(FieldGuideComponent)
        && !SelectedEntryID.IsNone()
        && FieldGuideComponent->GetGuideEntry(SelectedEntryID, EntryData);

    const bool bCollected =
        bHasEntry
        && FieldGuideComponent->IsEntryRegistered(SelectedEntryID);

    UTexture2D* SelectedTexture = bCollected
        ? CompleteSelectedTexture.Get()
        : UnknownSelectedTexture.Get();

    // 위젯 크기는 유지하고 등록 여부에 맞는 이미지로 교체한다.
    if (IsValid(SelectedTexture))
    {
        IM_CodexEntry->SetBrushFromTexture(SelectedTexture, false);
        IM_CodexEntry->SetVisibility(ESlateVisibility::HitTestInvisible);
    }
    else
    {
        // 이미지 설정이 빠졌다면 이전 아이콘이 남지 않도록 숨긴다.
        IM_CodexEntry->SetVisibility(ESlateVisibility::Hidden);
    }

    // 데이터 연결 실패를 미등록 상태와 구분해서 표시한다.
    if (!bHasEntry)
    {
        T_DisplayName->SetText(
            FText::FromString(TEXT("도감 정보 없음"))
        );
        return;
    }

    // 위치 힌트는 등록 전에도 확인할 수 있다.
    T_LocationHint->SetText(EntryData.LocationHint);

    if (bCollected)
    {
        T_DisplayName->SetText(EntryData.DisplayName);
        T_Description->SetText(EntryData.Description);
    }
    else
    {
        T_DisplayName->SetText(
            FText::FromString(TEXT("???"))
        );

        T_Description->SetText(
            FText::FromString(TEXT("대상을 찾아 조사하면 설명이 공개됩니다."))
        );
    }
}

void UCodexWidget::HandleGuideEntryRegistered(FName EntryID)
{
    // 현재 표시 중인 항목이 등록되었을 때만 갱신한다.
    if (EntryID == SelectedEntryID)
    {
        RefreshEntry();
    }
}

FReply UCodexWidget::NativeOnKeyDown(
    const FGeometry& InGeometry,
    const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        if (!bCloseRequested)
        {
            bCloseRequested = true;

            // 화면 제거와 게임 입력 복귀는 외부에서 처리한다.
            OnCloseRequested.Broadcast();
        }

        return FReply::Handled();
    }

    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}