#include "Combat/Components/HealthComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

UHealthComponent::UHealthComponent()
{
    SetIsReplicatedByDefault(true);
}

void UHealthComponent::BeginPlay()
{
    Super::BeginPlay();

    if (GetOwner() && GetOwner()->HasAuthority())
    {
        CurrentHealth = MaxHealth;
        CurrentArmor = FMath::Clamp(CurrentArmor, 0.0f, MaxArmor);
    }

    if (GetOwner())
    {
        GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UHealthComponent::HandleAnyDamage);
    }
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
    OnArmorChanged.Broadcast(CurrentArmor);
}

void UHealthComponent::HandleAnyDamage(AActor*, float Damage, const UDamageType*, AController*, AActor* DamageCauser)
{
    if (GetOwner() && GetOwner()->HasAuthority())
    {
        ApplyDamage(Damage, DamageCauser);
    }
}

void UHealthComponent::ApplyDamage(float Damage, AActor* DamageCauser)
{
    if (bIsDead || Damage <= 0.0f) return;

    const float Absorbed = FMath::Min(CurrentArmor, Damage * ArmorAbsorption);
    CurrentArmor = FMath::Max(0.0f, CurrentArmor - Absorbed);
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - (Damage - Absorbed));

    OnArmorChanged.Broadcast(CurrentArmor);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);

    if (CurrentHealth <= 0.0f)
    {
        bIsDead = true;
        if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
        {
            if (Character->GetCharacterMovement())
            {
                Character->GetCharacterMovement()->DisableMovement();
            }
        }
        OnOwnerDied.Broadcast(DamageCauser);
    }
}

void UHealthComponent::RestoreHealth(float Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || bIsDead || Amount <= 0.0f) return;
    CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);
    OnHealthChanged.Broadcast(CurrentHealth, MaxHealth);
}

void UHealthComponent::RestoreArmor(float Amount)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || bIsDead || Amount <= 0.0f) return;
    CurrentArmor = FMath::Clamp(CurrentArmor + Amount, 0.0f, MaxArmor);
    OnArmorChanged.Broadcast(CurrentArmor);
}

void UHealthComponent::OnRep_Health() { OnHealthChanged.Broadcast(CurrentHealth, MaxHealth); }
void UHealthComponent::OnRep_Armor() { OnArmorChanged.Broadcast(CurrentArmor); }
void UHealthComponent::OnRep_Dead()
{
    if (bIsDead) OnOwnerDied.Broadcast(nullptr);
}

void UHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UHealthComponent, CurrentHealth);
    DOREPLIFETIME(UHealthComponent, CurrentArmor);
    DOREPLIFETIME(UHealthComponent, bIsDead);
}
