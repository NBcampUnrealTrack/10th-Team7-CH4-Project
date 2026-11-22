#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "TimerManager.h"

// generated.h는 모든 include 중 마지막에 있어야 한다.
#include "LoadingTransitionSubsystem.generated.h"

class ULoadingFadeWidget;
class UGameViewportClient;
class APlayerController;
class SWidget;
class UWorld;

UCLASS()
class PROJECT7_API ULoadingTransitionSubsystem
    : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(
        FSubsystemCollectionBase& Collection
    ) override;

    virtual void Deinitialize() override;

    // 성소에서 일반 스테이지 또는 보스방으로 이동한다.
    // false이면 이동을 시작하지 못한 것이므로 선택 창을 복원한다.
    bool BeginStageTravel(
        FName LevelName,
        TSubclassOf<ULoadingFadeWidget> WidgetClass
    );

    // 메뉴에서 성소로 복귀할 때 로딩을 표시한다.
    bool BeginSanctuaryReturn(
        TSubclassOf<ULoadingFadeWidget> WidgetClass
    );

    // 메뉴에서 저장 데이터를 불러올 때 로딩을 표시한다.
    bool BeginSavedGameLoad(
        TSubclassOf<ULoadingFadeWidget> WidgetClass
    );

    // 타이틀에서 새 게임을 시작할 때 공통 로딩을 사용한다.
    bool BeginNewGame(
        TSoftObjectPtr<UWorld> DestinationLevel,
        TSubclassOf<ULoadingFadeWidget> WidgetClass
    );

    // 게임오버 연출이 끝난 뒤 성소 복귀 로딩을 시작한다.
    bool BeginRespawnTravel(
        TSubclassOf<ULoadingFadeWidget> WidgetClass
    );

private:
    // OP 세 개가 모두 끝난 뒤 호출된다.
    UFUNCTION()
    void HandleCoverFinished();

    // ED 세 개가 모두 끝난 뒤 호출된다.
    UFUNCTION()
    void HandleRevealFinished();

    // 맵 열기가 끝났을 때 엔진으로부터 알림을 받는다.
    void HandlePostLoadMap(UWorld* LoadedWorld);

    // 새 맵에서 플레이어와 필요한 복원이 준비되었는지 확인한다.
    void CheckDestinationReady();

    // 현재 플레이어의 입력을 차단한다.
    void BlockCurrentInput();

    // 이 시스템이 차단한 이동·시점 입력만 해제한다.
    void RestoreCurrentInput();

    // 맵을 읽는 동안 유지할 고정 화면을 표시한다.
    void ShowStaticCover();

    // 고정 화면을 제거한다.
    void RemoveStaticCover();

    // 현재 로딩 위젯의 이벤트와 화면을 정리한다.
    void ClearFadeWidget();

    // 로딩 종료 또는 오류 시 화면과 입력을 정리한다.
    void FinishTransition();

    UPROPERTY(Transient)
    TObjectPtr<ULoadingFadeWidget> FadeWidget;

    UPROPERTY(Transient)
    TSubclassOf<ULoadingFadeWidget> FadeWidgetClass;

    // 고정 화면이 사용하는 텍스처가 GC되지 않도록
    // Brush를 UObject 속성으로 보관한다.
    UPROPERTY(Transient)
    FSlateBrush CharacterBrush;

    FText LoadingText;

    // 맵 이동 중에도 복사한 폰트와 외곽선 리소스를 유지한다.
    UPROPERTY(Transient)
    FSlateFontInfo LoadingFont;

    // 일반 AddToViewport 대신 Viewport에 직접 추가하는
    // 고정 Slate 화면. 출발 맵의 Actor를 참조하지 않는다.
    TSharedPtr<SWidget> StaticCover;

    TWeakObjectPtr<UGameViewportClient> CoverViewport;
    TWeakObjectPtr<APlayerController> BlockedController;
    TWeakObjectPtr<UWorld> DestinationWorld;

    FDelegateHandle PostLoadMapHandle;
    FTimerHandle ReadyTimerHandle;

    FString TargetPackageName;

    bool bTransitionActive = false;
    bool bWaitingForMap = false;

    int32 ReadyAttemptCount = 0;

    // 메뉴에서 요청한 복귀·불러오기의 공통 준비 함수.
    bool BeginMenuTransition(
        TSubclassOf<ULoadingFadeWidget> WidgetClass,
        bool bLoadSave
    );

    // OP 종료 후 어떤 작업을 실행할지 구분한다.
    bool bReturningToSanctuary = false;
    bool bLoadingSavedGame = false;

    // OP가 끝난 뒤 새 게임 초기화를 실행할지 구분한다.
    bool bStartingNewGame = false;

    // 준비 조건이 연속으로 충족되기 시작한 시각.
    // 스트리밍이나 복원이 다시 진행되면 초기화한다.
    double DestinationReadySince = -1.0;

    // 로딩으로 화면을 가린 뒤 사망 복귀 함수를 호출한다.
    bool bRespawningToSanctuary = false;
};

