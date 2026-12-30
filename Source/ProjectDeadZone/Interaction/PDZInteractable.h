#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PDZInteractable.generated.h"

UINTERFACE(BlueprintType)
class UPDZInteractable : public UInterface
{
    GENERATED_BODY()
};

class PROJECTDEADZONE_API IPDZInteractable
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
    bool CanInteract(AActor* InteractingActor) const;

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
    void Interact(AActor* InteractingActor);
};
