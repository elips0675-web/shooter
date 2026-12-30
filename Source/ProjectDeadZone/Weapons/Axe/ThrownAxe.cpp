#include "Weapons/Axe/ThrownAxe.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

AThrownAxe::AThrownAxe()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    SetReplicateMovement(true);

    AxeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AxeMesh"));
    SetRootComponent(AxeMesh);
    AxeMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    AxeMesh->SetSimulatePhysics(true);
    AxeMesh->SetNotifyRigidBodyCollision(true);
    AxeMesh->OnComponentHit.AddDynamic(this, &AThrownAxe::HandleHit);

    // Заглушка до импорта настоящего меша (P1-01): цилиндр из engine content
    static ConstructorHelpers::FObjectFinder<UStaticMesh> AxePlaceholder(
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (AxePlaceholder.Succeeded())
    {
        AxeMesh->SetStaticMesh(AxePlaceholder.Object);
        AxeMesh->SetRelativeScale3D(FVector(0.05f, 0.05f, 0.45f)); // тонкая «рукоять»
        AxeMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
}

void AThrownAxe::BeginPlay()
{
    Super::BeginPlay();
}

void AThrownAxe::LaunchAxe(const FVector& Direction, float Speed, float SpinSpeed)
{
    if (!HasAuthority() || !AxeMesh) return;
    SetAxeState(EPDZAxeState::Flying);
    AxeMesh->SetSimulatePhysics(true);
    AxeMesh->AddImpulse(Direction.GetSafeNormal() * Speed, NAME_None, true);
    AxeMesh->AddAngularImpulseInDegrees(FVector(0.0f, SpinSpeed, 0.0f), NAME_None, true);
}

void AThrownAxe::HandleHit(UPrimitiveComponent*, AActor*, UPrimitiveComponent* OtherComp,
                           FVector, const FHitResult& Hit)
{
    if (!HasAuthority() || AxeState != EPDZAxeState::Flying || !OtherComp) return;

    if (OtherComp->ComponentHasTag(TEXT("PDZ_Wood")))
    {
        AxeMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        AxeMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
        AxeMesh->SetSimulatePhysics(false);
        SetActorLocation(Hit.ImpactPoint - Hit.ImpactNormal * EmbedDepth);
        AttachToComponent(OtherComp, FAttachmentTransformRules::KeepWorldTransform);
        SetAxeState(EPDZAxeState::Embedded);
    }
}

void AThrownAxe::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!HasAuthority() || AxeState != EPDZAxeState::Flying || !AxeMesh) return;

    if (AxeMesh->GetPhysicsLinearVelocity().Size() < SettleLinearSpeed &&
        AxeMesh->GetPhysicsAngularVelocityInDegrees().Size() < 100.0f)
    {
        AxeMesh->SetSimulatePhysics(false);
        SetAxeState(EPDZAxeState::Resting);
    }
}

void AThrownAxe::SetAxeState(EPDZAxeState NewState)
{
    AxeState = NewState;
    ForceNetUpdate();
}

void AThrownAxe::OnRep_AxeState()
{
    if (AxeState == EPDZAxeState::Embedded || AxeState == EPDZAxeState::Resting)
    {
        AxeMesh->SetSimulatePhysics(false);
    }
}

void AThrownAxe::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AThrownAxe, AxeState);
}
