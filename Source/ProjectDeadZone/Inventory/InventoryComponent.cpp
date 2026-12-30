#include "Inventory/InventoryComponent.h"
#include "Net/UnrealNetwork.h"

UInventoryComponent::UInventoryComponent()
{
    SetIsReplicatedByDefault(true);
}

bool UInventoryComponent::AddItem(FName ItemId, int32 Quantity)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId.IsNone() || Quantity <= 0) return false;

    for (FPDZItemStack& Stack : Items)
    {
        if (Stack.ItemId == ItemId)
        {
            Stack.Quantity += Quantity;
            OnInventoryChanged.Broadcast();
            return true;
        }
    }

    if (Items.Num() >= MaxUniqueStacks) return false;
    FPDZItemStack NewStack;
    NewStack.ItemId = ItemId;
    NewStack.Quantity = Quantity;
    Items.Add(NewStack);
    OnInventoryChanged.Broadcast();
    return true;
}

bool UInventoryComponent::RemoveItem(FName ItemId, int32 Quantity)
{
    if (!GetOwner() || !GetOwner()->HasAuthority() || ItemId.IsNone() || Quantity <= 0) return false;

    for (int32 i = 0; i < Items.Num(); ++i)
    {
        if (Items[i].ItemId == ItemId && Items[i].Quantity >= Quantity)
        {
            Items[i].Quantity -= Quantity;
            if (Items[i].Quantity == 0) Items.RemoveAt(i);
            OnInventoryChanged.Broadcast();
            return true;
        }
    }
    return false;
}

void UInventoryComponent::OnRep_Items() { OnInventoryChanged.Broadcast(); }

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UInventoryComponent, Items);
}
