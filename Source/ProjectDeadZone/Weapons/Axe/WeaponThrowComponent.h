#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "WeaponThrowComponent.generated.h"

class AThrownAxe;

UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UWeaponThrowComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UWeaponThrowComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    TSubclassOf<AThrownAxe> AxeClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    FName ThrowSocketName = TEXT("hand_r");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    int32 StartingAxeCount = 1;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    int32 MaxAxeCount = 3;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Axe")
    int32 CurrentAxeCount = 1;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    float ThrowSpeed = 2200.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    float SpinSpeed = 1800.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Axe")
    float RetrieveDistance = 400.0f;

    UFUNCTION(BlueprintCallable, Category="Axe")
    void RequestThrow();

    UFUNCTION(BlueprintCallable, Category="Axe")
    void RequestRetrieve();

protected:
    virtual void BeginPlay() override;

    UFUNCTION(Server, Reliable)
    void ServerTryThrow();

    UFUNCTION(Server, Reliable)
    void ServerTryRetrieve();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
