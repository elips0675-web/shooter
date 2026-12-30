#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PDZCharacter.generated.h"

class UCameraComponent;
class USceneComponent;
class UHealthComponent;
class UCombatComponent;
class UWeaponThrowComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class PROJECTDEADZONE_API APDZCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    APDZCharacter();

    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<USceneComponent> BodycamSocket;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<USceneComponent> WeaponSocket;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UCameraComponent> FirstPersonCamera;

    UFUNCTION(BlueprintCallable, Category="Bodycam")
    void AddRecoilShake(float Strength = 1.0f);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UHealthComponent> HealthComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UCombatComponent> CombatComponent;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
    TObjectPtr<UWeaponThrowComponent> WeaponThrowComponent;

    UFUNCTION(BlueprintPure, Category="Movement")
    float GetStamina() const { return Stamina; }

    UFUNCTION(BlueprintPure, Category="Movement")
    bool IsSprinting() const { return bSprinting; }

    bool bIsDead() const;

protected:
    virtual void BeginPlay() override;

    // --- ввод (Enhanced Input создаётся в C++, ассеты в Content не нужны) ---
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void StartSprint(const FInputActionValue& Value);
    void StopSprint(const FInputActionValue& Value);
    void StartCrouch(const FInputActionValue& Value);
    void StopCrouch(const FInputActionValue& Value);
    void JumpPressed(const FInputActionValue& Value);
    void FirePressed(const FInputActionValue& Value);
    void FireReleased(const FInputActionValue& Value);
    void ReloadPressed(const FInputActionValue& Value);
    void ThrowPressed(const FInputActionValue& Value);
    void RetrievePressed(const FInputActionValue& Value);

    UFUNCTION()
    void OnOwnerDeath(AActor* DamageCauser);

    // --- движение/стамина ---
    UPROPERTY(EditDefaultsOnly, Category="Movement") float WalkSpeed = 420.0f;
    UPROPERTY(EditDefaultsOnly, Category="Movement") float SprintSpeed = 640.0f;
    UPROPERTY(EditDefaultsOnly, Category="Movement") float StaminaMax = 100.0f;
    UPROPERTY(EditDefaultsOnly, Category="Movement") float StaminaDrainPerSecond = 25.0f;
    UPROPERTY(EditDefaultsOnly, Category="Movement") float StaminaRegenPerSecond = 18.0f;
    UPROPERTY(EditDefaultsOnly, Category="Movement") float StaminaExhaustedThreshold = 5.0f;

    UPROPERTY(Replicated, BlueprintReadOnly, Category="Movement")
    float Stamina = 100.0f;

    bool bSprinting = false;
    bool bExhausted = false;

    // --- бодикам-камера (P1-03) ---
    UPROPERTY(EditDefaultsOnly, Category="Bodycam") float BodycamFOV = 105.0f;
    UPROPERTY(EditDefaultsOnly, Category="Bodycam") float CameraLagSpeed = 12.0f;
    UPROPERTY(EditDefaultsOnly, Category="Bodycam") float WeaponCatchUpSpeed = 9.0f;
    UPROPERTY(EditDefaultsOnly, Category="Bodycam") float RecoilDecaySpeed = 4.5f;

    FRotator SmoothedLookRotation = FRotator::ZeroRotator;
    float BodycamTime = 0.0f;
    float RecoilShake = 0.0f;
    TWeakObjectPtr<AActor> AttachedWeapon;

    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY()
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Move;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Look;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Jump;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Sprint;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Crouch;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Fire;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Reload;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Throw;

    UPROPERTY()
    TObjectPtr<UInputAction> IA_Retrieve;

    void BuildInputAssets();
};
