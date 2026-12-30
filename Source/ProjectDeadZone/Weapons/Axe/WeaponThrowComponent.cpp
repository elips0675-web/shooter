#include "Weapons/Axe/WeaponThrowComponent.h"
#include "Weapons/Axe/ThrownAxe.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

UWeaponThrowComponent::UWeaponThrowComponent()
{
    SetIsReplicatedByDefault(true);
    // Дефолт, чтобы бросок работал без BP-конфигов
    AxeClass = AThrownAxe::StaticClass();
}

void UWeaponThrowComponent::BeginPlay()
{
    Super::BeginPlay();
    if (GetOwner() && GetOwner()->HasAuthority()) CurrentAxeCount = StartingAxeCount;
}

void UWeaponThrowComponent::RequestThrow()
{
    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
        if (PawnOwner->IsLocallyControlled()) ServerTryThrow();
}

void UWeaponThrowComponent::RequestRetrieve()
{
    if (APawn* PawnOwner = Cast<APawn>(GetOwner()))
        if (PawnOwner->IsLocallyControlled()) ServerTryRetrieve();
}

void UWeaponThrowComponent::ServerTryThrow_Implementation()
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character || !Character->HasAuthority() || !AxeClass || CurrentAxeCount <= 0) return;

    FVector SpawnLocation = Character->GetActorLocation() + Character->GetActorForwardVector() * 100.0f;
    if (Character->GetMesh() && Character->GetMesh()->DoesSocketExist(ThrowSocketName))
        SpawnLocation = Character->GetMesh()->GetSocketLocation(ThrowSocketName);

    const FRotator AimRotation = Character->GetController()
        ? Character->GetController()->GetControlRotation() : Character->GetActorRotation();

    FActorSpawnParameters Params;
    Params.Owner = Character;
    Params.Instigator = Character;
    AThrownAxe* Axe = GetWorld()->SpawnActor<AThrownAxe>(AxeClass, SpawnLocation, AimRotation, Params);
    if (!Axe) return;

    --CurrentAxeCount;
    Axe->LaunchAxe(AimRotation.Vector(), ThrowSpeed, SpinSpeed);
}

void UWeaponThrowComponent::ServerTryRetrieve_Implementation()
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character || !Character->HasAuthority()) return;

    FVector EyeLocation;
    FRotator EyeRotation;
    Character->GetActorEyesViewPoint(EyeLocation, EyeRotation);

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PDZAxeRetrieve), true, Character);
    // Сфера чуть шире линии — не засчитываем промах по тонкому лежащему топору
    const bool bHit = GetWorld()->SweepSingleByChannel(
        Hit, EyeLocation, EyeLocation + EyeRotation.Vector() * RetrieveDistance,
        FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.0f), Params);

    AThrownAxe* Axe = bHit ? Cast<AThrownAxe>(Hit.GetActor()) : nullptr;
    UE_LOG(LogTemp, Verbose, TEXT("PDZ Retrieve: hit=%d actor=%s state=%d count=%d"),
        bHit ? 1 : 0, Axe ? *Axe->GetName() : TEXT("none"),
        Axe ? (int32)Axe->AxeState : -1, CurrentAxeCount);

    if (!Axe || !Axe->CanBeRetrieved() || CurrentAxeCount >= MaxAxeCount) return;

    Axe->Destroy();
    ++CurrentAxeCount;
}

void UWeaponThrowComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UWeaponThrowComponent, CurrentAxeCount);
}
