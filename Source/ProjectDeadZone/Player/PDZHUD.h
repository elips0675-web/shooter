#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PDZHUD.generated.h"

/** Опциональный оверлей записи бодикама: REC, время, дата (P1-03). */
UCLASS()
class PROJECTDEADZONE_API APDZHUD : public AHUD
{
    GENERATED_BODY()

public:
    APDZHUD();

    virtual void DrawHUD() override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Bodycam")
    bool bShowBodycamOverlay = true;
};
