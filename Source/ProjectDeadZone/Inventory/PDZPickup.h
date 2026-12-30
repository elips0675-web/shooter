#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDZPickup.generated.h"

UCLASS()
class PROJECTDEADZONE_API APDZPickup : public AActor
{
    GENERATED_BODY()
public:
    APDZPickup();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UStaticMeshComponent> Mesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup")
    FName ItemId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pickup", meta=(ClampMin="1"))
    int32 Quantity = 1;

    UFUNCTION(BlueprintCallable, Category="Pickup")
    bool TryPickup(AActor* Picker);
};
