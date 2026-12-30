#include "Player/PDZHUD.h"
#include "Engine/Canvas.h"

APDZHUD::APDZHUD()
{
    PrimaryActorTick.bCanEverTick = false;
}

void APDZHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!bShowBodycamOverlay || !Canvas)
    {
        return;
    }

    const FDateTime Now = FDateTime::Now();
    const FString Line = FString::Printf(TEXT("REC  %02d:%02d:%02d   %02d.%02d.%04d"),
        Now.GetHour(), Now.GetMinute(), Now.GetSecond(),
        Now.GetDay(), Now.GetMonth(), Now.GetYear());

    const float X = 28.0f;
    const float Y = 24.0f;
    DrawRect(FLinearColor(0.85f, 0.05f, 0.05f, 0.9f), X, Y + 6.0f, 10.0f, 10.0f);
    DrawText(Line, FLinearColor(0.88f, 0.90f, 0.92f, 0.85f), X + 18.0f, Y, nullptr, 1.0f, false);
}
