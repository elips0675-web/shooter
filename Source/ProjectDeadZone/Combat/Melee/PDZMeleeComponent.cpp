#include "Combat/Melee/PDZMeleeComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

UPDZMeleeComponent::UPDZMeleeComponent()
{
    SetIsReplicatedByDefault(true);
}

void UPDZMeleeComponent::RequestMeleeAttack()
{
    AActor* Owner = GetOwner();
    if (!Owner)
    {
        return;
    }

    if (Owner->HasAuthority())
    {
        ServerMeleeAttack_Implementation();
    }
    else
    {
        ServerMeleeAttack();
    }
}

void UPDZMeleeComponent::ServerMeleeAttack_Implementation()
{
    AActor* Owner = GetOwner();
    UWorld* World = GetWorld();
    if (!Owner || !World || !Owner->HasAuthority())
    {
        return;
    }

    const double Now = World->GetTimeSeconds();
    if (Now - LastAttackServerTime < MinimumAttackInterval)
    {
        return;
    }

    LastAttackServerTime = Now;
    PerformServerTrace();
}

bool UPDZMeleeComponent::PerformServerTrace()
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    UWorld* World = GetWorld();
    if (!Character || !World)
    {
        return false;
    }

    FVector ViewLocation;
    FRotator ViewRotation;
    if (AController* Controller = Character->GetController())
    {
        Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
    }
    else
    {
        ViewLocation = Character->GetActorLocation() + FVector(0, 0, 60);
        ViewRotation = Character->GetActorRotation();
    }

    const FVector Forward = ViewRotation.Vector();
    const FVector Start = ViewLocation;
    const FVector End = Start + Forward * AttackRange;

    FCollisionQueryParams Params(SCENE_QUERY_STAT(PDZMeleeTrace), false, Character);
    FHitResult Hit;
    const bool bHit = World->SweepSingleByChannel(
        Hit,
        Start,
        End,
        FQuat::Identity,
        ECC_Pawn,
        FCollisionShape::MakeSphere(AttackRadius),
        Params
    );

    if (!bHit || !Hit.GetActor() || Hit.GetActor() == Character)
    {
        return false;
    }

    const FVector ToTarget = (Hit.GetActor()->GetActorLocation() - Character->GetActorLocation()).GetSafeNormal();
    const float Dot = FVector::DotProduct(Character->GetActorForwardVector(), ToTarget);
    const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot, -1.0f, 1.0f)));
    if (Angle > MaxViewAngleDegrees)
    {
        return false;
    }

    UGameplayStatics::ApplyPointDamage(
        Hit.GetActor(),
        BaseDamage,
        Forward,
        Hit,
        Character->GetController(),
        Character,
        nullptr
    );

    return true;
}
