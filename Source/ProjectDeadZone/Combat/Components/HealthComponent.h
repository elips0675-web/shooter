#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPDZHealthChanged, float, Health, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPDZArmorChanged, float, Armor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPDZOwnerDied, AActor*, DamageCauser);

UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UHealthComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UHealthComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health")
    float MaxHealth = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health")
    float MaxArmor = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin="0", ClampMax="1"))
    float ArmorAbsorption = 0.6f;

    UPROPERTY(ReplicatedUsing=OnRep_Health, BlueprintReadOnly, Category="Health")
    float CurrentHealth = 100.0f;

    UPROPERTY(ReplicatedUsing=OnRep_Armor, BlueprintReadOnly, Category="Health")
    float CurrentArmor = 0.0f;

    UPROPERTY(ReplicatedUsing=OnRep_Dead, BlueprintReadOnly, Category="Health")
    bool bIsDead = false;

    UPROPERTY(BlueprintAssignable)
    FPDZHealthChanged OnHealthChanged;

    UPROPERTY(BlueprintAssignable)
    FPDZArmorChanged OnArmorChanged;

    UPROPERTY(BlueprintAssignable)
    FPDZOwnerDied OnOwnerDied;

    UFUNCTION(BlueprintCallable, Category="Health")
    void RestoreHealth(float Amount);

    UFUNCTION(BlueprintCallable, Category="Health")
    void RestoreArmor(float Amount);

protected:
    virtual void BeginPlay() override;

    UFUNCTION()
    void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
                         AController* InstigatedBy, AActor* DamageCauser);

    UFUNCTION()
    void OnRep_Health();

    UFUNCTION()
    void OnRep_Armor();

    UFUNCTION()
    void OnRep_Dead();

    void ApplyDamage(float Damage, AActor* DamageCauser);

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
