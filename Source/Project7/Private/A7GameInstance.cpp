// A7GameInstance.cpp


#include "A7GameInstance.h"
#include "Engine/Engine.h"

void UA7GameInstance::StartNewGame()
{
    bStageACleared = false;
    bStageBCleared = false;
    bFinalCleared = false;

    bStageASkillUpgradeAvailable = false;
    bStageBSkillUpgradeAvailable = false;

    UE_LOG(LogTemp,Warning,TEXT("[A7] New Game Started"));

    PrintGameProgress();
}

void UA7GameInstance::CompleteStageA()
{
    if (bStageACleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Already Cleared"));

        return;
    }

    bStageACleared = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage A Cleared"));

    PrintGameProgress();
}

void UA7GameInstance::CompleteStageB()
{
    if (bStageBCleared)
    {
        UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Already Cleared"));

        return;
    }

    bStageBCleared = true;

    UE_LOG(LogTemp,Warning,TEXT("[A7] Stage B Cleared"));

    PrintGameProgress();
}

bool UA7GameInstance::IsBossUnlocked() const
{
    return bStageACleared && bStageBCleared;
}

void UA7GameInstance::EnableStageASkillUpgrade()
{
    if (bStageASkillUpgradeAvailable)
    {
        return;
    }

    bStageASkillUpgradeAvailable = true;

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Stage A Skill Upgrade Available"));
}

void UA7GameInstance::EnableStageBSkillUpgrade()
{
    if (bStageBSkillUpgradeAvailable)
    {
        return;
    }

    bStageBSkillUpgradeAvailable = true;

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Stage B Skill Upgrade Available"));
}

bool UA7GameInstance::IsStageASkillUpgradeAvailable() const
{
    return bStageASkillUpgradeAvailable;
}

bool UA7GameInstance::IsStageBSkillUpgradeAvailable() const
{
    return bStageBSkillUpgradeAvailable;
}

void UA7GameInstance::PrintGameProgress() const
{
    const FString Message = FString::Printf(
        TEXT("Stage A: %s | Stage B: %s | Boss: %s"),
        bStageACleared ? TEXT("Clear") : TEXT("Not Clear"),
        bStageBCleared ? TEXT("Clear") : TEXT("Not Clear"),
        IsBossUnlocked() ? TEXT("Unlocked") : TEXT("Locked")
    );

    UE_LOG(LogTemp,Warning,TEXT("[A7] %s"),*Message);

    UE_LOG(LogTemp, Warning,
        TEXT("[A7] Upgrade A: %s | Upgrade B: %s"),
        bStageASkillUpgradeAvailable
        ? TEXT("Available") : TEXT("Locked"),
        bStageBSkillUpgradeAvailable
        ? TEXT("Available") : TEXT("Locked")
    );


    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            5.0f,
            FColor::Green,
            Message
        );
    }
}

