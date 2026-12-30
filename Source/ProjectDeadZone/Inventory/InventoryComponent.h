#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Inventory/PDZItemTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPDZInventoryChanged);

UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UInventoryComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UInventoryComponent();

    UPROPERTY(ReplicatedUsing=OnRep_Items, BlueprintReadOnly, Category="Inventory")
    TArray<FPDZItemStack> Items;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Inventory")
    int32 MaxUniqueStacks = 20;

    UPROPERTY(BlueprintAssignable)
    FPDZInventoryChanged OnInventoryChanged;

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool AddItem(FName ItemId, int32 Quantity);

    UFUNCTION(BlueprintCallable, Category="Inventory")
    bool RemoveItem(FName ItemId, int32 Quantity);

protected:
    UFUNCTION()
    void OnRep_Items();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
