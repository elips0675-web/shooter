#include "Player/PDZCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Combat/Components/HealthComponent.h"
#include "Combat/Components/CombatComponent.h"
#include "Combat/Weapons/PDZWeaponBase.h"
#include "Weapons/Axe/WeaponThrowComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APDZCharacter::APDZCharacter()
{
    bReplicates = true;
    SetReplicatingMovement(true);

    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(40.0f, 92.0f);

    // P1-03: камера на «сокете» груди/шеи (без скелета — сокет на капсуле),
    // лаг поворота, тряска и микро-движение считаются в Tick
    BodycamSocket = CreateDefaultSubobject<USceneComponent>(TEXT("BodycamSocket"));
    BodycamSocket->SetupAttachment(GetCapsuleComponent());
    BodycamSocket->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));

    WeaponSocket = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponSocket"));
    WeaponSocket->SetupAttachment(GetCapsuleComponent());
    WeaponSocket->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));

    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(BodycamSocket);
    FirstPersonCamera->SetRelativeLocation(FVector::ZeroVector);
    FirstPersonCamera->bUsePawnControlRotation = false;
    FirstPersonCamera->FieldOfView = BodycamFOV;

    // Оптика/постобработка бодикама: аберрация, виньетка, зерно, блюм, резкость
    FPostProcessSettings& CameraPP = FirstPersonCamera->PostProcessSettings;
    FirstPersonCamera->PostProcessBlendWeight = 1.0f;
    CameraPP.bOverride_SceneFringeIntensity = true;
    CameraPP.SceneFringeIntensity = 1.2f;
    CameraPP.bOverride_ChromaticAberrationStartOffset = true;
    CameraPP.ChromaticAberrationStartOffset = 0.2f;
    CameraPP.bOverride_VignetteIntensity = true;
    CameraPP.VignetteIntensity = 0.45f;
    CameraPP.bOverride_FilmGrainIntensity = true;
    CameraPP.FilmGrainIntensity = 0.2f;
    CameraPP.bOverride_BloomIntensity = true;
    CameraPP.BloomIntensity = 0.35f;
    CameraPP.bOverride_Sharpen = true;
    CameraPP.Sharpen = 0.4f;

    // Лёгкий «рыбий глаз»: пост-процесс материал M_PP_Bodycam (генерируется Python)
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodycamPPMat(
        TEXT("/Game/Materials/M_PP_Bodycam.M_PP_Bodycam"));
    if (BodycamPPMat.Succeeded())
    {
        FWeightedBlendable Blendable;
        Blendable.Weight = 1.0f;
        Blendable.Object = BodycamPPMat.Object;
        CameraPP.WeightedBlendables.Array.Add(Blendable);
    }

    HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("HealthComponent"));
    CombatComponent = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComponent"));
    WeaponThrowComponent = CreateDefaultSubobject<UWeaponThrowComponent>(TEXT("WeaponThrowComponent"));

    bUseControllerRotationYaw = true;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->NavAgentProps.bCanCrouch = true;

    BuildInputAssets();
}

void APDZCharacter::BuildInputAssets()
{
    // IMC и IA создаются в C++: проект пока без Content-ассетов Enhanced Input.
    DefaultMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_DeadZone"));

    IA_Move = NewObject<UInputAction>(this, TEXT("IA_Move"));
    IA_Move->ValueType = EInputActionValueType::Axis2D;

    IA_Look = NewObject<UInputAction>(this, TEXT("IA_Look"));
    IA_Look->ValueType = EInputActionValueType::Axis2D;

    IA_Jump = NewObject<UInputAction>(this, TEXT("IA_Jump"));
    IA_Sprint = NewObject<UInputAction>(this, TEXT("IA_Sprint"));
    IA_Crouch = NewObject<UInputAction>(this, TEXT("IA_Crouch"));
    IA_Fire = NewObject<UInputAction>(this, TEXT("IA_Fire"));
    IA_Reload = NewObject<UInputAction>(this, TEXT("IA_Reload"));
    IA_Throw = NewObject<UInputAction>(this, TEXT("IA_Throw"));
    IA_Retrieve = NewObject<UInputAction>(this, TEXT("IA_Retrieve"));

    // W/S — ось Y (вперёд/назад), A/D — ось X (вбок)
    FEnhancedActionKeyMapping& MappingW = DefaultMappingContext->MapKey(IA_Move, EKeys::W);
    MappingW.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext));

    FEnhancedActionKeyMapping& MappingS = DefaultMappingContext->MapKey(IA_Move, EKeys::S);
    MappingS.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultMappingContext));
    MappingS.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(DefaultMappingContext));

    FEnhancedActionKeyMapping& MappingA = DefaultMappingContext->MapKey(IA_Move, EKeys::A);
    MappingA.Modifiers.Add(NewObject<UInputModifierNegate>(DefaultMappingContext));

    DefaultMappingContext->MapKey(IA_Move, EKeys::D);

    DefaultMappingContext->MapKey(IA_Look, EKeys::Mouse2D);

    DefaultMappingContext->MapKey(IA_Jump, EKeys::SpaceBar);
    DefaultMappingContext->MapKey(IA_Sprint, EKeys::LeftShift);
    DefaultMappingContext->MapKey(IA_Crouch, EKeys::C);
    DefaultMappingContext->MapKey(IA_Fire, EKeys::LeftMouseButton);
    DefaultMappingContext->MapKey(IA_Reload, EKeys::R);
    DefaultMappingContext->MapKey(IA_Throw, EKeys::G);
    DefaultMappingContext->MapKey(IA_Retrieve, EKeys::X);
}

void APDZCharacter::BeginPlay()
{
    Super::BeginPlay();

    Stamina = StaminaMax;

    if (HealthComponent)
    {
        HealthComponent->OnOwnerDied.AddDynamic(this, &APDZCharacter::OnOwnerDeath);
    }

    SmoothedLookRotation = Controller ? Controller->GetControlRotation() : GetActorRotation();

    // Оружие на WeaponSocket: сокет догоняет камеру с лагом (не приклеено намертво)
    if (CombatComponent && CombatComponent->CurrentWeapon && WeaponSocket && FirstPersonCamera)
    {
        AttachedWeapon = CombatComponent->CurrentWeapon;
        const FVector CamLoc = FirstPersonCamera->GetComponentLocation();
        const FRotator CamRot = FirstPersonCamera->GetComponentRotation();
        WeaponSocket->SetWorldLocationAndRotation(
            CamLoc + CamRot.RotateVector(FVector(44.0f, 15.0f, -21.0f)), CamRot);
        AttachedWeapon->AttachToComponent(
            WeaponSocket, FAttachmentTransformRules::KeepWorldTransform);
        AttachedWeapon->SetActorRelativeLocation(FVector::ZeroVector);
        AttachedWeapon->SetActorRelativeRotation(FRotator::ZeroRotator);
    }
}

void APDZCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    // Стина работает на сервере и реплицируется
    if (HasAuthority() && !bIsDead())
    {
        UCharacterMovementComponent* Move = GetCharacterMovement();
        const bool bMoving = Move && Move->Velocity.Size2D() > 10.0f;

        if (bSprinting && bMoving)
        {
            Stamina = FMath::Max(0.0f, Stamina - StaminaDrainPerSecond * DeltaSeconds);
            if (Stamina <= StaminaExhaustedThreshold)
            {
                bExhausted = true;
                bSprinting = false;
                Move->MaxWalkSpeed = WalkSpeed;
            }
        }
        else
        {
            Stamina = FMath::Min(StaminaMax, Stamina + StaminaRegenPerSecond * DeltaSeconds);
            if (Stamina > StaminaMax * 0.35f)
            {
                bExhausted = false;
            }
        }
    }

    // --- P1-03: бодикам-камера ---
    if (FirstPersonCamera && BodycamSocket)
    {
        BodycamTime += DeltaSeconds;

        // Лаг поворота: камера догоняет управление с инерцией
        if (Controller)
        {
            SmoothedLookRotation = FMath::RInterpTo(
                SmoothedLookRotation, Controller->GetControlRotation(), DeltaSeconds, CameraLagSpeed);
        }
        else
        {
            SmoothedLookRotation = GetActorRotation();
        }

        const float Speed2D = GetVelocity().Size2D();
        const bool bRun = bSprinting || Speed2D > WalkSpeed * 1.15f;
        const bool bWalk = Speed2D > 10.0f;

        // Профили тряски: покой / шаг / бег (+ отдача отдельно)
        float Freq = 0.35f;     // покой: медленное дыхание
        float LocAmp = 0.35f;
        float PitchAmp = 0.22f;
        float YawAmp = 0.15f;
        float RollAmp = 0.35f;
        if (bRun)
        {
            Freq = 3.1f;
            LocAmp = 1.9f;
            PitchAmp = 0.65f;
            YawAmp = 0.40f;
            RollAmp = 1.10f;
        }
        else if (bWalk)
        {
            Freq = FMath::Lerp(1.6f, 2.4f, FMath::Clamp(Speed2D / FMath::Max(WalkSpeed, 1.0f), 0.0f, 1.0f));
            LocAmp = 0.9f;
            PitchAmp = 0.35f;
            YawAmp = 0.22f;
            RollAmp = 0.65f;
        }

        RecoilShake = FMath::Max(0.0f, RecoilShake - RecoilDecaySpeed * DeltaSeconds);

        const float Phase = BodycamTime * Freq * 2.0f * PI;
        const float Breath = BodycamTime * 1.7f;

        float PitchOff = PitchAmp * (FMath::Sin(Phase) * 0.6f + 0.4f * FMath::Sin(Phase * 2.0f + 0.7f))
                         + 0.08f * FMath::Sin(Breath);
        float YawOff = YawAmp * FMath::Sin(Phase * 0.5f + 0.4f) + 0.06f * FMath::Sin(Breath * 0.6f);
        float RollOff = RollAmp * FMath::Sin(Phase * 0.5f) + 0.12f * FMath::Sin(Breath * 0.9f);

        // Отдача: короткий толчок вверх + затухающая тряска
        PitchOff += RecoilShake * (1.6f + 0.5f * FMath::Sin(BodycamTime * 47.0f));
        YawOff += RecoilShake * 0.55f * FMath::Sin(BodycamTime * 61.0f + 1.3f);
        RollOff += RecoilShake * 0.8f * FMath::Sin(BodycamTime * 39.0f + 0.4f);

        const FRotator FinalRot = SmoothedLookRotation + FRotator(PitchOff, YawOff, RollOff);
        const FVector LocOffset(
            -0.6f * RecoilShake + 0.08f * FMath::Sin(Breath * 0.7f),
            0.12f * FMath::Sin(Breath * 0.5f) + 0.15f * YawAmp * FMath::Sin(Phase),
            LocAmp * 0.5f * (1.0f - FMath::Cos(Phase * 2.0f)) + 0.05f * FMath::Sin(Breath));
        FirstPersonCamera->SetRelativeLocation(LocOffset);
        FirstPersonCamera->SetWorldRotation(FinalRot);

        // Страховка: если оружие заспавнилось позже BeginPlay персонажа — цепляем здесь
        if (!AttachedWeapon.IsValid() && CombatComponent && CombatComponent->CurrentWeapon && WeaponSocket)
        {
            AttachedWeapon = CombatComponent->CurrentWeapon;
            const FVector CamLoc = FirstPersonCamera->GetComponentLocation();
            WeaponSocket->SetWorldLocationAndRotation(
                CamLoc + SmoothedLookRotation.RotateVector(FVector(44.0f, 15.0f, -21.0f)), SmoothedLookRotation);
            AttachedWeapon->AttachToComponent(WeaponSocket, FAttachmentTransformRules::KeepWorldTransform);
            AttachedWeapon->SetActorRelativeLocation(FVector::ZeroVector);
            AttachedWeapon->SetActorRelativeRotation(FRotator::ZeroRotator);
        }

        // Оружие «догоняет» экран: позиция и поворот с лагом
        if (WeaponSocket && AttachedWeapon.IsValid())
        {
            const FVector CamLoc = FirstPersonCamera->GetComponentLocation();
            const FVector TargetLoc = CamLoc + FinalRot.RotateVector(FVector(44.0f, 15.0f, -21.0f));
            WeaponSocket->SetWorldLocationAndRotation(
                FMath::VInterpTo(WeaponSocket->GetComponentLocation(), TargetLoc, DeltaSeconds, WeaponCatchUpSpeed),
                FMath::RInterpTo(WeaponSocket->GetComponentRotation(), FinalRot, DeltaSeconds, WeaponCatchUpSpeed));
        }
    }
}

void APDZCharacter::AddRecoilShake(float Strength)
{
    RecoilShake = FMath::Clamp(RecoilShake + Strength, 0.0f, 1.5f);
}

bool APDZCharacter::bIsDead() const
{
    return HealthComponent && HealthComponent->bIsDead;
}

void APDZCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!EIC)
    {
        return;
    }

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }

    EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &APDZCharacter::Move);
    EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APDZCharacter::Look);
    EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &APDZCharacter::JumpPressed);
    EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &APDZCharacter::StartSprint);
    EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &APDZCharacter::StopSprint);
    EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &APDZCharacter::StartCrouch);
    EIC->BindAction(IA_Crouch, ETriggerEvent::Completed, this, &APDZCharacter::StopCrouch);
    EIC->BindAction(IA_Fire, ETriggerEvent::Started, this, &APDZCharacter::FirePressed);
    EIC->BindAction(IA_Fire, ETriggerEvent::Completed, this, &APDZCharacter::FireReleased);
    EIC->BindAction(IA_Reload, ETriggerEvent::Started, this, &APDZCharacter::ReloadPressed);
    EIC->BindAction(IA_Throw, ETriggerEvent::Started, this, &APDZCharacter::ThrowPressed);
    EIC->BindAction(IA_Retrieve, ETriggerEvent::Started, this, &APDZCharacter::RetrievePressed);
}

void APDZCharacter::Move(const FInputActionValue& Value)
{
    if (bIsDead())
    {
        return;
    }
    const FVector2D Axis = Value.Get<FVector2D>();
    if (Controller)
    {
        const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Axis.Y);
        AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Axis.X);
    }
}

void APDZCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    AddControllerYawInput(Axis.X);
    // Mouse2D по Y в UE инвертирован (движение вниз даёт +Y) — без минуса вид уводит вверх
    AddControllerPitchInput(-Axis.Y);
}

void APDZCharacter::StartSprint(const FInputActionValue& Value)
{
    if (bIsDead() || bExhausted || bSprinting)
    {
        return;
    }
    bSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeed; // предсказание локально; сервер — авторитет при сверке
}

void APDZCharacter::StopSprint(const FInputActionValue& Value)
{
    bSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void APDZCharacter::StartCrouch(const FInputActionValue& Value)
{
    if (!bIsDead())
    {
        Crouch();
    }
}

void APDZCharacter::StopCrouch(const FInputActionValue& Value)
{
    UnCrouch();
}

void APDZCharacter::JumpPressed(const FInputActionValue& Value)
{
    if (!bIsDead())
    {
        Jump();
    }
}

void APDZCharacter::FirePressed(const FInputActionValue& Value)
{
    if (CombatComponent)
    {
        CombatComponent->RequestStartFire();
        AddRecoilShake(0.85f);
    }
}

void APDZCharacter::FireReleased(const FInputActionValue& Value)
{
    if (CombatComponent)
    {
        CombatComponent->RequestStopFire();
    }
}

void APDZCharacter::ReloadPressed(const FInputActionValue& Value)
{
    if (CombatComponent)
    {
        CombatComponent->RequestReload();
    }
}

void APDZCharacter::ThrowPressed(const FInputActionValue& Value)
{
    if (WeaponThrowComponent)
    {
        WeaponThrowComponent->RequestThrow();
    }
}

void APDZCharacter::RetrievePressed(const FInputActionValue& Value)
{
    if (WeaponThrowComponent)
    {
        WeaponThrowComponent->RequestRetrieve();
    }
}

void APDZCharacter::OnOwnerDeath(AActor* DamageCauser)
{
    bSprinting = false;
    DisableInput(Cast<APlayerController>(GetController()));
    if (GetCharacterMovement())
    {
        GetCharacterMovement()->DisableMovement();
    }
}

void APDZCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(APDZCharacter, Stamina);
}
