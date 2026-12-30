#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ThrownAxe.generated.h"

UENUM(BlueprintType)
enum class EPDZAxeState : uint8
{
    Flying,
    Embedded,
    Resting
};

UCLASS()
class PROJECTDEADZONE_API AThrownAxe : public AActor
{
    GENERATED_BODY()

public:
    AThrownAxe();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Axe")
    TObjectPtr<UStaticMeshComponent> AxeMesh;

    UPROPERTY(ReplicatedUsing=OnRep_AxeState, BlueprintReadOnly, Category="Axe")
    EPDZAxeState AxeState = EPDZAxeState::Flying;

    UPROPERTY(EditDefaultsOnly, Category="Axe")
    float EmbedDepth = 8.0f;

    UPROPERTY(EditDefaultsOnly, Category="Axe")
    float SettleLinearSpeed = 80.0f;

    void LaunchAxe(const FVector& Direction, float Speed, float SpinSpeed);
    bool CanBeRetrieved() const { return AxeState != EPDZAxeState::Flying; }

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION()
    void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                   FVector NormalImpulse, const FHitResult& Hit);

    UFUNCTION()
    void OnRep_AxeState();

    void SetAxeState(EPDZAxeState NewState);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
