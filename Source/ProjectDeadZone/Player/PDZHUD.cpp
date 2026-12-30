#include "Player/PDZHUD.h"
#include "Player/PDZCharacter.h"
#include "Combat/Components/CombatComponent.h"
#include "Combat/Weapons/PDZWeaponBase.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

APDZHUD::APDZHUD()
{
    PrimaryActorTick.bCanEverTick = false;
}

void APDZHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!Canvas)
    {
        return;
    }

    // Прицел-точка в центре экрана
    const float Cx = Canvas->ClipX * 0.5f;
    const float Cy = Canvas->ClipY * 0.5f;
    DrawRect(FLinearColor(0.92f, 0.94f, 0.96f, 0.65f), Cx - 1.5f, Cy - 1.5f, 3.0f, 3.0f);

    // Боезапас текущего оружия (автомат)
    if (const APDZCharacter* Char = Cast<APDZCharacter>(GetOwningPawn()))
    {
        if (Char->CombatComponent && Char->CombatComponent->CurrentWeapon)
        {
            const APDZWeaponBase* Weapon = Char->CombatComponent->CurrentWeapon;
            const FString AmmoLine = FString::Printf(TEXT("%02d / %03d"), Weapon->CurrentAmmo, Weapon->ReserveAmmo);
            const float X = Canvas->ClipX - 150.0f;
            const float Y = Canvas->ClipY - 58.0f;
            DrawText(AmmoLine, FLinearColor(0.90f, 0.92f, 0.94f, 0.90f), X, Y, nullptr, 1.4f, false);
        }
    }

    if (!bShowBodycamOverlay)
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
