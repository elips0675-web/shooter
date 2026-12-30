#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PDZGameState.generated.h"

UENUM(BlueprintType)
enum class EPDZMatchPhase : uint8 { Waiting, Infiltration, ActiveRaid, RaidEnding, Finished };

UCLASS()
class PROJECTDEADZONE_API APDZGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    APDZGameState();

    UPROPERTY(ReplicatedUsing=OnRep_MatchPhase, BlueprintReadOnly, Category="Match")
    EPDZMatchPhase MatchPhase = EPDZMatchPhase::Waiting;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Match")
    float RaidStartServerTime = 0.0f;

    UFUNCTION(BlueprintCallable, Category="Match")
    float GetRaidElapsedTime() const;

protected:
    UFUNCTION()
    void OnRep_MatchPhase();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
