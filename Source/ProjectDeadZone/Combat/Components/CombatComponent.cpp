#include "Combat/Components/CombatComponent.h"
#include "Combat/Weapons/PDZWeaponBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "TimerManager.h"
#include "Net/UnrealNetwork.h"

UCombatComponent::UCombatComponent()
{
    SetIsReplicatedByDefault(true);
    // Дефолт, чтобы спавн работал без BP-конфигов (Content в проекте пока пуст)
    DefaultWeaponClass = APDZWeaponBase::StaticClass();
}

void UCombatComponent::BeginPlay()
{
    Super::BeginPlay();

    if (GetOwner() && GetOwner()->HasAuthority() && DefaultWeaponClass)
    {
        FActorSpawnParameters Params;
        Params.Owner = GetOwner();
        Params.Instigator = Cast<APawn>(GetOwner());
        CurrentWeapon = GetWorld()->SpawnActor<APDZWeaponBase>(DefaultWeaponClass, GetOwner()->GetActorTransform(), Params);
        if (CurrentWeapon)
        {
            CurrentWeapon->SetOwner(GetOwner());
            if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
            {
                CurrentWeapon->AttachToComponent(Character->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("weapon_r"));
            }
        }
    }
}

void UCombatComponent::RequestStartFire()
{
    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
    {
        if (PawnOwner->IsLocallyControlled()) ServerStartFire();
    }
}

void UCombatComponent::RequestStopFire()
{
    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
    {
        if (PawnOwner->IsLocallyControlled()) ServerStopFire();
    }
}

void UCombatComponent::RequestReload()
{
    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
    {
        if (PawnOwner->IsLocallyControlled()) ServerReload();
    }
}

void UCombatComponent::ServerStartFire_Implementation()
{
    bWantsToFire = true;
    FireOnce();
}

void UCombatComponent::ServerStopFire_Implementation()
{
    bWantsToFire = false;
    GetWorld()->GetTimerManager().ClearTimer(FireTimer);
}

void UCombatComponent::FireOnce()
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || !bWantsToFire || !CurrentWeapon) return;

    const float Now = GetWorld()->GetTimeSeconds();
    const float Interval = FMath::Max(0.05f, CurrentWeapon->FireInterval);
    const float Wait = Interval - (Now - LastServerFireTime);

    if (Wait > 0.0f)
    {
        GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &UCombatComponent::FireTimerTick, Wait, false);
        return;
    }

    if (CurrentWeapon->CurrentAmmo <= 0)
    {
        bWantsToFire = false;
        return;
    }

    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character || !Character->GetController()) return;

    FVector ViewLocation;
    FRotator ViewRotation;
    Character->GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
    const FVector Start = ViewLocation;
    const FVector End = Start + ViewRotation.Vector() * CurrentWeapon->Range;

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PDZWeaponTrace), true, Character);
    const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

    if (!CurrentWeapon->ConsumeRound()) return;
    LastServerFireTime = Now;

    if (bHit && Hit.GetActor())
    {
        const float AppliedDamage = (Hit.BoneName.ToString().Contains(TEXT("head"), ESearchCase::IgnoreCase))
            ? CurrentWeapon->HeadDamage : CurrentWeapon->Damage;
        FPointDamageEvent DamageEvent(AppliedDamage, Hit, ViewRotation.Vector(), nullptr);
        Hit.GetActor()->TakeDamage(AppliedDamage, DamageEvent, Character->GetController(), CurrentWeapon);
    }

    CurrentWeapon->MulticastPlayFireEffects(bHit ? Hit.ImpactPoint : End);

    if (bWantsToFire)
    {
        GetWorld()->GetTimerManager().SetTimer(FireTimer, this, &UCombatComponent::FireTimerTick, Interval, false);
    }
}

void UCombatComponent::FireTimerTick()
{
    if (bWantsToFire) FireOnce();
}

void UCombatComponent::ServerReload_Implementation()
{
    if (!CurrentWeapon || CurrentWeapon->ReserveAmmo <= 0 ||
        CurrentWeapon->CurrentAmmo >= CurrentWeapon->MagazineCapacity) return;

    bWantsToFire = false;
    GetWorld()->GetTimerManager().ClearTimer(FireTimer);
    GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &UCombatComponent::FinishReload, ReloadDuration, false);
}

void UCombatComponent::FinishReload()
{
    if (!CurrentWeapon) return;
    const int32 Need = CurrentWeapon->MagazineCapacity - CurrentWeapon->CurrentAmmo;
    CurrentWeapon->ReloadAmmo(Need);
}

void UCombatComponent::OnRep_CurrentWeapon() {}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UCombatComponent, CurrentWeapon);
}
