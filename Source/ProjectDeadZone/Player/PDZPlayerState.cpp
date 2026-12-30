#include "Player/PDZPlayerState.h"
#include "Net/UnrealNetwork.h"

void APDZPlayerState::SetRaidStatus(EPDZRaidStatus NewStatus)
{
    if (!HasAuthority()) return;
    RaidStatus = NewStatus;
    ForceNetUpdate();
}

void APDZPlayerState::OnRep_RaidStatus() {}

void APDZPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZPlayerState, RaidStatus);
}
