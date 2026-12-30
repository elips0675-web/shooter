#pragma once

#include "CoreMinimal.h"
#include "PDZCombatTypes.generated.h"

UENUM(BlueprintType)
enum class EPDZCombatState : uint8
{
    Idle,
    Firing,
    Reloading,
    Dead
};

UENUM(BlueprintType)
enum class EPDZDeathType : uint8
{
    Normal,
    Headshot,
    Explosion,
    Fall,
    Unknown
};

USTRUCT(BlueprintType)
struct FPDZDamageInfo
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    float Damage = 0.0f;

    UPROPERTY(BlueprintReadWrite)
    FName HitBone = NAME_None;

    UPROPERTY(BlueprintReadWrite)
    EPDZDeathType DeathType = EPDZDeathType::Normal;
};
