#pragma once
#include "CoreMinimal.h"
#include "PDZItemTypes.generated.h"

USTRUCT(BlueprintType)
struct FPDZItemStack
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FName ItemId = NAME_None;

    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    int32 Quantity = 0;

    bool IsValid() const { return !ItemId.IsNone() && Quantity > 0; }
};
