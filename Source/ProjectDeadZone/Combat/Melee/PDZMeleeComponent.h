#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PDZMeleeComponent.generated.h"

/**
 * Серверно-авторитетный ближний бой.
 * Анимацию запускайте локально, результат попадания подтверждает сервер.
 */
UCLASS(ClassGroup=(ProjectDeadZone), meta=(BlueprintSpawnableComponent))
class PROJECTDEADZONE_API UPDZMeleeComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPDZMeleeComponent();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Melee")
    float BaseDamage = 45.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Melee")
    float AttackRange = 180.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Melee")
    float AttackRadius = 28.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Melee")
    float MinimumAttackInterval = 0.65f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Combat|Melee")
    float MaxViewAngleDegrees = 65.0f;

    UFUNCTION(BlueprintCallable, Category="Combat|Melee")
    void RequestMeleeAttack();

protected:
    UFUNCTION(Server, Reliable)
    void ServerMeleeAttack();

private:
    double LastAttackServerTime = -1000.0;
    bool PerformServerTrace();
};
