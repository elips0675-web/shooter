#include "Game/PDZGameState.h"
#include "Net/UnrealNetwork.h"

APDZGameState::APDZGameState()
{
    bReplicates = true;
}

float APDZGameState::GetRaidElapsedTime() const
{
    return (MatchPhase == EPDZMatchPhase::ActiveRaid && RaidStartServerTime > 0.0f)
        ? GetServerWorldTimeSeconds() - RaidStartServerTime : 0.0f;
}

void APDZGameState::OnRep_MatchPhase() {}

void APDZGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZGameState, MatchPhase);
    DOREPLIFETIME(APDZGameState, RaidStartServerTime);
}
