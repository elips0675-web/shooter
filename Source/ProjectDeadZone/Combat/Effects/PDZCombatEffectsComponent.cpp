#include "Combat/Effects/PDZCombatEffectsComponent.h"

#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

UPDZCombatEffectsComponent::UPDZCombatEffectsComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    SetIsReplicatedByDefault(true);
}

void UPDZCombatEffectsComponent::BeginPlay()
{
    Super::BeginPlay();
    CurrentBleedDamage = BleedDamagePerTick;
}


void UPDZCombatEffectsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
    HandleSuppressionDecay(DeltaTime);
}

void UPDZCombatEffectsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (GetWorld())
    {
        GetWorld()->GetTimerManager().ClearTimer(BleedTimerHandle);
    }
    Super::EndPlay(EndPlayReason);
}

void UPDZCombatEffectsComponent::AddSuppression(float Amount)
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || Amount <= 0.0f)
    {
        return;
    }

    Suppression = FMath::Clamp(Suppression + Amount, 0.0f, MaxSuppression);
    OnSuppressionChanged.Broadcast(Suppression);
}

void UPDZCombatEffectsComponent::StartBleeding(float DamagePerTick)
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || bIsBleeding)
    {
        return;
    }

    CurrentBleedDamage = DamagePerTick > 0.0f ? DamagePerTick : BleedDamagePerTick;
    bIsBleeding = true;
    OnBleedingChanged.Broadcast(true);

    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            BleedTimerHandle,
            this,
            &UPDZCombatEffectsComponent::HandleBleedTick,
            FMath::Max(0.1f, BleedTickInterval),
            true
        );
    }
}

void UPDZCombatEffectsComponent::StopBleeding()
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || !bIsBleeding)
    {
        return;
    }

    bIsBleeding = false;
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(BleedTimerHandle);
    }
    OnBleedingChanged.Broadcast(false);
}

void UPDZCombatEffectsComponent::HandleBleedTick()
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || !bIsBleeding)
    {
        return;
    }

    UGameplayStatics::ApplyDamage(
        Owner,
        CurrentBleedDamage,
        nullptr,
        Owner,
        nullptr
    );
}

void UPDZCombatEffectsComponent::HandleSuppressionDecay(float DeltaSeconds)
{
    AActor* Owner = GetOwner();
    if (!Owner || !Owner->HasAuthority() || Suppression <= 0.0f)
    {
        return;
    }

    const float Previous = Suppression;
    Suppression = FMath::Max(0.0f, Suppression - SuppressionDecayPerSecond * DeltaSeconds);

    if (!FMath::IsNearlyEqual(Previous, Suppression, 0.25f))
    {
        OnSuppressionChanged.Broadcast(Suppression);
    }
}

float UPDZCombatEffectsComponent::GetSuppressionAlpha() const
{
    return MaxSuppression > 0.0f ? FMath::Clamp(Suppression / MaxSuppression, 0.0f, 1.0f) : 0.0f;
}

void UPDZCombatEffectsComponent::OnRep_Suppression()
{
    OnSuppressionChanged.Broadcast(Suppression);
}

void UPDZCombatEffectsComponent::OnRep_IsBleeding()
{
    OnBleedingChanged.Broadcast(bIsBleeding);
}

void UPDZCombatEffectsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UPDZCombatEffectsComponent, Suppression);
    DOREPLIFETIME(UPDZCombatEffectsComponent, bIsBleeding);
}
