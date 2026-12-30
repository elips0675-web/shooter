#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UInteractionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UInteractionComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Interaction")
    float InteractionDistance = 250.0f;

    UFUNCTION(BlueprintCallable, Category="Interaction")
    void RequestInteract();

protected:
    UFUNCTION(Server, Reliable)
    void ServerInteract();
};
