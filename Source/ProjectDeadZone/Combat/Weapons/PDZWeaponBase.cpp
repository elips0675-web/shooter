#include "Combat/Weapons/PDZWeaponBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

APDZWeaponBase::APDZWeaponBase()
{
    bReplicates = true;
    SetReplicateMovement(false);
    WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Заглушка до импорта настоящего меша (P1-01): кубик из engine content,
    // чтобы оружие было видно в руке/на уровне
    static ConstructorHelpers::FObjectFinder<UStaticMesh> WeaponPlaceholder(
        TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (WeaponPlaceholder.Succeeded())
    {
        UStaticMeshComponent* Placeholder = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderVisual"));
        Placeholder->SetStaticMesh(WeaponPlaceholder.Object);
        Placeholder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Placeholder->SetupAttachment(WeaponMesh);
        Placeholder->SetRelativeScale3D(FVector(0.6f, 0.15f, 0.2f)); // «ствол»
    }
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
