#include "Combat/Weapons/PDZWeaponBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Net/UnrealNetwork.h"

APDZWeaponBase::APDZWeaponBase()
{
    bReplicates = true;
    SetReplicateMovement(false);

    WeaponMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetCastShadow(false);

    MuzzlePoint = CreateDefaultSubobject<USceneComponent>(TEXT("MuzzlePoint"));
    MuzzlePoint->SetupAttachment(WeaponMesh);
    MuzzlePoint->SetRelativeLocation(FVector(71.0f, 0.0f, 1.5f));

    // Оригинальный процедурный автомат (v0.7): собирается из engine-примитивов
    // (Cube/Cylinder), материалы — собственные процедурные M_Weapon_Metal / M_Weapon_Polymer.
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CylMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> MetalMat(
        TEXT("/Game/Materials/M_Weapon_Metal.M_Weapon_Metal"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PolymerMat(
        TEXT("/Game/Materials/M_Weapon_Polymer.M_Weapon_Polymer"));

    UStaticMesh* Cube = CubeMesh.Succeeded() ? CubeMesh.Object : nullptr;
    UStaticMesh* Cyl = CylMesh.Succeeded() ? CylMesh.Object : nullptr;
    UMaterialInterface* Metal = MetalMat.Succeeded() ? MetalMat.Object : nullptr;
    UMaterialInterface* Polymer = PolymerMat.Succeeded() ? PolymerMat.Object : nullptr;

    auto AddPart = [this](const TCHAR* PartName, UStaticMesh* Mesh, const FVector& Loc,
                          const FRotator& Rot, const FVector& Scale, UMaterialInterface* Mat)
    {
        if (!Mesh) return;
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(PartName));
        Part->SetStaticMesh(Mesh);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(false);
        Part->SetupAttachment(WeaponMesh);
        Part->SetRelativeLocation(Loc);
        Part->SetRelativeRotation(Rot);
        Part->SetRelativeScale3D(Scale);
        if (Mat) Part->SetMaterial(0, Mat);
    };

    const FRotator AlongX(90.0f, 0.0f, 0.0f); // ось цилиндра (Z) -> вперёд (X)

    // Ресивер и ствольная коробка
    AddPart(TEXT("Receiver"), Cube, FVector(8.0f, 0.0f, 0.0f), FRotator::ZeroRotator,
            FVector(0.40f, 0.055f, 0.095f), Metal);
    AddPart(TEXT("UpperReceiver"), Cube, FVector(14.0f, 0.0f, 3.2f), FRotator::ZeroRotator,
            FVector(0.20f, 0.045f, 0.030f), Metal);
    AddPart(TEXT("EjectionPort"), Cube, FVector(10.0f, 2.9f, 2.5f), FRotator::ZeroRotator,
            FVector(0.085f, 0.012f, 0.022f), Metal);
    AddPart(TEXT("ChargingHandle"), Cube, FVector(-1.0f, 0.0f, 4.2f), FRotator::ZeroRotator,
            FVector(0.040f, 0.070f, 0.012f), Metal);

    // Цевьё, планка Пикатинни, ствол, дульный тормоз, газовая трубка
    AddPart(TEXT("Handguard"), Cube, FVector(38.0f, 0.0f, 1.0f), FRotator::ZeroRotator,
            FVector(0.34f, 0.050f, 0.062f), Polymer);
    AddPart(TEXT("TopRail"), Cube, FVector(34.0f, 0.0f, 5.2f), FRotator::ZeroRotator,
            FVector(0.48f, 0.024f, 0.012f), Metal);
    AddPart(TEXT("Barrel"), Cyl, FVector(54.0f, 0.0f, 1.5f), AlongX,
            FVector(0.022f, 0.022f, 0.30f), Metal);
    AddPart(TEXT("MuzzleBrake"), Cyl, FVector(68.0f, 0.0f, 1.5f), AlongX,
            FVector(0.036f, 0.036f, 0.055f), Metal);
    AddPart(TEXT("GasTube"), Cyl, FVector(48.0f, 0.0f, 4.0f), AlongX,
            FVector(0.012f, 0.012f, 0.18f), Metal);

    // Приклад
    AddPart(TEXT("Stock"), Cube, FVector(-18.0f, 0.0f, -0.5f), FRotator::ZeroRotator,
            FVector(0.24f, 0.042f, 0.10f), Polymer);
    AddPart(TEXT("StockCheek"), Cube, FVector(-14.0f, 0.0f, 5.0f), FRotator::ZeroRotator,
            FVector(0.14f, 0.040f, 0.025f), Polymer);
    AddPart(TEXT("ButtPad"), Cube, FVector(-31.0f, 0.0f, -1.5f), FRotator::ZeroRotator,
            FVector(0.022f, 0.050f, 0.125f), Polymer);

    // Рукоятка, спусковая скоба, магазин, передняя рукоятка
    AddPart(TEXT("PistolGrip"), Cube, FVector(-4.0f, 0.0f, -9.5f), FRotator(-18.0f, 0.0f, 0.0f),
            FVector(0.050f, 0.042f, 0.140f), Polymer);
    AddPart(TEXT("TriggerGuard"), Cube, FVector(5.0f, 0.0f, -6.5f), FRotator::ZeroRotator,
            FVector(0.100f, 0.018f, 0.012f), Polymer);
    AddPart(TEXT("Magazine"), Cube, FVector(16.0f, 0.0f, -11.0f), FRotator(8.0f, 0.0f, 0.0f),
            FVector(0.055f, 0.038f, 0.220f), Metal);
    AddPart(TEXT("MagBase"), Cube, FVector(14.5f, 0.0f, -20.5f), FRotator(8.0f, 0.0f, 0.0f),
            FVector(0.062f, 0.042f, 0.016f), Polymer);
    AddPart(TEXT("Foregrip"), Cube, FVector(36.0f, 0.0f, -5.0f), FRotator(-10.0f, 0.0f, 0.0f),
            FVector(0.045f, 0.040f, 0.085f), Polymer);

    // Прицельные приспособления
    AddPart(TEXT("FrontSight"), Cube, FVector(49.0f, 0.0f, 7.8f), FRotator::ZeroRotator,
            FVector(0.018f, 0.022f, 0.075f), Metal);
    AddPart(TEXT("RearSight"), Cube, FVector(2.0f, 0.0f, 7.6f), FRotator::ZeroRotator,
            FVector(0.035f, 0.055f, 0.060f), Metal);
}

bool APDZWeaponBase::ConsumeRound()
{
    if (!HasAuthority() || CurrentAmmo <= 0) return false;
    --CurrentAmmo;
    return true;
}

void APDZWeaponBase::ReloadAmmo(int32 Amount)
{
    if (!HasAuthority() || Amount <= 0) return;
    const int32 Needed = MagazineCapacity - CurrentAmmo;
    const int32 ToLoad = FMath::Min(Needed, FMath::Min(Amount, ReserveAmmo));
    CurrentAmmo += ToLoad;
    ReserveAmmo -= ToLoad;
}

FVector APDZWeaponBase::GetMuzzleLocation() const
{
    if (MuzzlePoint)
    {
        return MuzzlePoint->GetComponentLocation();
    }
    return WeaponMesh ? WeaponMesh->GetSocketLocation(MuzzleSocketName) : GetActorLocation();
}

void APDZWeaponBase::MulticastPlayFireEffects_Implementation(FVector_NetQuantize TraceEnd)
{
    BP_PlayFireEffects(TraceEnd);
}

void APDZWeaponBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZWeaponBase, CurrentAmmo);
    DOREPLIFETIME(APDZWeaponBase, ReserveAmmo);
}
