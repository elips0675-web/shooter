#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class APDZWeaponBase;

UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UCombatComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat")
    TSubclassOf<APDZWeaponBase> DefaultWeaponClass;

    UPROPERTY(ReplicatedUsing=OnRep_CurrentWeapon, BlueprintReadOnly, Category="Combat")
    TObjectPtr<APDZWeaponBase> CurrentWeapon;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat")
    float ReloadDuration = 2.2f;

    UFUNCTION(BlueprintCallable, Category="Combat")
    void RequestStartFire();

    UFUNCTION(BlueprintCallable, Category="Combat")
    void RequestStopFire();

    UFUNCTION(BlueprintCallable, Category="Combat")
    void RequestReload();

protected:
    virtual void BeginPlay() override;

    UFUNCTION(Server, Reliable)
    void ServerStartFire();

    UFUNCTION(Server, Reliable)
    void ServerStopFire();

    UFUNCTION(Server, Reliable)
    void ServerReload();

    UFUNCTION()
    void OnRep_CurrentWeapon();

    void FireOnce();
    void FireTimerTick();
    void FinishReload();

    FTimerHandle FireTimer;
    FTimerHandle ReloadTimer;
    bool bWantsToFire = false;
    float LastServerFireTime = -1000.0f;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
