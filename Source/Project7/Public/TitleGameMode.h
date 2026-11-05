// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TitleGameMode.generated.h"

// 타이틀 레벨에서 사용할 게임 규칙과 기본 클래스를 설정
UCLASS()
class PROJECT7_API ATitleGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    // 생성자: GameMode가 만들어질 때 초기 설정을 적용
    ATitleGameMode();
};