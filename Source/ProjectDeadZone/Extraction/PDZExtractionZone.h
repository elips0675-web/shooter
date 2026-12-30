#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PDZExtractionZone.generated.h"

UCLASS()
class PROJECTDEADZONE_API APDZExtractionZone : public AActor
{
    GENERATED_BODY()
public:
    APDZExtractionZone();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Extraction")
    TObjectPtr<class USphereComponent> Trigger;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Extraction")
    float RequiredSeconds = 8.0f;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Extraction")
    bool bExtractionEnabled = true;

protected:
    UFUNCTION()
    void OnTriggerBegin(UPrimitiveComponent* Overlapped, AActor* OtherActor,
                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                        const FHitResult& Sweep);

    UFUNCTION()
    void OnTriggerEnd(UPrimitiveComponent* Overlapped, AActor* OtherActor,
                      UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

    void CompleteExtraction(TWeakObjectPtr<AActor> PlayerActor);
    TMap<TWeakObjectPtr<AActor>, FTimerHandle> ActiveExtractionTimers;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
