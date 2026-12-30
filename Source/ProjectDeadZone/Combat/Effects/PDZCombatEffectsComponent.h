#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDZCombatEffectsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPDZSuppressionChanged, float, NewSuppression);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPDZBleedingChanged, bool, bIsBleeding);

/**
 * Серверная логика боевых состояний: подавление и кровотечение.
 * Визуальные эффекты (камера, звук, vignette) подключаются через делегаты в BP/UI.
 */
UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UPDZCombatEffectsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDZCombatEffectsComponent();

    UPROPERTY(BlueprintAssignable, Category="Combat|Suppression")
    FPDZSuppressionChanged OnSuppressionChanged;

    UPROPERTY(BlueprintAssignable, Category="Combat|Bleeding")
    FPDZBleedingChanged OnBleedingChanged;

    UPROPERTY(ReplicatedUsing=OnRep_Suppression, BlueprintReadOnly, Category="Combat|Suppression")
    float Suppression = 0.0f;

    UPROPERTY(ReplicatedUsing=OnRep_IsBleeding, BlueprintReadOnly, Category="Combat|Bleeding")
    bool bIsBleeding = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Suppression", meta=(ClampMin="0.1"))
    float SuppressionDecayPerSecond = 18.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Suppression", meta=(ClampMin="0.0"))
    float MaxSuppression = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Bleeding", meta=(ClampMin="0.1"))
    float BleedDamagePerTick = 2.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Bleeding", meta=(ClampMin="0.1"))
    float BleedTickInterval = 2.0f;

    UFUNCTION(BlueprintCallable, Category="Combat|Suppression")
    void AddSuppression(float Amount);

    UFUNCTION(BlueprintCallable, Category="Combat|Bleeding")
    void StartBleeding(float DamagePerTick = -1.0f);

    UFUNCTION(BlueprintCallable, Category="Combat|Bleeding")
    void StopBleeding();

    UFUNCTION(BlueprintPure, Category="Combat|Suppression")
    float GetSuppressionAlpha() const;

protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION()
    void OnRep_Suppression();

    UFUNCTION()
    void OnRep_IsBleeding();

    void HandleBleedTick();
    void HandleSuppressionDecay(float DeltaSeconds);

private:
    FTimerHandle BleedTimerHandle;
    float CurrentBleedDamage = 2.0f;

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
