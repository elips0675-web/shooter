#include "Combat/Weapons/PDZWeaponBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"

APDZWeaponBase::APDZWeaponBase()
{
    bReplicates = true;
    SetReplicateMovement(false);
    WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

bool APDZWeaponBase::ConsumeRound()
{
    if (!HasAuthority() || CurrentAmmo <= 0) return false;
    --CurrentAmmo;
    return true;
}

void APDZWeaponBase::ReloadAmmo(int32 Amount)
{
    if (!HasAuthority() || Amount <= 0) return;
    const int32 Needed = MagazineCapacity - CurrentAmmo;
    const int32 ToLoad = FMath::Min(Needed, FMath::Min(Amount, ReserveAmmo));
    CurrentAmmo += ToLoad;
    ReserveAmmo -= ToLoad;
}

FVector APDZWeaponBase::GetMuzzleLocation() const
{
    return WeaponMesh ? WeaponMesh->GetSocketLocation(MuzzleSocketName) : GetActorLocation();
}

void APDZWeaponBase::MulticastPlayFireEffects_Implementation(FVector_NetQuantize TraceEnd)
{
    BP_PlayFireEffects(TraceEnd);
}

void APDZWeaponBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZWeaponBase, CurrentAmmo);
    DOREPLIFETIME(APDZWeaponBase, ReserveAmmo);
}
