#include "Weapons/Grenades/PDZFragGrenade.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

APDZFragGrenade::APDZFragGrenade()
{
    bReplicates = true;
    SetReplicateMovement(true);
    PrimaryActorTick.bCanEverTick = false;

    Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
    RootComponent = Collision;
    Collision->InitSphereRadius(12.0f);
    Collision->SetCollisionProfileName(TEXT("PhysicsActor"));

    GrenadeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMesh"));
    GrenadeMesh->SetupAttachment(RootComponent);
    GrenadeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->UpdatedComponent = Collision;
    ProjectileMovement->InitialSpeed = 1200.0f;
    ProjectileMovement->MaxSpeed = 2200.0f;
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce = true;
    ProjectileMovement->Bounciness = 0.35f;
    ProjectileMovement->Friction = 0.55f;
}

void APDZFragGrenade::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority() && FuseSeconds > 0.0f)
    {
        GetWorldTimerManager().SetTimer(
            FuseTimerHandle,
            this,
            &APDZFragGrenade::Explode,
            FuseSeconds,
            false
        );
    }
}

void APDZFragGrenade::PrimeAndThrow(const FVector& InitialVelocity)
{
    if (!HasAuthority() || bHasExploded || !ProjectileMovement)
    {
        return;
    }

    ProjectileMovement->Velocity = InitialVelocity;
}

void APDZFragGrenade::Explode()
{
    if (!HasAuthority() || bHasExploded)
    {
        return;
    }

    bHasExploded = true;

    AController* InstigatorController = GetInstigator() ? GetInstigator()->GetController() : nullptr;
    UGameplayStatics::ApplyRadialDamageWithFalloff(
        this,
        MaxDamage,
        MinDamage,
        GetActorLocation(),
        80.0f,
        ExplosionRadius,
        1.0f,
        DamageTypeClass,
        TArray<AActor*>(),
        this,
        InstigatorController,
        ECC_Visibility
    );

    // Визуальные FX должны запускаться через NetMulticast или replicated gameplay event.
    Destroy();
}

void APDZFragGrenade::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZFragGrenade, bHasExploded);
}
