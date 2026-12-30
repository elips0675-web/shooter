#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PDZGameMode.generated.h"

UCLASS()
class PROJECTDEADZONE_API APDZGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    APDZGameMode();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Match")
    float RaidDurationSeconds = 1800.0f;

protected:
    virtual void StartPlay() override;
};
