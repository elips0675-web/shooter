#include "Game/PDZGameMode.h"
#include "Game/PDZGameState.h"
#include "GameFramework/GameStateBase.h"
#include "Player/PDZCharacter.h"
#include "Player/PDZHUD.h"

APDZGameMode::APDZGameMode()
{
    GameStateClass = APDZGameState::StaticClass();
    DefaultPawnClass = APDZCharacter::StaticClass();
    HUDClass = APDZHUD::StaticClass();
}

void APDZGameMode::StartPlay()
{
    Super::StartPlay();
    if (HasAuthority() && GetGameState<APDZGameState>())
    {
        APDZGameState* GS = GetGameState<APDZGameState>();
        GS->RaidStartServerTime = GS->GetServerWorldTimeSeconds();
        GS->MatchPhase = EPDZMatchPhase::ActiveRaid;
    }
}
