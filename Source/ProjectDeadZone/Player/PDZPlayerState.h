#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "PDZPlayerState.generated.h"

UENUM(BlueprintType)
enum class EPDZRaidStatus : uint8 { InRaid, Extracting, Evacuated, Dead };

UCLASS()
class PROJECTDEADZONE_API APDZPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(ReplicatedUsing=OnRep_RaidStatus, BlueprintReadOnly, Category="Raid")
    EPDZRaidStatus RaidStatus = EPDZRaidStatus::InRaid;

    UFUNCTION(BlueprintCallable, Category="Raid")
    void SetRaidStatus(EPDZRaidStatus NewStatus);

protected:
    UFUNCTION()
    void OnRep_RaidStatus();

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
