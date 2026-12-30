#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDZWeaponBase.generated.h"

class USceneComponent;

UCLASS()
class PROJECTDEADZONE_API APDZWeaponBase : public AActor
{
    GENERATED_BODY()

public:
    APDZWeaponBase();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Weapon")
    TObjectPtr<USkeletalMeshComponent> WeaponMesh;

    /** Точка вылета пули (конец ствола). */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Weapon")
    TObjectPtr<USceneComponent> MuzzlePoint;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Stats")
    float Damage = 30.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Stats")
    float HeadDamage = 60.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Stats")
    float Range = 15000.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Stats")
    float FireInterval = 0.1f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Ammo")
    int32 MagazineCapacity = 30;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon|Ammo")
    int32 StartingReserveAmmo = 120;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Weapon|Ammo")
    int32 CurrentAmmo = 30;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Weapon|Ammo")
    int32 ReserveAmmo = 120;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Weapon")
    FName MuzzleSocketName = TEXT("Muzzle");

    bool ConsumeRound();
    void ReloadAmmo(int32 Amount);
    FVector GetMuzzleLocation() const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(NetMulticast, Unreliable)
    void MulticastPlayFireEffects(FVector_NetQuantize TraceEnd);

    UFUNCTION(BlueprintImplementableEvent, Category="Weapon")
    void BP_PlayFireEffects(FVector TraceEnd);
};
