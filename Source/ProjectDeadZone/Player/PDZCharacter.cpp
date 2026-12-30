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

APDZCharacter::APDZCharacter()
{
    bReplicates = true;
    SetReplicatingMovement(true);

    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(40.0f, 92.0f);

    // Камера от первого лица: на капсуле, а не на голове, чтобы при приседе не прыгала
    FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
    FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->bUsePawnControlRotation = true;
    FirstPersonCamera->FieldOfView = 90.0f;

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

    // Меша персонажа/сокета weapon_r пока нет — вешаем оружие на камеру,
    // чтобы заглушка была видна от первого лица
    if (CombatComponent && CombatComponent->CurrentWeapon && FirstPersonCamera)
    {
        CombatComponent->CurrentWeapon->AttachToComponent(
            FirstPersonCamera, FAttachmentTransformRules::KeepWorldTransform);
        CombatComponent->CurrentWeapon->SetActorRelativeLocation(FVector(35.0f, 12.0f, -18.0f));
        CombatComponent->CurrentWeapon->SetActorRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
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
