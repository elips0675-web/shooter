#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDZFragGrenade.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UProjectileMovementComponent;

UCLASS()
class PROJECTDEADZONE_API APDZFragGrenade : public AActor
{
    GENERATED_BODY()

public:
    APDZFragGrenade();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<USphereComponent> Collision;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UStaticMeshComponent> GrenadeMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UProjectileMovementComponent> ProjectileMovement;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Grenade")
    float FuseSeconds = 3.2f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Grenade")
    float ExplosionRadius = 650.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Grenade")
    float MaxDamage = 150.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Grenade")
    float MinDamage = 15.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Grenade")
    TSubclassOf<UDamageType> DamageTypeClass;

    UFUNCTION(BlueprintCallable, Category="Grenade")
    void PrimeAndThrow(const FVector& InitialVelocity);

protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    FTimerHandle FuseTimerHandle;
    UFUNCTION()
    void Explode();

    UPROPERTY(Replicated)
    bool bHasExploded = false;
};
