#include "Inventory/PDZPickup.h"
#include "Inventory/InventoryComponent.h"
#include "Components/StaticMeshComponent.h"

APDZPickup::APDZPickup()
{
    bReplicates = true;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

bool APDZPickup::TryPickup(AActor* Picker)
{
    if (!HasAuthority() || !Picker) return false;
    UInventoryComponent* Inventory = Picker->FindComponentByClass<UInventoryComponent>();
    if (!Inventory || !Inventory->AddItem(ItemId, Quantity)) return false;
    Destroy();
    return true;
}
