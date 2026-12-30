#include "Interaction/InteractionComponent.h"
#include "Interaction/PDZInteractable.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"

UInteractionComponent::UInteractionComponent()
{
    SetIsReplicatedByDefault(true);
}

void UInteractionComponent::RequestInteract()
{
    if (APawn* P = Cast<APawn>(GetOwner()))
        if (P->IsLocallyControlled()) ServerInteract();
}

void UInteractionComponent::ServerInteract_Implementation()
{
    ACharacter* Character = Cast<ACharacter>(GetOwner());
    if (!Character || !Character->HasAuthority() || !Character->GetController()) return;

    FVector Start;
    FRotator Rotation;
    Character->GetController()->GetPlayerViewPoint(Start, Rotation);
    const FVector End = Start + Rotation.Vector() * InteractionDistance;

    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PDZInteract), true, Character);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) return;

    AActor* Target = Hit.GetActor();
    if (Target && Target->GetClass()->ImplementsInterface(UPDZInteractable::StaticClass()) &&
        IPDZInteractable::Execute_CanInteract(Target, Character))
    {
        IPDZInteractable::Execute_Interact(Target, Character);
    }
}
